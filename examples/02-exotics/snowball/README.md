# Snowball Accumulator

## What it demonstrates

A snowball (ratchet) accumulator where the quarterly coupon builds on the
previous period's coupon, growing when rates are low. The Aria payoff lives in
[`../../../payoffs/snowball.aria`](../../../payoffs/snowball.aria).
It demonstrates:

- Mutable `var prev_coupon` carrying the prior period's coupon forward into
  the next calculation.
- `rate("SOFR")` market observable for the floating leg.
- `when(date, cashflow)` scheduling quarterly coupon and settlement events.
- `max(..., 0)` flooring the ratcheted coupon at zero so it never goes
  negative.

## Payoff

Each quarter the coupon is `max(prev_coupon + 6% - SOFR, 0) * 0.25 * notional`.
When SOFR is low the spread of 6% dominates and the coupon ratchets upward;
when SOFR rises above the running coupon + 6% the coupon falls to zero but
cannot turn negative. Notional is 1,000,000.  
See [`../../../payoffs/snowball.aria`](../../../payoffs/snowball.aria) for the
full script.

## Input

- **Endpoint**: `AriaMCPrice/1`
- **Script**: `payoffs/snowball.aria`
- **Notional**: 1,000,000, **Vol**: 0.20, **Rate**: 0.04, **T**: 2 years
- **Paths**: 32 768, **Steps**: 504, **Seed**: 42, **RNG**: portable

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/02-exotics/snowball/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price":240010.234375}
```

## Interpretation

A price of ~240,010 on 1,000,000 notional (~24% of notional) reflects
significant snowball accumulation. With a 4% rate environment and a 6% spread,
the coupon ratchets steadily upward in most paths, producing a large expected
discounted cash-flow sum over the 2-year life.
