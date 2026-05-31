# Target Redemption Note (TARN)

## What it demonstrates

An interest-rate Target Redemption Note with automatic early termination once
cumulative coupons hit a target. The Aria payoff lives in
[`../../../payoffs/tarn.aria`](../../../payoffs/tarn.aria).
It demonstrates:

- Mutable `var accumulated` state summing coupons across quarterly payment
  dates.
- `rate("SOFR")` market observable for the floating leg.
- `when(date, cashflow)` scheduling quarterly coupon events.
- `cond` / early-exit logic gating further payments once the 15% target cap
  is reached.
- Pure rate-driven pricing with `vol = 0.0` (no equity diffusion).

## Payoff

Each quarter the investor receives `max(SOFR - 3%, 0) * 0.25 * notional`.
The coupon accumulator is updated; once it reaches or exceeds the 15% target
cap the note redeems and no further coupons are paid. Notional is 1,000,000.  
See [`../../../payoffs/tarn.aria`](../../../payoffs/tarn.aria) for the full
script.

## Input

- **Endpoint**: `AriaMCPrice/1`
- **Script**: `payoffs/tarn.aria`
- **Notional**: 1,000,000, **Vol**: 0.0, **Rate**: 0.04, **T**: 2 years
- **Paths**: 32 768, **Steps**: 96, **Seed**: 42, **RNG**: portable

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/02-exotics/tarn/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price":18462.32421875}
```

## Interpretation

The price is the discounted expected sum of all coupons received before the
target cap triggers early redemption, expressed in currency units. A value of
~18,462 on a 1,000,000 notional represents roughly 1.85% of notional, which
is plausible for a 2-year floored SOFR note with a 3% floor at a 4% rate
environment.
