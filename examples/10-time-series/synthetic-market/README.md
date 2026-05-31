# Synthetic Market Generator

## What it demonstrates

`AriaSyntheticMarket/1` generates a complete, internally-consistent **fake market** for N assets in a single call: a positive-definite correlation matrix, a sampled Heston parameter set, per-asset spots and rates, and a ready-to-use JSON market blob. This is handy for seeding tests, demos, or multi-asset scenario runs without needing real market data. Setting `seed 12345` makes the output fully reproducible.

## Input

**Endpoint:** `AriaSyntheticMarket/1`

| Parameter | Value |
|---|---|
| num_assets | 3 |
| seed | 12345 |

See [`input.json`](input.json) for the full request.

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/10-time-series/synthetic-market/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "correlation": [
    [1.0,     0.1151, -0.3985],
    [0.1151,  1.0,     0.8309],
    [-0.3985, 0.8309,  1.0   ]
  ],
  "heston_params": {
    "V0": 0.03991, "kappa": 1.1974, "theta": 0.08139,
    "xi": 0.11339, "rho": -0.72510
  },
  "json": "{ \"spots\": {\"ASSET_0\": 183.52, ...}, \"rates\": {...}, ... }"
}
```

Full output (including the embedded `json` market blob) in [`expected/input.expected.json`](expected/input.expected.json).

## Interpretation

The `correlation` matrix is symmetric with unit diagonal and positive-definite — a valid correlation structure for 3 assets. Asset 1 and Asset 2 are highly correlated (0.83), while Asset 0 is mildly anti-correlated with Asset 2 (−0.40). The single `heston_params` block provides a sampled stochastic-vol parameterisation shared across assets. The `json` field is a pre-formatted market blob that can be passed directly to multi-asset pricing endpoints, avoiding manual construction of consistent spot/rate/vol inputs.
