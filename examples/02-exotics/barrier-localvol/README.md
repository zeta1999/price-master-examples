# Barrier — Down-and-Out Call (Local Volatility / Dupire)

## What it demonstrates

The **down-and-out barrier call** priced under a **Dupire local-volatility**
surface via the `AriaMCPriceLV/1` endpoint (`dynamics:"dupire"`). The same
barrier payoff as [`../barrier-down-and-out`](../barrier-down-and-out) (knocked
out once spot breaches the lower barrier), but evolved along a local-vol
diffusion instead of flat Black-Scholes. Script:
[`../../../payoffs/barrier_down_out_call.aria`](../../../payoffs/barrier_down_out_call.aria).

Two things it shows:

1. **Local vol works for barrier** (not just asian/vanilla). The `dupire` sampler
   is payoff-agnostic — any recognized payoff can be priced under a local-vol
   surface. (Local vol is likewise supported for vanilla, asian and lookback;
   see the `asian-*-localvol` examples.)
2. **Recognized payoffs are exempt from the demo cap under LV too.** This runs
   **100,000 paths** on the demo binaries and keeps them — the cap applies only
   to unrecognized generic scripts, regardless of the pricing model. See
   [../../../bin/README.md](../../../bin/README.md).

This example uses a **flat 0.30** surface, so the price is close to the flat-vol
barrier (a local-vol smile would move it); it is validated by running cleanly
and by full/demo-binary agreement, not by an analytic match.

## Input

- **Endpoint**: `AriaMCPriceLV/1`, **dynamics**: `dupire`
- **Script**: `payoffs/barrier_down_out_call.aria`
- **Spot**: 100, **Barrier**: 80, **Strike**: 100, **Rate**: 0.05, **T**: 1 year
- **Surface**: flat 0.30 local vol
- **Paths**: 100,000 (uncapped — recognized payoff), **Steps**: 252

## Expected

```json
{"dynamics":"dupire","num_paths":100000,"num_steps":252,"price":13.438201767238318}
```

`price ≈ 13.44`. `elapsed_ms` is not compared.
