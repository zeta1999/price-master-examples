# Asian — Arithmetic Average-Rate Call (Local Volatility / Dupire)

## What it demonstrates

The same arithmetic Asian payoff priced under a **Dupire local-volatility**
surface via the `AriaMCPriceLV/1` endpoint (`dynamics:"dupire"`). This is the
clean, standalone exposure of the engine's local-vol Monte-Carlo path (it was
previously reachable only through the DNN training/benchmark endpoints).

This example uses a **flat** 0.20 surface, which must reproduce the Black-Scholes
arithmetic price — a strong sanity check that the LV plumbing is correct. Swap in
a skewed `surface` matrix to price genuine local-vol dynamics.

Payoff: [`../../../payoffs/asian_arith_call.aria`](../../../payoffs/asian_arith_call.aria)
(identical to the BS example — only the model changes).

## Input

- **Endpoint**: `AriaMCPriceLV/1`, **dynamics**: `dupire`
- **surface**: flat 0.20 on a coarse `(t_grid, logS_grid)` (bilinear-interpolated)
- **Spot/Strike**: 100 / 100, **Rate**: 0.05, **T**: 1y
- **Paths**: 400 000, **Steps**: 252, **Seed**: 42

## Run

```bash
"$SIBELIUS_BIN" examples/02-exotics/asian-arithmetic-localvol/input.json /tmp/out.json && cat /tmp/out.json
```

## Validation

This example is **structural** in `run_examples.sh` (run-clean, not golden-diffed)
because the local-vol MC uses `std::normal_distribution`, which is not
bit-reproducible across platforms. Its numeric correctness is checked by
[`run_asian_compare.sh`](../../../run_asian_compare.sh): the flat-surface LV price
must match the Black-Scholes arithmetic analytic (≈5.80) within Monte-Carlo error.
