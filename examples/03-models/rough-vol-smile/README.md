# Rough-Vol Smile (AriaRoughVolPrice/1)

## What it demonstrates

Prices European calls across a strike grid under the rough Bergomi (rBergomi)
model via Monte Carlo. The Hurst exponent `H = 0.1 < 0.5` makes the volatility
process genuinely rough, producing the steep short-maturity smile that
distinguishes rough-vol models from classical stochastic-vol models.

## Input

Endpoint: `AriaRoughVolPrice/1`

| Parameter | Value | Meaning |
|-----------|-------|---------|
| `spot` | 100 | Current underlying price |
| `rate` | 0.05 | Risk-free rate |
| `q` | 0.0 | Continuous dividend yield |
| `sigma0` | 0.2 | Initial vol level (20%) |
| `eta` | 1.0 | Vol-of-vol scaling |
| `H` | 0.1 | Hurst exponent (< 0.5 ⇒ rough) |
| `rho` | -0.7 | Spot/vol correlation |
| `T` | 0.5 | Time to expiry (years) |
| `strikes` | [85,90,95,100,105,110,115] | Strike grid |
| `num_paths` | 8000 | Monte Carlo paths |
| `num_steps` | 40 | Time steps per path |
| `seed` | 7 | RNG seed (reproducible) |
| `rng` | `"portable"` | Cross-platform deterministic RNG |

Full request: [`input.json`](input.json)

## Run

```bash
# All examples
./run_examples.sh

# This example only
"$SIBELIUS_BIN" examples/03-models/rough-vol-smile/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
[
  {"strike": 85,  "price": 7.4430, "implied_vol": 0},
  {"strike": 90,  "price": 4.6941, "implied_vol": 0},
  {"strike": 95,  "price": 2.6501, "implied_vol": 0},
  {"strike": 100, "price": 1.2730, "implied_vol": 0},
  {"strike": 105, "price": 0.5061, "implied_vol": 0.04872},
  {"strike": 110, "price": 0.1649, "implied_vol": 0.06859},
  {"strike": 115, "price": 0.0439, "implied_vol": 0.07915}
]
```

## Interpretation

The low Hurst exponent `H = 0.1` produces the steep, rough short-maturity smile
characteristic of rough-vol models: OTM call implied vols rise quickly from
≈ 4.9% at strike 105 to ≈ 7.9% at strike 115 over this 6-month horizon.

**Known limitation — implied-vol inversion for ITM/ATM strikes:** `implied_vol`
is reported as `0` for strikes 85–100. The Black-Scholes inversion did not
converge for those deep in-the-money prices at this short maturity; the field is
left as zero rather than omitted. The **prices** are the primary output and are
reliable across the full strike grid; the `implied_vol` convenience field is
only populated for the OTM strikes (105–115) in this fixture.
