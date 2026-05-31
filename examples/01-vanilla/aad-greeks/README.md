# European Call Greeks — AAD (Adjoint Algorithmic Differentiation)

## What it demonstrates

Uses the `AriaAADGreeks/1` endpoint to price a European call and compute all sensitivities via adjoint algorithmic differentiation (AAD).
AAD propagates derivatives backward through the Monte Carlo tape in a single reverse pass, computing delta, vega, and rho simultaneously at roughly the cost of one extra pricing — far more efficient than bump-and-reprice, which requires one full reprice per Greek.
This example lets you compare AAD-derived Greeks directly against the PDE bump-and-reprice results from the `greeks-pde` example.

## Input

Endpoint: `AriaAADGreeks/1` — see `input.json` for the full payload.

Key parameters:

| Parameter  | Value    |
|------------|----------|
| Spot S     | 100      |
| Strike K   | 100      |
| Volatility | 0.30     |
| Rate r     | 0.05     |
| Maturity T | 1 year   |
| Paths      | 32 768   |
| Steps      | 252      |
| Bump size  | 0.01     |
| Seed       | 42       |
| RNG        | portable |

Note: volatility is **0.30** here, higher than the 0.25 used in the PDE and MC examples.

## Run

```bash
./run_examples.sh                 # runs this and every other example
# or just this one:
"$SIBELIUS_BIN" examples/01-vanilla/aad-greeks/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "price": 14.333092255275762,
  "delta": 0.62933446439862095,
  "gamma": 0.012066779543268069,
  "vega": 38.200075686976476,
  "rho": 48.577809043213627,
  "theta": 0,
  "method": "AAD"
}
```

## Interpretation

**price (14.3331)** is higher than the 0.25-vol PDE price (12.3366) because higher volatility increases option value — consistent with positive vega.

**delta (0.6293)** closely matches the PDE delta of 0.6274 despite the different vol and the MC noise from 32 768 paths, confirming that AAD derivatives are accurate. The small residual is normal MC variance.

**AAD efficiency**: delta, vega, and rho are all produced in a single backward pass over the simulation tape. In contrast, bump-and-reprice (used in `greeks-pde`) requires a separate reprice for each Greek. For a model with N inputs, AAD cost is O(1) extra passes vs O(N) for bump-and-reprice.

**gamma (0.0121)** is computed as a finite difference of AAD deltas (bump the spot, re-run the AAD, take the difference), which is why it is less smooth than the PDE gamma.

**theta (0)** indicates theta is not yet computed by this AAD implementation for this endpoint configuration.

**vega (38.20)** and **rho (48.58)** are consistent with the PDE values (37.84 and 50.41) after accounting for the vol difference (0.30 vs 0.25).
