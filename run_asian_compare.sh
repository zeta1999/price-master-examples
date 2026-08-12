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
#
# The bin/ candidates matter: without them a default `./ci.sh` run silently
# drops every MC check here (4 checks instead of 8) even though a working demo
# binary ships in the repo — the gate advertises "vs MC" and compares only
# formulettes vs QuantLib. ci.sh reassembles bin/ in a LATER stage than this
# one, so this script must reassemble on demand itself, exactly as
# run_examples.sh does. Platform tag mirrors Sibelius/build-demos.sh.
detect_bin_candidates() {
  local os arch
  case "$(uname -s)" in Darwin) os=macos ;; *) os=linux ;; esac
  case "$(uname -m)" in x86_64|amd64) arch=amd64 ;; aarch64|arm64) arch=arm64 ;; *) arch="$(uname -m)" ;; esac
  # A CUDA build is preferable only when an NVIDIA device is actually present.
  if [ "$os" = linux ] && [ "$arch" = amd64 ] && command -v nvidia-smi >/dev/null 2>&1 && nvidia-smi >/dev/null 2>&1; then
    echo "$ROOT/bin/SibeliusSaga-linux-amd64-cuda"
  fi
  if [ "$os" = macos ] && [ "$arch" = arm64 ]; then
    echo "$ROOT/bin/SibeliusSaga-macos-arm64-metal"
  fi
  echo "$ROOT/bin/SibeliusSaga-$os-$arch"
}

SAGA=""
for cand in "${SIBELIUS_BIN:-}" \
            $(detect_bin_candidates) \
            "$ROOT/../Sibelius/build_release/SibeliusSaga" \
            "$ROOT/../Sibelius/build_metal/SibeliusSaga"; do
  # A bin/ binary may be shipped as split .partNN chunks — reassemble on demand.
  if [ -n "$cand" ] && [ ! -x "$cand" ] && ls "$cand".part* >/dev/null 2>&1; then
    cat "$cand".part* > "$cand" && chmod +x "$cand"
    if [ -f "$cand.sha256" ]; then
      if command -v sha256sum >/dev/null 2>&1; then got="$(sha256sum "$cand" | cut -d' ' -f1)"
      elif command -v shasum >/dev/null 2>&1; then got="$(shasum -a 256 "$cand" | cut -d' ' -f1)"
      else got=""; fi
      [ -z "$got" ] || [ "$got" = "$(cat "$cand.sha256")" ] || echo "WARN: $cand sha256 mismatch after reassembly" >&2
    fi
  fi
  if [ -n "$cand" ] && [ -x "$cand" ]; then SAGA="$cand"; break; fi
done

GEN="Unix Makefiles"; command -v ninja >/dev/null 2>&1 && GEN="Ninja"

# Explicit build parallelism — see the note in ci.sh. A bare `-j` is unbounded
# under Unix Makefiles and cannot be capped via MAKEFLAGS. Override: BUILD_JOBS=N
BUILD_JOBS="${BUILD_JOBS:-4}"

echo "== building formulettes/asian_cli =="
cmake -S formulettes -B formulettes/build -G "$GEN" -DCMAKE_BUILD_TYPE=Release \
      -DFORMULETTES_TESTS=ON >/dev/null && cmake --build formulettes/build --target asian_cli -j"$BUILD_JOBS"
ASIAN_CLI="$ROOT/formulettes/build/asian_cli"

ASIAN_QL=""
if [ "$WANT_QL" = true ]; then
  echo "== building quantlib/asian_ql (pinned v1.38; first build is slow) =="
  EXTRA=""
  if command -v brew >/dev/null 2>&1; then EXTRA="-DBoost_ROOT=$(brew --prefix boost 2>/dev/null)"; fi
  if cmake -S quantlib -B quantlib/build -G "$GEN" -DCMAKE_BUILD_TYPE=Release $EXTRA >/tmp/ql_cfg.log 2>&1 \
     && cmake --build quantlib/build --target asian_ql -j"$BUILD_JOBS" >/tmp/ql_bld.log 2>&1; then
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
