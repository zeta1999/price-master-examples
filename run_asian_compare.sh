#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# ============================================================================
# run_asian_compare.sh — build the analytics + QuantLib references and run the
# Asian "must match" gate (formulettes analytics vs QuantLib vs Sibelius MC).
#
# Binary resolution for SibeliusSaga is the same as run_examples.sh:
#   $SIBELIUS_BIN, or ../Sibelius/build_release/SibeliusSaga, etc.
#
# Usage:
#   ./run_asian_compare.sh                 # build refs (if needed) + compare
#   ./run_asian_compare.sh --no-quantlib   # skip the (slow) QuantLib build
#   SIBELIUS_BIN=/path/SibeliusSaga ./run_asian_compare.sh
#
# The QuantLib build fetches a pinned QuantLib v1.38 from source on first run
# (slow, ~10-20 min; cached afterwards). Pass --no-quantlib to compare only
# formulettes-analytics vs Sibelius-MC.
# ============================================================================
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

WANT_QL=true
for a in "$@"; do case "$a" in --no-quantlib) WANT_QL=false ;; esac; done

# Resolve SibeliusSaga (optional; compare degrades gracefully without it).
SAGA=""
for cand in "${SIBELIUS_BIN:-}" \
            "$ROOT/../Sibelius/build_release/SibeliusSaga" \
            "$ROOT/../Sibelius/build_metal/SibeliusSaga"; do
  if [ -n "$cand" ] && [ -x "$cand" ]; then SAGA="$cand"; break; fi
done

GEN="Unix Makefiles"; command -v ninja >/dev/null 2>&1 && GEN="Ninja"

echo "== building formulettes/asian_cli =="
cmake -S formulettes -B formulettes/build -G "$GEN" -DCMAKE_BUILD_TYPE=Release \
      -DFORMULETTES_TESTS=OFF >/dev/null && cmake --build formulettes/build --target asian_cli -j
ASIAN_CLI="$ROOT/formulettes/build/asian_cli"

ASIAN_QL=""
if [ "$WANT_QL" = true ]; then
  echo "== building quantlib/asian_ql (pinned v1.38; first build is slow) =="
  EXTRA=""
  if command -v brew >/dev/null 2>&1; then EXTRA="-DBoost_ROOT=$(brew --prefix boost 2>/dev/null)"; fi
  if cmake -S quantlib -B quantlib/build -G "$GEN" -DCMAKE_BUILD_TYPE=Release $EXTRA >/tmp/ql_cfg.log 2>&1 \
     && cmake --build quantlib/build --target asian_ql -j >/tmp/ql_bld.log 2>&1; then
    ASIAN_QL="$ROOT/quantlib/build/asian_ql"
  else
    echo "   WARNING: QuantLib build failed (see /tmp/ql_cfg.log, /tmp/ql_bld.log); continuing without it."
  fi
fi

echo "== running compare gate =="
ARGS=(--asian-cli "$ASIAN_CLI")
[ -n "$SAGA" ]     && ARGS+=(--saga "$SAGA")
[ -n "$ASIAN_QL" ] && ARGS+=(--asian-ql "$ASIAN_QL")
python3 lib/compare_asian.py "${ARGS[@]}"
