# Catalog — what the engine exposes, and what is (not yet) an example here

This repo ships a curated subset of the Aria engine's capabilities. This file
is the **full inventory** so you can see what exists and what is still on the
backlog. Items marked **✔ example** have a worked example in `examples/`; items
marked **✱ backlog** exist in the engine (and usually have an internal test
fixture) but are not yet represented here. More will be added over time.

The authoritative behaviour lives in the engine's own tests and `Aria*.md`
feature docs in the `../Sibelius` repository; this catalog points at endpoints,
not at source.

---

## Demo binaries & capacity limits

The prebuilt binaries in [`bin/`](bin/) are **demo** builds. They are fully
accurate except for one limit: **generic scripted Monte-Carlo is capped at
16,384 paths** (`AriaMCPrice/1`, `AriaMCPriceLV/1`, `AriaGPUPrice/1`,
`AriaQMCPrice/1` when given an arbitrary user script, and `AriaBookPrice/1`
unless every trade in the book is a recognized payoff). **PDE is never capped**,
and the **recognized vanilla payoff families — vanilla European, barrier, asian,
american, lookback — are never capped**, at full accuracy, under any model
(Black-Scholes, Dupire local-vol, hybrid-LV). Capped replies carry
`"demo_capped": true` and `"num_paths_requested"`. Full details, and a
copy-paste demonstration, in [`bin/README.md`](bin/README.md).

Consequences visible in this repo: the recognized-payoff examples (european
call, barrier, the `asian-*`, `lookback-floating`, `barrier-localvol`) run at
their full requested path counts; the other scripted exotics (autocall, TARN,
snowball, cliquet, worst-of, range-accrual) and the rate/FX/credit MC examples
run at the 16,384-path demo ceiling, so their inputs and goldens are set there
(and are reproducible on a full engine build too).

## JSON CLI endpoints

The engine exposes 33 JSON command endpoints (called `Name/1`). Each takes
`{"name": "<Endpoint>/1", "arguments": [ { ... } ]}` and returns a JSON object.

### Pricing — Monte Carlo / PDE / closed form

| Endpoint | Status | Notes |
|----------|--------|-------|
| `AriaMCPrice/1` | ✔ example | CPU Monte Carlo on an Aria contract. Used by european-call, barrier, all exotics (incl. Asian), ir-swap, fx-forward, credit-leg. |
| `AriaMCPriceLV/1` | ✔ example | CPU Monte Carlo under a selectable model: `dynamics` = `bs` \| `dupire` (local vol) \| `hybrid_lv` (EQ×FX local vol, quanto). `02-exotics/asian-arithmetic-localvol`, `asian-quanto-hybridlv`. |
| `AriaGPUPrice/1` | ✔ example | GPU Monte Carlo (CUDA/Metal). `07-gpu/gpu-mc-price`. Supports `"deterministic"` and `"antithetic"`. |
| `AriaQMCPrice/1` | ✔ example | GPU quasi-Monte-Carlo (Sobol). `07-gpu/gpu-qmc-price`. |
| `AriaLSMPrice/1` | ✔ example | Longstaff-Schwartz American MC (auto GPU), **Black-Scholes** dynamics. `01-vanilla/american-put-lsm`, `07-gpu/gpu-lsm-american`. |
| `AriaPDEPriceLV/1` | ✔ example | Vanilla European/**American** PDE under **local volatility** (flat scalar or Dupire surface). Deterministic (uncapped). Returns price, european leg + early-exercise premium. `01-vanilla/american-put-localvol`. |
| `AriaHestonCF/1` | ✔ example | Heston via characteristic-function / Fourier. `03-models/heston-closed-form`. |
| `AriaRoughVolPrice/1` | ✔ example | Rough Bergomi (rBergomi) MC smile. `03-models/rough-vol-smile`. |
| `AriaMultiCurvePrice/1` | ✔ example | Pricing under a bootstrapped OIS/forecast curve. `04-.../multicurve-price-call`. |
| `AriaPrice/1` | ✱ backlog | Legacy single-trade pricer in the older `JsonAPI.cpp` surface (not the Aria-contract path). |

### Greeks & sensitivities

| Endpoint | Status | Notes |
|----------|--------|-------|
| `AriaGreeks/1` | ✔ example | Bump-and-reprice Greeks; `method` = `pde` or `gpu`. `01-vanilla/greeks-pde`. |
| `AriaAADGreeks/1` | ✔ example | Adjoint algorithmic differentiation — all Greeks in one backward pass. `01-vanilla/aad-greeks`. |

### Calibration & curves

| Endpoint | Status | Notes |
|----------|--------|-------|
| `AriaCalibrate/1` | ✔ example | Heston and SABR calibration to a vol surface. `08-calibration/heston`, `08-calibration/sabr`. |
| `AriaMultiCurveBootstrap/1` | ✔ example | Bootstrap a zero curve from par swap rates. `04-.../multicurve-bootstrap`. |
| `AriaMultiCurveQuery/1` | ✔ example | Query forwards + LIBOR-OIS tenor basis across bootstrapped curves. `04-rates-fx-credit/multicurve-query`. |

### Risk, XVA, regulatory capital

| Endpoint | Status | Notes |
|----------|--------|-------|
| `AriaXVAOnContract/1` | ✔ example | CVA/DVA/FVA/MVA/KVA + PFE on an Aria contract. `05-risk/xva-vanilla-call`, plus a wrong-way-risk + CSA-collateral variant `05-risk/xva-wwr-csa`. |
| `AriaXVA/1` | ✔ example | Book/portfolio-level XVA (distinct from the on-contract one). `05-risk/xva-book`. |
| `AriaRiskCapital/1` | ✔ example | ISDA SIMM and FRTB-SA. `05-risk/risk-capital-simm`, `risk-capital-frtb-sa`. FRTB-IMA variant is backlog (fixture `aria_riskcap_frtb_ima`). |
| `AriaBookPrice/1` | ✔ example | Multi-trade book PV + per-trade PVs (+optional PFE). `05-risk/book-price`. Demo cap applies unless every trade is a recognized payoff. |
| `AriaQuotePrice/1` | ✔ example | Two-way quote from hedging costs. `05-risk/quote-price`. |
| `AriaPnLExplain/1` | ✔ example | Day-over-day PnL attribution (rates book). `05-risk/pnl-explain`. A multi-asset (IR+CR+FX) variant is backlog (fixture `aria_pnl_explain_multi`). |
| `AriaSpotLadderPnL/1` | ✔ example | Spot-ladder PnL explain across a spot grid. `05-risk/spot-ladder-pnl`. |
| `AriaScenario/1` | ✔ example | Spot × vol stress grid. `05-risk/scenario-grid`. |
| `AriaBacktest/1` | ✔ example | Simulated daily PnL + VaR. `05-risk/var-backtest`. |

### Vol surface & validation

| Endpoint | Status | Notes |
|----------|--------|-------|
| `AriaArbFilter/1` | ✔ example | Detect + repair calendar/butterfly arbitrage on a vol surface. `09-vol-surface/arb-filter`. |
| `AriaSyntheticMarket/1` | ✔ example | Generate a synthetic multi-asset market (correlation + Heston params + spots/rates). `10-time-series/synthetic-market`. |
| `AriaValidate/1` | ✔ example | Cross-method price validation (BS vs QL vs Heston-CF vs PDE vs MC). `09-vol-surface/cross-method-validate`. |
| `AriaTimeSeries/1` | ✔ example | Simulate GBM / Heston time-series paths. `10-time-series/gbm`, `10-time-series/heston`. |

### Machine learning

| Endpoint | Status | Notes |
|----------|--------|-------|
| `AriaTrainDNN/1` | ✔ example | Train a DNN repricer on simulated prices. `06-ml/dnn-train-reprice` (step 1). Many model variants exist as backlog fixtures (param-LV, Dupire, hybrid-LV quanto, cliquet, TARN, snowball). |
| `AriaRepriceDNN/1` | ✔ example | Reprice instantly with a trained DNN. `06-ml/dnn-train-reprice` (step 2). |
| `AriaBenchmarkDNN/1` | ✱ backlog | Benchmark DNN reprice vs MC (CPU/Metal). Fixtures `aria_benchmark_dnn_*`. |
| `AriaDeepHedgeTrain/1` | ✔ example | RL (REINFORCE) hedging-policy training. `06-ml/deep-hedge` (step 1). |
| `AriaDeepHedgeEvaluate/1` | ✔ example | Score the policy vs BS-delta. `06-ml/deep-hedge` (step 2). |

---

## Exotic payoff scripts (`payoffs/*.aria`)

Shipped and used as examples: `korean_autocall_3y`, `worst_of_autocall`,
`tarn`, `snowball`, `snowblade` (`02-exotics`), `cds`, `rate_digital`
(`04-rates-fx-credit`), `cliquet`, `range_accrual`,
`asian_{arith,geo}_{call,put}`, `asian_quanto_arith_call` (`02-exotics`; see
[docs/ASIAN_OPTIONS.md](docs/ASIAN_OPTIONS.md) — priced 3 ways and cross-checked
against the Apache `formulettes` analytics and QuantLib v1.38). The engine's
own test corpus additionally includes payoff scripts not yet mirrored here —
**✱ backlog**: `quanto_call`, `fx_call`, `ir_swap_dualleg`, `period_schedule`,
`daycount_demo`. These exercise day-count conventions, multi-leg IR, and
FX/quanto payoffs.

---

## Capabilities with no JSON-CLI example yet (✱ backlog)

These exist in the engine and are covered by its native C++ tests, but have no
JSON endpoint wired here (some have none at all). Candidates for future
examples or for documentation-only entries:

- **CPU AAD** (the on-CPU adjoint engine behind `AriaAADGreeks`), and **GPU AAD**
  (CUDA/Metal forward+backward kernels).
- **Local volatility (Dupire) PDE** and **PDE 2D** solvers.
- **Multi-asset Heston** and **multi-Heston** correlation models.
- **Rough-vol calibration** (offline calibration of rBergomi to a surface).
- **Multi-asset / portfolio deep hedging** (beyond the single-option demo here).
- **ISDA SIMM internals / FRTB-IMA**, wrong-way-risk and collateral (CSA) XVA,
  KVA/MVA detail.
- **Korean autocall analytics** (closed-form/semi-analytic, distinct from the MC
  payoff script), basket / barrier / quanto analytics.
- **DNN architecture plugins** (pluggable network architectures via a stable C
  ABI) — planned, not shipped.
- **Vol-tools / broker-format surface** stack: `VolGrid`, `ImpliedBrokerVol`,
  `PriceVanillaBrokersFormat`, `UpdateParametrizedVolSurfacesFrom{Brokers,Rates}`,
  `BootstrapForwards`, `Update3Columns`, `ReinterpretVolParameters` — the legacy
  production surface-calibration and vanilla-pricing path (large broker-format
  JSON inputs).
- **ChaiScript bridge**, **streaming / batch / distributed book** pricing
  (controller + worker over TCP), **rabbitmq** transport.

---

## Backlog (to be added as examples later)

In rough priority order (earlier tranches — calibration, arb filter, validate,
book/WWR XVA, time series, multi-curve query, and several payoffs — have since
been added; see ✔ above):

1. Remaining exotic payoffs: `quanto_call`, `fx_call`, `ir_swap_dualleg`,
   `period_schedule`, `daycount_demo`.
2. DNN repricer variants (param-LV, Dupire, hybrid-LV quanto) + `AriaBenchmarkDNN`.
3. `AriaRiskCapital` FRTB-IMA; multi-asset PnL explain (`aria_pnl_explain_multi`).
4. AAD on GPU, local-vol / PDE-2D, multi-asset Heston, portfolio deep hedging.

When adding one: drop an `input.json` (+ any `.aria` into `payoffs/`), write a
`README.md`, run `./run_examples.sh --update` to record the golden, then a plain
`./run_examples.sh` to confirm it diffs green.
