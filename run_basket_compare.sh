#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# ============================================================================
# run_basket_compare.sh — build the basket references and run the two-asset
# min/max ("worst-of" / "best-of") must-match gate:
#   formulettes Stulz  vs  QuantLib StulzEngine  vs  QuantLib MC  vs  QL 2-D PDE.
#
# This is the gate that would have caught the MinimumCall strike-term sign bug
# (fixed 2026-08-06) on day one: the min pair had no assertion anywhere, and
# nothing in this repo priced a correlated two-asset payoff independently.
#
# Note the engine (SibeliusSaga) supplies NO leg here and is not resolved: its
# MC endpoints take a single scalar spot/vol with no correlation, and all three
# PDE endpoints are 1-D in spot. See lib/compare_basket.py's docstring.
#
# Usage:
#   ./run_basket_compare.sh                 # build refs (if needed) + compare
#   ./run_basket_compare.sh --no-quantlib   # formulettes self-identities only
#   ./run_basket_compare.sh --quick         # skip the (slower) MC and PDE legs
#
# The QuantLib build fetches a pinned QuantLib v1.38 from source on first run
# (slow, ~10-20 min; cached afterwards).
# ============================================================================
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

WANT_QL=true
EXTRA_ARGS=()
for a in "$@"; do
  case "$a" in
    --no-quantlib) WANT_QL=false ;;
    --quick)       EXTRA_ARGS+=(--quick) ;;
  esac
done

GEN="Unix Makefiles"; command -v ninja >/dev/null 2>&1 && GEN="Ninja"

# Explicit build parallelism — see the note in ci.sh. A bare `-j` is unbounded
# under Unix Makefiles and cannot be capped via MAKEFLAGS. Override: BUILD_JOBS=N
BUILD_JOBS="${BUILD_JOBS:-4}"

echo "== building formulettes/basket_cli =="
cmake -S formulettes -B formulettes/build -G "$GEN" -DCMAKE_BUILD_TYPE=Release \
      -DFORMULETTES_TESTS=ON >/dev/null && cmake --build formulettes/build --target basket_cli -j"$BUILD_JOBS"
BASKET_CLI="$ROOT/formulettes/build/basket_cli"

BASKET_QL=""
if [ "$WANT_QL" = true ]; then
  echo "== building quantlib/basket_ql (pinned v1.38; first build is slow) =="
  QLEXTRA=""
  if command -v brew >/dev/null 2>&1; then QLEXTRA="-DBoost_ROOT=$(brew --prefix boost 2>/dev/null)"; fi
  if cmake -S quantlib -B quantlib/build -G "$GEN" -DCMAKE_BUILD_TYPE=Release $QLEXTRA >/tmp/qlb_cfg.log 2>&1 \
     && cmake --build quantlib/build --target basket_ql -j"$BUILD_JOBS" >/tmp/qlb_bld.log 2>&1; then
    BASKET_QL="$ROOT/quantlib/build/basket_ql"
  else
    echo "   WARNING: QuantLib build failed (see /tmp/qlb_cfg.log, /tmp/qlb_bld.log); continuing without it."
  fi
fi

echo "== running basket compare gate =="
ARGS=(--basket-cli "$BASKET_CLI")
[ -n "$BASKET_QL" ] && ARGS+=(--basket-ql "$BASKET_QL")
python3 lib/compare_basket.py "${ARGS[@]}" "${EXTRA_ARGS[@]+"${EXTRA_ARGS[@]}"}"
