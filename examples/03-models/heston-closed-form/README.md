# Heston Closed-Form (AriaHestonCF/1)

## What it demonstrates

Prices a European call under the Heston stochastic-volatility model using its
semi-analytic solution: a characteristic-function / Fourier-integral
representation evaluated numerically. No Monte Carlo is involved, so the result
is fully deterministic and independent of any random seed or path count.

## Input

Endpoint: `AriaHestonCF/1`

| Parameter | Value | Meaning |
|-----------|-------|---------|
| `spot` | 100 | Current underlying price |
| `strike` | 100 | Option strike (ATM) |
| `T` | 1.0 | Time to expiry (years) |
| `rate` | 0.05 | Risk-free rate |
| `q` | 0.0 | Continuous dividend yield |
| `V0` | 0.04 | Initial variance (≈ 20% vol) |
| `kappa` | 2.0 | Mean-reversion speed |
| `theta` | 0.04 | Long-run variance (= V0 here) |
| `xi` | 0.3 | Vol-of-vol |
| `rho` | -0.7 | Spot/vol correlation |
| `isCall` | true | European call |

Full request: [`input.json`](input.json)

## Run

```bash
# All examples
./run_examples.sh

# This example only
"$SIBELIUS_BIN" examples/03-models/heston-closed-form/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price":10.394218565150174,"implied_vol":0.19849759684844681}
```

## Interpretation

`V0 = theta = 0.04` means variance both starts at and reverts to its long-run
level of 0.04, equivalent to a 20% flat volatility. The returned Black-Scholes
implied vol of **≈ 19.85%** is slightly below 20% because the negative
spot/vol correlation (`rho = -0.7`) combined with finite vol-of-vol (`xi = 0.3`)
reshapes the risk-neutral distribution, lowering the ATM implied vol marginally
from the naively expected 20%. The price **10.394** is the fair value of the
one-year ATM call under these dynamics. Because this is a closed-form result,
re-running always yields the identical numbers.
