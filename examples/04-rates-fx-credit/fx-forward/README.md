# FX Forward (USDKRW) — Monte Carlo Pricing

## What it demonstrates

Monte Carlo pricing of an FX forward on USDKRW: pays `1000 * (fx - 1320)` at 2026-06-15,
using the `fxrate("USDKRW")` builtin to sample the simulated spot rate at expiry. Demonstrates
how Aria's FX builtins integrate naturally with the path-based MC engine.

## Input

**Endpoint:** `AriaMCPrice/1`

| Parameter | Value |
|-----------|-------|
| strike | 1320 |
| notional multiplier | 1000 |
| fx_rate (spot) | 1340 |
| vol | 0.10 |
| r | 0.04 |
| T | 1 year |
| paths | 32768 |
| seed | 42 |
| rng | portable |

The inline script uses the Aria builtin: `fxrate("USDKRW")`.

See [`input.json`](input.json) for the full request payload.

## Run

```bash
./run_examples.sh

# or single invocation:
"$SIBELIUS_BIN" examples/04-rates-fx-credit/fx-forward/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price":19215.7890625}
```

## Interpretation

The current spot rate (1340) is above the forward strike (1320), putting the long-forward
position in-the-money. The price (~19,216 currency units) represents the discounted expected
value of `1000 * (forward_USDKRW - 1320)` across 32,768 paths. The positive sign confirms
the long holder benefits from the spot being above the delivery price.
