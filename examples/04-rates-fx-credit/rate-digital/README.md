# Rate Digital — Smooth-Step Rate Barrier

## What it demonstrates

`AriaMCPrice/1` prices a **rate-barrier digital** using `payoffs/rate_digital.aria`: it pays notional × 2.5% = 25,000 if SOFR is above a 5% strike at observation. The payoff uses a `smooth_step` indicator on the `rate()` observable rather than a hard step function, making it **AAD-friendly and differentiable** — a key property for risk sensitivities. The rate is set to 6% so the indicator is near 1 and the price should be close to the discounted full notional.

## Input

**Endpoint:** `AriaMCPrice/1`  
**Script:** `payoffs/rate_digital.aria`

| Parameter | Value |
|---|---|
| spot | 100 |
| vol | 0.0 |
| rate | 0.06 (above 5% strike) |
| T | 1 |
| paths | 4096 |
| steps | 32 |
| seed | 42 |
| rng | portable |
| digital strike | 5% |
| coupon | 2.5% × notional = 25,000 |

See [`input.json`](input.json) for the full request.

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/04-rates-fx-credit/rate-digital/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price": 23544.11328125}
```

## Interpretation

With the rate at 6% (above the 5% digital strike) the `smooth_step` indicator evaluates to approximately 1, so the payoff is close to the full 25,000 coupon, discounted at 6% over 1 year (~23,544). The gap from 25,000 reflects both discounting and the smooth transition width of the `smooth_step`. Set `rate=0.04` (below the 5% strike) and the indicator collapses toward 0, driving the price toward zero. The smooth-step formulation avoids the discontinuity of a hard binary payoff, which would produce noisy delta estimates.
