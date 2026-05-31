# European Call — Monte Carlo vs Black-Scholes

## What it demonstrates

Uses the `AriaMCPrice/1` endpoint to price a vanilla European call option via Monte Carlo simulation.
The result is compared against the closed-form Black-Scholes analytical price to validate the MC engine.
This example demonstrates that with enough paths (65 536) and a fixed seed the MC price converges to within ~0.1% of the exact analytical value.

## Input

Endpoint: `AriaMCPrice/1` — see `input.json` for the full payload.

Key parameters:

| Parameter   | Value    |
|-------------|----------|
| Payoff      | `max(S - 100, 0)` (call, strike 100) |
| Spot S      | 100      |
| Volatility  | 0.25     |
| Rate r      | 0.05     |
| Maturity T  | 1 year   |
| Paths       | 65 536   |
| Steps       | 252      |
| Seed        | 42       |
| RNG         | portable |

## Run

```bash
./run_examples.sh                 # runs this and every other example
# or just this one:
"$SIBELIUS_BIN" examples/01-vanilla/european-call-vs-bs/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "price": 12.350920164901867,
  "num_paths": 65536,
  "num_steps": 252,
  "rng": "portable"
}
```

## Interpretation

The MC price of **12.3509** agrees to ~0.1% with the closed-form Black-Scholes value of **≈12.336** (the `greeks-pde` example returns `pv = 12.3366` for identical parameters).
The small residual gap is normal Monte Carlo variance for 65 536 paths.

The `"rng": "portable"` field confirms the portable RNG mode was used: this generator produces bit-identical random draws on every platform and CPU architecture, so the exact price 12.3509... is reproducible on any machine given the same seed.
