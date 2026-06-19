# Asian (Average-Rate) Options

Asian options pay on the **average** of the underlying over a set of observation
dates rather than its terminal value. This repo prices them three independent
ways and checks they agree ("must match"):

1. **Analytics** — `formulettes` closed forms (Apache-2.0, vendored here).
2. **QuantLib** — pinned **v1.38**, built from source via FetchContent.
3. **Sibelius Monte Carlo** — the Aria payoff scripts run by `SibeliusSaga`.

## Payoff types

| Average | Call payoff | Closed form? |
|---------|-------------|--------------|
| Arithmetic | `max( mean(S) − K , 0 )` | No — approximated (Turnbull-Wakeman / Levy) |
| Geometric  | `max( exp(mean(log S)) − K , 0 )` | **Yes — exact** (the geometric average of a GBM is lognormal) |

Puts are `max(K − avg, 0)`. The geometric average is always ≤ the arithmetic
average (AM-GM), so the geometric price is below the arithmetic price.

## The formulas (`formulettes/AsianAnalytics.h`)

Generalised Black-Scholes uses cost-of-carry `b = r − q`.

- **Geometric, continuous** (Kemna-Vorst) — exact via BS with
  `vol_A = σ/√3`, `b_A = ½(b − σ²/6)`.
- **Geometric, discrete** — exact: `ln G` is normal with
  `mean = ln S + (b − σ²/2)·t̄` and `var = (σ²/n²)·Σᵢⱼ min(tᵢ,tⱼ)`.
- **Arithmetic (Turnbull-Wakeman / Levy)** — match the first two moments `M₁,M₂`
  of the average to a lognormal, then price with BS at `b_A = ln(M₁/S)/T`,
  `vol_A = √(ln(M₂/M₁²)/T)`. Continuous and discrete-fixing variants.

Published anchor: continuous geometric **put** for S=80, K=85, T=0.25, r=0.05,
b=0.08, σ=0.20 is **4.6922** (Haug 2007, pp.96-97; QuantLib's analytic test).

## Averaging convention (important)

The Aria MC endpoints map every `when(date)` to the **final** simulation step, so
the Asian payoffs accumulate the average on **every** step. With `num_steps`
steps over `[0,T]` the samples land at `tᵢ = T·i/num_steps`, i = 1..num_steps —
i.e. `EquallySpacedFixings(num_steps, T)`. The analytics and QuantLib references
use this same schedule, which is why the discrete prices match. (QuantLib places
fixings on calendar dates `today + round(i·T·365/n)` days, so its discrete
geometric matches the analytic to ~1e-3, not 1e-8; the **continuous** geometric
matches to ~1e-8 — that's the tight headline check.)

Aria has no `sqrt`/`pow`, so the geometric payoffs use `log`/`exp`.

## Examples and which model each uses

| Example (`examples/02-exotics/`) | Endpoint | Model | Validation |
|---|---|---|---|
| `asian-geometric-bs`     | `AriaMCPrice/1`   | Black-Scholes        | golden + exact analytic |
| `asian-arithmetic-bs`    | `AriaMCPrice/1`   | Black-Scholes        | golden + Turnbull-Wakeman |
| `asian-arithmetic-localvol` | `AriaMCPriceLV/1` | Local vol (Dupire) | structural; flat surface == BS |
| `asian-quanto-hybridlv`  | `AriaMCPriceLV/1` | Hybrid LV (EQ×FX)   | structural; runs clean |

`AriaMCPriceLV/1` (added for this work) prices an Aria contract under
`dynamics = "bs" | "dupire" | "hybrid_lv"`. Local-vol / hybrid-LV MC uses
`std::normal_distribution`, which is not bit-reproducible across platforms, so
those examples are run-clean ("structural") rather than golden-diffed.

## Running the checks

```bash
# Analytics-only CLI:
formulettes/build/asian_cli --type geo  --avg cont --cp put  --S 80 --K 85 --T 0.25 --r 0.05 --b 0.08 --v 0.20
formulettes/build/asian_cli --type arith --avg disc --cp call --S 100 --K 100 --T 1 --r 0.05 --b 0.05 --v 0.20 --n 252

# The full must-match gate (builds QuantLib v1.38 once, then compares):
./run_asian_compare.sh
#   formulettes vs QuantLib (exact continuous geometric, |Δ|<1e-4)
#   Sibelius MC vs analytics (Monte-Carlo band)

# Everything (analytics + QuantLib + example suite):
SIBELIUS_BIN=../Sibelius/build_release/SibeliusSaga ./ci.sh
```

## Reproducible builds & platforms

QuantLib is pinned to **v1.38** and built from source (FetchContent + Boost), so
the reference prices are identical on macOS, linux/amd64 and linux/arm64. A
`.devcontainer` (Ubuntu 24.04) provides a clean, arch-agnostic environment; see
[`../.devcontainer`](../.devcontainer). The first QuantLib build is slow
(~10-20 min) and cached afterwards.
