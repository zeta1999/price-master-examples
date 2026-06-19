# Asian Options — Implementation Plan

Status: **DRAFT — awaiting approval**
Date: 2026-06-19
Scope decision (confirmed with user):
- **Models:** Black-Scholes (ready), **Local Vol / Dupire** (expose existing engine path),
  **Hybrid LV** (EQ-LV + FX-LV quanto — already in engine, CPU-only). *No Heston / no SLV.*
- **Averaging:** arithmetic **and** geometric (multiplicative).
- **Analytics:** add an Apache-licensed `AsianAnalytics` to `formulettes`; in the
  Black-Scholes case prices from analytics, Sibelius MC, and QuantLib **must match**.
- **QuantLib:** pinned **v1.38** via CMake `FetchContent` (built from source, + Boost).
- **Targets:** macOS, linux/arm64, linux/amd64. `.devcontainer` provided in the examples repo.
- **Layout rule:** `price-master-examples` contains **no Sibelius source** — only a copy of
  `formulettes` (Apache), Aria `.aria` scripts, JSON commands, QuantLib example programs,
  scripts, docs, and the devcontainer. It drives an externally-built `SibeliusSaga` binary.

---

## 0. Background (what exists today)

**formulettes** (`../Sibelius/formulettes/`): header-only, `namespace Sibelius`, `#pragma once`,
inline free functions, custom test harness (`SIBELIUSTEST` / `SibeliusAssert` / `Sibelius::Log`).
Built as static lib `SibeliusFormulettes` + test exe `TestSibeliusFormulettes`.
Has `BlackScholes.h` (`BS()`, `phi()`), `BarrierAnalytics.h`, `BasketAnalytics.h`,
`QuantoAnalytics.h`, `Normal.h`, `Spline.h`. **No Asian code. No license headers.**

**Aria DSL / MC engine** (`../Sibelius/`):
- `var` / `:=`, `when(date, …)`, `spot(asset)`, `cond`, `min`, `max`, `abs`, `log`, `exp`,
  `smooth_step`, `running_max/min`, `prev`, `discount`. **No `sqrt`/`pow`** → use `exp`/`log`.
- Aria-script MC by model:
  - **Black-Scholes:** exposed — `AriaMCPrice/1` (CPU), `AriaGPUPrice/1` (GPU). Hardcoded GBM.
  - **Local Vol (Dupire):** implemented (`price_aria_mc_dupire_sample`, GPU LV surfaces) but only
    reachable via `AriaTrainDNN` / `AriaBenchmarkDNN` (`dynamics:"dupire"`). **Not a clean endpoint.**
  - **Hybrid LV (EQ-LV + FX-LV, quanto):** `price_aria_mc_hybridlv_sample` — CPU only, internal,
    only via `AriaTrainDNN` (`dynamics:"hybrid_lv"`). **Not a clean endpoint. GPU unsupported.**
  - **Heston / SLV:** out of scope.

**QuantLib:** only a minimal compat shim in `../Sibelius/external/quantlib-minimal/`. Real
QuantLib is **not** vendored. For the examples repo we pin real QuantLib v1.38 ourselves.

**Asian closed forms to implement** (BS world):
- **Geometric average (exact):** discrete & continuous geometric-average-price Asian have exact
  Black-Scholes-style closed forms (lognormal average) → reference for *exact* match.
- **Arithmetic average (approx):** Turnbull–Wakeman (Levy moment-matching), Levy, Curran;
  Vorst geometric-conditioning bound; Kemna–Vorst control variate as the MC cross-check.

---

## 1. Engine work — `../Sibelius` repo

### 1a. `formulettes/AsianAnalytics.h` (+ trivial `.cpp`, + tests)
- New header, `namespace Sibelius`, `#pragma once`, include `BlackScholes.h` for `phi()`.
- Functions (discrete + continuous variants where standard):
  - `GeometricAsian(isCall, S, K, T, r, b, v, n)` — **exact** discrete geometric-average price.
  - `GeometricAsianContinuous(isCall, S, K, T, r, b, v)` — exact continuous limit.
  - `ArithmeticAsianTW(isCall, S, K, T, r, b, v, n)` — Turnbull–Wakeman / Levy moment match.
  - `ArithmeticAsianLevy(...)`, `ArithmeticAsianCurran(...)` — additional analytics.
  - Helpers for "in-progress" averaging (running average already accrued, t0<now) — optional.
- `TestAsianAnalytics.{h,cpp}`: `SIBELIUSTEST` cases with published benchmark numbers
  (Haug "Complete Guide to Option Pricing Formulas" Asian tables) within `1e-4`.
- Wire into `formulettes/CMakeLists.txt` (lib + `TestSibeliusFormulettes`).

### 1b. Apache-2.0 license formulettes
- Add `formulettes/LICENSE` (Apache 2.0 text) + `NOTICE`.
- Prepend `// SPDX-License-Identifier: Apache-2.0` + copyright line to every `.h`/`.cpp`
  in `formulettes/`.

### 1c. Expose a clean Aria-script MC endpoint for LV + Hybrid-LV
- Add JSON endpoint(s) in `AriaJsonAPI.cpp` that run an arbitrary Aria script under a chosen
  diffusion via the **existing** `dispatch_direct_mc()` / `price_aria_mc_dupire_sample` /
  `price_aria_mc_hybridlv_sample` paths. Proposed: extend `AriaMCPrice/1` with
  `"dynamics": "bs" | "dupire" | "hybrid_lv"` plus:
  - `dupire`: a `"surface"` spec (strike grid, expiry grid, vol matrix) → `LocalVol`.
  - `hybrid_lv`: EQ-LV surface + FX-LV surface + `rho`, `fx_rate` (quanto), CPU only.
  - default `bs` preserves current behavior (backward compatible).
- Return the same `{price, num_paths, num_steps, rng, elapsed_ms}` shape.
- Add focused engine tests (existing Sibelius test harness) asserting the new endpoint
  reproduces the internal direct-MC numbers and, for BS, matches `AriaMCPrice` default.
- **Verify on this Mac** with `build_release/SibeliusSaga` (full suite ~10+ min; use 600s timeout).

> If exposing the endpoint proves larger than expected, fallback is to drive LV/HLV via the
> already-exposed `AriaBenchmarkDNN` direct-MC dispatch and document that in the examples.

---

## 2. Examples repo work — `../price-master-examples`

### 2a. Copy of Apache formulettes
- `price-master-examples/formulettes/` = copy of the Apache-licensed headers + LICENSE/NOTICE
  + a **standalone** `CMakeLists.txt` (no Sibelius deps) building the analytics lib and a small
  `asian_analytics` CLI used by the comparison harness. Keep a `PROVENANCE.md` noting the
  upstream commit it was copied from.

### 2b. Aria Asian payoffs (`payoffs/`)
- `asian_arith_call.aria` — arithmetic-average-price call: accumulate `sum_S` + `count` on
  observation dates, `avg = sum_S/count`, `max(avg-K,0)` at maturity.
- `asian_geo_call.aria` — geometric: accumulate `sum_log_S`, `geom = exp(sum_log/count)`.
- `asian_arith_put.aria`, `asian_geo_put.aria`.
- `asian_quanto_arith_call.aria` — quanto arithmetic (uses `fxrate()` for hybrid-LV example).

### 2c. JSON command files + example folders (`examples/02-exotics/asian-*/`)
Mirror the existing example layout (`input.json`, `README.md`, `expected/input.expected.json`):
- `asian-geometric-bs/` — `dynamics:"bs"`; **exact** match vs analytics + QuantLib.
- `asian-arithmetic-bs/` — `dynamics:"bs"`; MC vs TW/Levy/Curran analytics vs QuantLib (tolerant).
- `asian-arithmetic-localvol/` — `dynamics:"dupire"` + flat-ish surface that recovers BS as a
  sanity check, plus a skewed surface case.
- `asian-quanto-hybridlv/` — `dynamics:"hybrid_lv"` (CPU), quanto arithmetic Asian.

### 2d. Comparison harness + cross-check (the "must match" gate)
- `lib/compare_asian.py` (or extend `lib/validate.py`): for each BS case, assert
  `|analytics − MC|` and `|analytics − QuantLib|` within tolerances; geometric BS must match
  to tight tol (exact formula vs MC within MC error; analytics vs QuantLib ~1e-8).
- QuantLib example programs in `quantlib/`:
  - `asian_geometric.cpp` (AnalyticDiscreteGeometricAveragePriceAsianEngine),
  - `asian_arithmetic_tw.cpp` (TurnbullWakemanAsianEngine),
  - `asian_arithmetic_mc.cpp` (MCDiscreteArithmeticAPEngine, control-variate).
  - `quantlib/CMakeLists.txt` with `FetchContent` pinned to QuantLib **v1.38** (+ Boost).

### 2e. `.devcontainer`
- `price-master-examples/.devcontainer/devcontainer.json` + `Dockerfile` based on
  `mcr.microsoft.com/devcontainers/base:ubuntu-24.04`; installs cmake/ninja/clang + Boost.
- Multi-arch: build args / `--platform` for `linux/amd64` and `linux/arm64`; documented mac
  (native) path. FetchContent pins QuantLib so the container is reproducible.
- Goal: `Reopen in Container` → `./run_examples.sh` + `./run_quantlib.sh` both green.

### 2f. Scripts & docs (make testing easy)
- Extend `run_examples.sh` to cover the new Asian examples (golden compare as today).
- New `build_formulettes.sh`, `build_quantlib.sh`, `run_quantlib.sh`, `run_asian_compare.sh`.
- Docs: `docs/ASIAN_OPTIONS.md` (theory + formulas + which model→which file),
  update `CATALOG.md`, `README.md`, `TESTING.md`; this plan file lives at
  `docs/ASIAN_OPTIONS_PLAN.md`.

---

## 3. Validation / acceptance criteria
1. `formulettes` builds + `TestSibeliusFormulettes` passes incl. new Asian tests (≤1e-4 vs Haug).
2. Geometric Asian (BS): analytics == QuantLib to ~1e-8; MC within Monte-Carlo error band.
3. Arithmetic Asian (BS): analytics (TW/Levy/Curran) vs MC vs QuantLib all within stated tol.
4. LV example recovers BS price under a flat surface (sanity), runs under a skewed surface.
5. Hybrid-LV quanto example runs (CPU) and is documented as CPU-only.
6. `.devcontainer` builds clean on linux/amd64 + linux/arm64; mac native path documented.
7. `run_examples.sh` + QuantLib harness green; goldens recorded.
8. No Sibelius source committed to `price-master-examples` (only formulettes copy + artifacts).

## 4. Sequencing
1 → 1a/1b (analytics + license, self-contained, testable now)
2 → 1c (expose LV/HLV endpoint, verify on Mac)
3 → 2a/2b/2c (copy formulettes, write payoffs + JSON, record BS goldens, prove match)
4 → 2d (QuantLib programs + comparison gate)
5 → 2e/2f (devcontainer + scripts + docs)
6 → full green run + commit (both repos), goldens recorded

## 5. Open risks
- Exact discrete-geometric convention (observation dates, day-count) must be identical across
  Aria payoff / analytics / QuantLib or the "exact match" fails — pin one convention early.
- `dispatch_direct_mc()` may need light refactor to be callable from a public endpoint.
- QuantLib v1.38 + Boost first build is slow in-container (acceptable; cached after first).
