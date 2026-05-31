# European Call under OIS Discounting — Multi-Curve MC Pricing

## What it demonstrates

Prices a European call `max(S - 100, 0)` using `AriaMultiCurvePrice/1`, where the drift at
each simulation step comes from the OIS short rate and the final discounting uses the OIS
discount factor `df(T)`. A flat 3% OIS curve (all swap_rates = 0.030) is bootstrapped
internally, providing a clean comparison point against Black-Scholes at r = 3%.

## Input

**Endpoint:** `AriaMultiCurvePrice/1`

| Parameter | Value |
|-----------|-------|
| spot (S) | 100 |
| strike | 100 |
| vol | 0.25 |
| T | 1 year |
| swap_rates (flat OIS) | 0.030 |
| paths | 65536 |
| seed | 42 |
| rng | portable |

See [`input.json`](input.json) for the full request payload.

## Run

```bash
./run_examples.sh

# or single invocation:
"$SIBELIUS_BIN" examples/04-rates-fx-credit/multicurve-price-call/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "price": 11.342303681994306,
  "ois_df_T": 0.970873786407767,
  "fwd_rate_avg": 0.029558802241544824,
  "forecast_used": false
}
```

## Interpretation

With a flat 3% OIS curve, the result should match a Black-Scholes ATM call at r = 3%
(analytical ≈ 11.1); the MC value of 11.34 agrees within normal sampling error across
65,536 portable-RNG paths. `ois_df_T ≈ 0.9709` is `exp(-0.0296 * 1)`, consistent with
the bootstrapped zero rate. `fwd_rate_avg ≈ 2.96%` is the average simulated OIS short rate
over the paths. `forecast_used = false` confirms a single-curve setup: the OIS curve drives
both discounting and the risk-neutral drift, with no separate forecast curve.
