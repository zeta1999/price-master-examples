# Time Series — Heston Stochastic Volatility Path

## What it demonstrates

`AriaTimeSeries/1` simulates a single 60-day price path under the **Heston stochastic volatility** model. Unlike GBM, the `vol` field now evolves day to day: variance is mean-reverting (kappa=2, theta=0.04 → long-run vol 20%) and negatively correlated with spot (rho=-0.7), so vol tends to rise as spot falls. This produces the realistic vol-of-vol and skew dynamics absent from GBM.

## Input

**Endpoint:** `AriaTimeSeries/1`

| Parameter | Value |
|---|---|
| model | heston |
| spot | 100 |
| rate | 0.05 |
| seed | 42 |
| num_days | 60 |
| V0 | 0.04 (initial variance → vol 20%) |
| kappa | 2.0 |
| theta | 0.04 (long-run variance) |
| xi | 0.3 (vol-of-vol) |
| rho | -0.7 |

See [`input.json`](input.json) for the full request.

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/10-time-series/heston/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "model": "heston",
  "num_days": 60,
  "states": [
    {"day": 0, "spot": 100.0,   "vol": 0.20,    "...": "..."},
    {"day": 1, "spot": 99.0667, "vol": 0.20481,  "...": "..."},
    {"day": 2, "spot": 98.2893, "vol": 0.21732,  "...": "..."},
    "..."
  ]
}
```

Full 61-state array in [`expected/input.expected.json`](expected/input.expected.json).

## Interpretation

The key difference from GBM: `vol` moves at every step. Variance mean-reverts toward sqrt(theta)=20% with speed kappa=2, and with rho=-0.7 a spot drop tends to push vol up — the leverage effect. xi=0.3 controls how noisy the variance process itself is. Same seed-deterministic note as the GBM example; values were recorded on this machine. Compare with `10-time-series/gbm` to see the constant-vol baseline.
