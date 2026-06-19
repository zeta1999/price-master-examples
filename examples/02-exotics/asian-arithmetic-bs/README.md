# Asian — Arithmetic Average-Rate Call (Black-Scholes)

## What it demonstrates

An arithmetic average-rate call priced by Monte Carlo under Black-Scholes,
cross-checked against the **Turnbull-Wakeman / Levy** two-moment approximation.
The arithmetic average of a GBM is *not* lognormal, so there is no exact
closed form; TW matches the first two moments to a lognormal and is accurate to
a few basis points for typical parameters.

Payoff: [`../../../payoffs/asian_arith_call.aria`](../../../payoffs/asian_arith_call.aria)
— `max( mean(S) - K, 0 )`, average accumulated on every step (252 daily fixings,
`t_i = T*i/num_steps`).

## Input

- **Endpoint**: `AriaMCPrice/1` (CPU MC, Black-Scholes)
- **Spot/Strike**: 100 / 100, **Vol**: 0.20, **Rate**: 0.05, **T**: 1y
- **Paths**: 400 000, **Steps**: 252, **Seed**: 42, **RNG**: portable

## Run

```bash
./run_examples.sh
"$SIBELIUS_BIN" examples/02-exotics/asian-arithmetic-bs/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price": 5.7770, ...}
```

## Cross-check

| Source                                                  | Price   |
|---------------------------------------------------------|---------|
| Sibelius MC (this example, true arithmetic average)     | 5.7770  |
| `formulettes` ArithmeticAsianTurnbullWakeman (252 fix.) | 5.8015  |

```bash
formulettes/build/asian_cli --type arith --avg disc --cp call \
  --S 100 --K 100 --T 1 --r 0.05 --b 0.05 --v 0.20 --n 252
```

The gap (~0.02) is the Turnbull-Wakeman approximation error plus Monte-Carlo
error — the MC is the *true* arithmetic price, TW is the analytic approximation.
The arithmetic price is above the geometric price (5.56) as required by AM-GM.
