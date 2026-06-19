# Asian — Geometric Average-Rate Call (Black-Scholes)

## What it demonstrates

A geometric (multiplicative) average-rate call priced by Monte Carlo under
Black-Scholes, cross-checked against the **exact** closed form. Because the
geometric average of a GBM is lognormal, this price is analytic — the MC, the
`formulettes` analytics, and QuantLib must all agree.

Payoff: [`../../../payoffs/asian_geo_call.aria`](../../../payoffs/asian_geo_call.aria)
— `max( exp(mean(log S)) - K, 0 )`, with the average accumulated on every
simulation step (samples at `t_i = T*i/num_steps`, i.e. 252 daily fixings).

## Input

- **Endpoint**: `AriaMCPrice/1` (CPU MC, Black-Scholes)
- **Spot/Strike**: 100 / 100, **Vol**: 0.20, **Rate**: 0.05, **T**: 1y
- **Paths**: 400 000, **Steps**: 252, **Seed**: 42, **RNG**: portable (cross-platform)

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/02-exotics/asian-geometric-bs/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price": 5.5612, ...}
```

## Cross-check (must match)

| Source                                            | Price   |
|---------------------------------------------------|---------|
| Sibelius MC (this example)                        | 5.5612  |
| `formulettes` GeometricAsianDiscrete (252 fixings)| 5.5655  |
| `formulettes` GeometricAsianContinuous            | 5.5468  |

```bash
formulettes/build/asian_cli --type geo --avg disc --cp call \
  --S 100 --K 100 --T 1 --r 0.05 --b 0.05 --v 0.20 --n 252
```

The MC agrees with the discrete analytic to within Monte-Carlo error
(~0.01). See [`run_asian_compare.sh`](../../../run_asian_compare.sh) for the
automated analytics-vs-MC-vs-QuantLib gate.
