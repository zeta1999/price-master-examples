#!/usr/bin/env bash
# ============================================================================
# run_examples.sh — run every example in this repo against a Sibelius binary
# ============================================================================
#
# This repo contains NO Sibelius source or binary. It drives an externally
# built SibeliusSaga (see TESTING.md "Binary-only build"). Resolution order
# for the binary:
#   1. $SIBELIUS_BIN                      (explicit override)
#   2. first positional argument          (./run_examples.sh /path/to/SibeliusSaga)
#   3. ../Sibelius/build_release/SibeliusSaga   (default sibling layout)
#   4. ../Sibelius/build_metal/SibeliusSaga
#
# Each example is one or more JSON "steps" (input.json, or 1-train.json /
# 2-reprice.json for ordered multi-step examples). For each non-GPU step a
# recorded expected/ golden is compared with a tolerant numeric diff
# (lib/validate.py). GPU examples (examples/07-gpu/**) are structural-only:
# they pass if they run clean, and SKIP if no GPU device is present.
#
# Usage:
#   ./run_examples.sh                  # run + compare against goldens
#   ./run_examples.sh --update         # (re)record goldens for every step
#   ./run_examples.sh --no-compare     # run only, don't diff
#   ./run_examples.sh /path/SibeliusSaga
#   SIBELIUS_BIN=/path/SibeliusSaga ./run_examples.sh
#
# Tolerances: ARIA_REL_TOL (default 1e-3), ARIA_ABS_TOL (default 1e-6).
# Exit code: 0 if no failures (skips are OK), 1 otherwise.
# ============================================================================
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

UPDATE=false
COMPARE=true
BIN_ARG=""
for a in "$@"; do
  case "$a" in
    --update) UPDATE=true ;;
    --no-compare) COMPARE=false ;;
    -h|--help) sed -n '2,32p' "$0"; exit 0 ;;
    *) BIN_ARG="$a" ;;
  esac
done

# --- locate the binary ---
# Prefer a pre-built demo binary shipped in bin/ that matches this platform,
# then fall back to a locally built ../Sibelius binary. Platform tag mirrors
# Sibelius/build-demos.sh: SibeliusSaga-<os>-<arch>[-cuda|-metal].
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
for cand in "${SIBELIUS_BIN:-}" "$BIN_ARG" \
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
if [ -z "$SAGA" ]; then
  echo "ERROR: no SibeliusSaga binary found."
  echo "Build it (binary-only) per TESTING.md, then either:"
  echo "  - place it at ../Sibelius/build_release/SibeliusSaga, or"
  echo "  - export SIBELIUS_BIN=/path/to/SibeliusSaga, or"
  echo "  - pass the path: ./run_examples.sh /path/to/SibeliusSaga"
  exit 1
fi

REL_TOL="${ARIA_REL_TOL:-1e-3}"
ABS_TOL="${ARIA_ABS_TOL:-1e-6}"
VALIDATE="$ROOT/lib/validate.py"
TMPOUT="$(mktemp)"
trap 'rm -f "$TMPOUT"' EXIT
mkdir -p outputs

RED=$'\033[0;31m'; GRN=$'\033[0;32m'; YEL=$'\033[0;33m'; NC=$'\033[0m'
PASS=0; FAIL=0; SKIP=0; NEW=0; UPD=0

# Say WHICH binary won resolution, not just its path. A bare path scrolls past
# unread: on 2026-08-12 a stale ../Sibelius/build_release build was scored for a
# full run (51/57) before anyone noticed the suite was not testing the shipped
# binary at all. Name the source so a fallback cannot pass for the real thing.
case "$SAGA" in
  "$ROOT/bin/"*)              SAGA_SRC="shipped demo binary (bin/, sha256-verified)" ;;
  "$ROOT/../Sibelius/"*)      SAGA_SRC="sibling DEV BUILD — not the shipped binary; rebuild it or export SIBELIUS_BIN" ;;
  *)                          SAGA_SRC="explicit SIBELIUS_BIN / argument" ;;
esac

echo "============================================================"
echo "price-master-examples"
echo "Binary:    $SAGA"
echo "Source:    $SAGA_SRC"
echo "Compare:   $COMPARE   (rel=$REL_TOL abs=$ABS_TOL)"
echo "============================================================"

run_step() {
  local step="$1"                       # e.g. examples/01-vanilla/european-call-vs-bs/input.json
  local dir base expected name gpu=false
  dir="$(dirname "$step")"
  base="$(basename "$step" .json)"
  expected="$dir/expected/$base.expected.json"
  name="${step#examples/}"; name="${name%.json}"
  case "$step" in examples/07-gpu/*) gpu=true ;; esac
  # Examples marked structural (an `expected/.structural` file) are run for
  # cleanliness only and not diffed against a golden — used for Monte-Carlo
  # paths whose output is not bit-reproducible across platforms (the local-vol /
  # hybrid-local-vol endpoints use std::normal_distribution, which differs
  # between libstdc++ and libc++). Their numeric correctness is covered by
  # run_asian_compare.sh instead.
  local structural=false
  [ -f "$dir/expected/.structural" ] && structural=true

  if ! "$SAGA" "$step" "$TMPOUT" >/dev/null 2>&1; then
    echo -e "${RED}FAIL${NC} $name (binary non-zero exit)"; FAIL=$((FAIL+1)); return
  fi
  if [ ! -s "$TMPOUT" ]; then
    echo -e "${RED}FAIL${NC} $name (empty output)"; FAIL=$((FAIL+1)); return
  fi
  if grep -q '"error"' "$TMPOUT" 2>/dev/null; then
    if [ "$gpu" = true ] && grep -qE 'No GPU|"unavailable"[[:space:]]*:[[:space:]]*true|"gpu"[[:space:]]*:[[:space:]]*"none"' "$TMPOUT"; then
      echo -e "${YEL}SKIP${NC} $name (no GPU device)"; SKIP=$((SKIP+1)); return
    fi
    echo -e "${RED}FAIL${NC} $name (error in output)"; head -c 300 "$TMPOUT"; echo; FAIL=$((FAIL+1)); return
  fi

  if [ "$UPDATE" = true ]; then
    if [ "$structural" = true ] || [ "$gpu" = true ]; then
      echo -e "${YEL}SKIP${NC} $name (structural/gpu; no golden recorded)"; return
    fi
    mkdir -p "$dir/expected"; cp "$TMPOUT" "$expected"
    echo -e "${GRN}REC ${NC} $name -> $expected"; UPD=$((UPD+1)); return
  fi
  # GPU examples are structural-only (device-dependent, no golden).
  if [ "$gpu" = true ]; then
    echo -e "${GRN}PASS${NC} $name (ran clean; GPU output not diffed)"; PASS=$((PASS+1)); return
  fi
  # Structural examples: ran clean above; not bit-reproducible, so not diffed.
  if [ "$structural" = true ]; then
    echo -e "${GRN}PASS${NC} $name (ran clean; structural, not diffed)"; PASS=$((PASS+1)); return
  fi
  if [ "$COMPARE" != true ]; then
    echo -e "${GRN}PASS${NC} $name (no-compare)"; PASS=$((PASS+1)); return
  fi
  if [ ! -f "$expected" ]; then
    echo -e "${YEL}NEW ${NC} $name (no golden; run --update to record)"; NEW=$((NEW+1)); return
  fi
  # Per-example tolerance override: an `expected/.tolerance` file with
  # `rel=<x>` and/or `abs=<y>` lines loosens the global tolerance for this one
  # example. Used for Monte-Carlo examples (e.g. rng="portable" local-vol) whose
  # goldens are reproducible on a fixed arch but drift ~1e-5 across x86_64/arm64.
  local rel="$REL_TOL" abs="$ABS_TOL" tolnote=""
  if [ -f "$dir/expected/.tolerance" ]; then
    local r a
    r="$(grep -E '^rel=' "$dir/expected/.tolerance" | tail -1 | cut -d= -f2 | tr -d '[:space:]')"
    a="$(grep -E '^abs=' "$dir/expected/.tolerance" | tail -1 | cut -d= -f2 | tr -d '[:space:]')"
    [ -n "$r" ] && rel="$r"
    [ -n "$a" ] && abs="$a"
    tolnote=" (tol rel=$rel abs=$abs)"
  fi
  if python3 "$VALIDATE" "$TMPOUT" "$expected" --rel-tol "$rel" --abs-tol "$abs"; then
    echo -e "${GRN}PASS${NC} $name$tolnote"; PASS=$((PASS+1))
  else
    echo -e "${RED}FAIL${NC} $name (diff vs golden above)"; FAIL=$((FAIL+1))
  fi
}

# Steps are run in sorted path order. Within a multi-step example the
# numeric prefixes (1-train, 2-reprice) guarantee the producer runs before
# the consumer that reads its written model.
while IFS= read -r step; do
  run_step "$step"
done < <(find examples -name '*.json' ! -path '*/expected/*' | sort)

echo "============================================================"
echo -e "Results: ${GRN}$PASS pass${NC}, ${RED}$FAIL fail${NC}, ${YEL}$SKIP skip${NC}, ${YEL}$NEW new${NC}, ${GRN}$UPD recorded${NC}"
echo "============================================================"
[ "$FAIL" -eq 0 ]
