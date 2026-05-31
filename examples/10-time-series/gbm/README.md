# Time Series — Geometric Brownian Motion Path

## What it demonstrates

`AriaTimeSeries/1` simulates a single 60-day price path under **Geometric Brownian Motion** (GBM). Each state in the output records the day index, time, spot, vol, and rate. Under GBM, vol and rate are constant throughout the path — only the spot moves stochastically. Setting `seed 42` makes the path exactly reproducible on a given build, which is useful for feeding downstream backtests, scenario tools, or golden-file tests.

## Input

**Endpoint:** `AriaTimeSeries/1`

| Parameter | Value |
|---|---|
| model | gbm |
| spot | 100 |
| vol | 0.20 |
| rate | 0.05 |
| num_days | 60 |
| seed | 42 |

See [`input.json`](input.json) for the full request.

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/10-time-series/gbm/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "model": "gbm",
  "num_days": 60,
  "states": [
    {"day": 0,  "time": 0,    "spot": 100.0,    "vol": 0.20, "rate": 0.05},
    {"day": 1,  "time": 0.00274, "spot": 100.6635, "vol": 0.20, "rate": 0.05},
    {"day": 2,  "time": 0.00548, "spot": 99.9800,  "vol": 0.20, "rate": 0.05},
    "..."
  ]
}
```

Full 61-state array in [`expected/input.expected.json`](expected/input.expected.json).

## Interpretation

Each state step is one calendar day (1/365 year). `vol` and `rate` remain flat at 0.20 and 0.05 throughout — the defining characteristic of GBM. The spot diffuses log-normally around the initial 100. Time-series paths are seed-deterministic per build; the values here were recorded on this machine. Compare with `10-time-series/heston`, where `vol` itself evolves stochastically day to day.
