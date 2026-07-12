<div align="center">

# 🎻 Price-Master Examples

**Best-of, runnable examples for the _Sibelius_ / _Aria_ quantitative pricing engine — vanilla &
exotic options, Greeks, rough vol, rates/FX/credit, XVA, regulatory capital, book risk, ML
repricing & deep hedging — each with the maths explained and a recorded expected output.**

`PREBUILT DEMO BINARIES` · `NO SOURCE SHIPPED` · `PORTABLE-RNG GOLDENS` · `JSON + .aria INPUTS`

</div>

> **This repository contains no Sibelius source code.** The examples are *inputs* (JSON command
> files and `.aria` payoff scripts) and *documentation*. It also ships ready-to-run **demo**
> `SibeliusSaga` binaries in [`bin/`](bin/) (Linux amd64/arm64 ± CUDA, macOS arm64/Metal) so you
> can run everything without building — these cap *generic scripted* Monte-Carlo at 16,384 paths,
> while PDE and the recognized vanilla payoffs (vanilla/barrier/asian/american/lookback) stay
> unrestricted ([bin/README.md](bin/README.md)). You can also build an uncapped binary yourself
> from the sibling [`../Sibelius`](https://github.com/zeta1999/Sibelius) repo — see
> [TESTING.md](TESTING.md).

```text
   ┌──────────┐    build     ┌──────────────┐   input.json + payoffs/*.aria   ┌────────────┐
   │ Sibelius │ ───────────▶ │ SibeliusSaga │ ◀────────────────────────────── │  examples  │
   │ (source) │  TESTING.md  │   (binary)   │ ──────────▶  out.json  ────────▶ │  vs golden │
   └──────────┘              └──────────────┘   portable RNG → bit-reproducible └────────────┘
        no source / no binary in this repo  ·  you bring the engine, these show how to drive it
```

## What's here

```
examples/
  01-vanilla/          European call vs Black-Scholes, American (LSM), PDE Greeks, AAD Greeks
  02-exotics/          Barrier (BS + local-vol), lookback, Korean autocall, TARN, snowball, worst-of, cliquet, range accrual, Asian (arith/geo, BS/LV/hybrid-LV)
  03-models/           Heston (closed form), rough Bergomi smile
  04-rates-fx-credit/  IR swap, FX forward, credit leg, multi-curve bootstrap + pricing
  05-risk/             XVA, SIMM / FRTB capital, book price, quote, PnL explain, spot ladder, scenario, VaR
  06-ml/               DNN train→reprice, deep hedging (train→evaluate)
  07-gpu/              GPU MC, GPU QMC (Sobol), GPU American LSM   (skipped if no device)
  08-calibration/      Heston calibration, SABR calibration
  09-vol-surface/      Arbitrage filter, cross-method price validation
  10-time-series/      GBM path, Heston path, synthetic multi-asset market
payoffs/               Shared .aria payoff scripts (referenced by the exotics via script_file)
formulettes/           Apache-2.0 closed-form analytics (vendored copy) + asian_cli
quantlib/              QuantLib v1.38 (pinned, FetchContent) Asian reference: asian_ql
lib/validate.py        Standalone tolerant JSON comparator (no Sibelius dependency)
lib/compare_asian.py   Asian "must match" gate: analytics vs QuantLib vs Sibelius MC
run_examples.sh        Locates the binary, runs every example, diffs against goldens
run_asian_compare.sh   Builds the analytics + QuantLib refs and runs the must-match gate
ci.sh                  Manual CI (no GitHub Actions): formulettes + QuantLib + examples
.devcontainer/         Ubuntu 24.04 dev container (linux/amd64 + linux/arm64)
CATALOG.md             Everything the engine exposes — including what is NOT yet an example here
TESTING.md             The validated manual: build the binary, run, expected results
docs/ASIAN_OPTIONS.md  Asian options: theory, conventions, and the 3-way cross-check
```

Each example directory has an `input.json` (or numbered steps like `1-train.json`,
`2-reprice.json`), a `README.md` explaining the maths and how to read the output,
and an `expected/` golden recorded with the engine's **portable RNG** so the
numbers reproduce across machines.

## Quick start

```bash
# 1. Build the SibeliusSaga binary (binary-only) in the sibling repo — see TESTING.md:
cd ../Sibelius && ./build.sh            # or the binary-only recipe in TESTING.md
cd ../price-master-examples

# 2. Run every example and diff against the recorded goldens:
./run_examples.sh
#    -> ../Sibelius/build_release/SibeliusSaga is auto-detected; or:
SIBELIUS_BIN=/path/to/SibeliusSaga ./run_examples.sh
```

A green run prints `Results: N pass, 0 fail, ... ` and exits 0. GPU examples
report `SKIP` when no CUDA/Metal device is present.

## How an example runs

`SibeliusSaga` takes two file arguments — an input JSON command and an output
JSON path:

```bash
"$SIBELIUS_BIN" examples/01-vanilla/european-call-vs-bs/input.json /tmp/out.json
cat /tmp/out.json
# {"price":12.350920164901867,"num_paths":65536,"num_steps":252,"rng":"portable"}
```

Always run from the repository root: the exotics reference their payoff scripts
by the relative path `payoffs/<name>.aria`, and the ML examples write their
trained models to `outputs/`.

## Reproducibility

Monte-Carlo examples set `"rng": "portable"` so the recorded prices are
bit-reproducible across operating systems and compilers. Deterministic endpoints
(closed-form Heston, calibration, capital, scenario grids) don't depend on RNG.
GPU examples are **structural-only** — they must run clean, but their device-
specific numbers are not diffed (the recorded outputs were captured on macOS /
Metal). `run_examples.sh` compares with a tolerant numeric diff (default
relative tolerance `1e-3`); override with `ARIA_REL_TOL` / `ARIA_ABS_TOL`.

See [CATALOG.md](CATALOG.md) for the full list of engine capabilities and which
ones are not yet represented here (more examples will be added over time).
