#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# ============================================================================
# ci.sh — manual CI for price-master-examples (no GitHub Actions).
#
# Runs, in order, whatever is possible in the current environment:
#   1. Build the standalone formulettes analytics + run its unit tests
#      (includes the Asian option analytics).
#   2. Build the QuantLib v1.38 reference (FetchContent) and run the Asian
#      must-match gate (formulettes vs QuantLib [vs Sibelius MC if present]),
#      then the two-asset basket gate (formulettes vs QuantLib analytic/MC/PDE).
#   3. If a SibeliusSaga binary is available, run the full example suite
#      (run_examples.sh) against recorded goldens.
#
# Each stage is best-effort: a stage that cannot run (missing binary) is
# SKIPPED, not failed. A stage that runs and fails makes ci.sh exit non-zero.
#
# Usage:
#   ./ci.sh                      # everything possible
#   ./ci.sh --no-quantlib        # skip the (slow) QuantLib build
#   SIBELIUS_BIN=/path/SibeliusSaga ./ci.sh
#
# Env:
#   SIBELIUS_BIN   path to SibeliusSaga (optional; enables MC + example suite)
# ============================================================================
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

WANT_QL=true
for a in "$@"; do case "$a" in --no-quantlib) WANT_QL=false ;; esac; done

GEN="Unix Makefiles"; command -v ninja >/dev/null 2>&1 && GEN="Ninja"

# Build parallelism. MUST be an explicit number: a bare `-j` means UNLIMITED
# jobs under Unix Makefiles (and ninja's own ncpu+2 default otherwise), and an
# explicit -j on the command line overrides MAKEFLAGS — so this cannot be capped
# from the environment and has to live here. QuantLib's template-heavy TUs run
# ~1-1.5 GB per compiler, so the default is deliberately well under core count.
BUILD_JOBS="${BUILD_JOBS:-4}"
fail=0

echo "############################################################"
echo "# price-master-examples CI"
echo "############################################################"

# --- 1. formulettes analytics + unit tests ---------------------------------
echo "== [1/3] formulettes: build + unit tests =="
if cmake -S formulettes -B formulettes/build -G "$GEN" -DCMAKE_BUILD_TYPE=Release -DFORMULETTES_TESTS=ON >/tmp/pme_f_cfg.log 2>&1 \
   && cmake --build formulettes/build -j"$BUILD_JOBS" >/tmp/pme_f_bld.log 2>&1; then
  if ./formulettes/build/TestSibeliusFormulettes "" >/tmp/pme_f_test.log 2>&1; then
    echo "   formulettes: OK"
  else
    echo "   formulettes: TESTS FAILED"; tail -5 /tmp/pme_f_test.log; fail=1
  fi
else
  echo "   formulettes: BUILD FAILED"; tail -15 /tmp/pme_f_bld.log /tmp/pme_f_cfg.log; fail=1
fi

# --- 2. QuantLib reference + must-match gate -------------------------------
echo "== [2/3] Asian must-match gate (formulettes vs QuantLib vs MC) =="
QLFLAG=""; [ "$WANT_QL" = false ] && QLFLAG="--no-quantlib"
if ./run_asian_compare.sh $QLFLAG; then
  echo "   compare gate: OK"
else
  echo "   compare gate: FAILED"; fail=1
fi

# --- 2a. two-asset basket must-match gate ----------------------------------
# formulettes Stulz vs QuantLib StulzEngine vs QuantLib MC vs QuantLib 2-D PDE.
# The engine supplies no leg here (single-asset MC, 1-D PDE only).
echo "== [2a] basket must-match gate (formulettes vs QuantLib analytic/MC/PDE) =="
if ./run_basket_compare.sh $QLFLAG; then
  echo "   basket gate: OK"
else
  echo "   basket gate: FAILED"; fail=1
fi

# --- 2b. shipped demo binaries: reassemble + verify sha256 -----------------
# Deterministic on any platform with sha256sum/shasum; skipped if no parts.
echo "== [2b] bin/ split demo binaries: reassemble + sha256 =="
if ls bin/SibeliusSaga-*.part00 >/dev/null 2>&1; then
  if ( cd bin && ./reassemble.sh ); then
    echo "   bin/ reassembly: OK"
  else
    echo "   bin/ reassembly: FAILED"; fail=1
  fi
else
  echo "   bin/ reassembly: SKIP (no split parts present)"
fi

# --- 3. full example suite (needs SibeliusSaga) ----------------------------
# Binary resolution lives in run_examples.sh and NOWHERE ELSE. This stage used
# to re-implement it with a DIFFERENT order — the two sibling dev builds ahead
# of bin/ — so whatever stale artifact happened to sit in
# ../Sibelius/build_release silently outranked the sha256-verified binary the
# repo actually ships. On 2026-08-12 that scored 51/57: six local-vol / PDE
# exotic examples "failed" only because that dev build predated the endpoints
# they exercise. The gate was measuring a binary nobody asked it to measure.
#
# Same defect shape as the Asian gate's missing MC leg (see run_asian_compare.sh):
# a comparison quietly run against the wrong inputs still prints a verdict. If
# you want a specific binary, export SIBELIUS_BIN — run_examples.sh honours it
# ahead of everything else. Do not add a second resolver here.
echo "== [3/3] example suite (run_examples.sh) =="
if [ -n "${SIBELIUS_BIN:-}" ] \
   || ls bin/SibeliusSaga-*.part00 >/dev/null 2>&1 \
   || [ -x "$ROOT/../Sibelius/build_release/SibeliusSaga" ] \
   || [ -x "$ROOT/../Sibelius/build_metal/SibeliusSaga" ]; then
  if ./run_examples.sh; then
    echo "   example suite: OK"
  else
    echo "   example suite: FAILED"; fail=1
  fi
else
  echo "   example suite: SKIP (no SibeliusSaga binary anywhere: no SIBELIUS_BIN,"
  echo "                        no bin/SibeliusSaga-*.part00, no sibling dev build)"
fi

echo "############################################################"
if [ "$fail" -eq 0 ]; then echo "# price-master-examples CI: ALL GREEN"; else echo "# price-master-examples CI: FAILURES"; fi
echo "############################################################"
exit "$fail"
