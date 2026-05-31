# Korean Autocall (3-Year Worst-of)

## What it demonstrates

A 3-year semi-annual worst-of autocallable on a two-asset basket (KOSPI2 and
SAMSUNG). The Aria payoff lives in
[`../../../payoffs/korean_autocall_3y.aria`](../../../payoffs/korean_autocall_3y.aria).
It demonstrates:

- Mutable `var` state tracking whether the product has already been called
  and accumulating the knock-in put trigger.
- `when(date, cashflow)` scheduling semi-annual observation and payment dates.
- `spot("KOSPI2")` / `spot("SAMSUNG")` multi-asset observables with a
  worst-of `min(...)` reduction.
- Step-down autocall barriers (90% → 75%) and `cond` for barrier comparisons.
- Escalating coupon schedule (5% → 30%) stored in a date-keyed lookup.

## Payoff

On each of the six semi-annual observation dates the worst-of return is
compared to the current autocall barrier (stepping down from 90% to 75%).
If the worst-of is above the barrier the product auto-redeems: the investor
receives notional plus the scheduled coupon (5%, 10%, 15%, 20%, 25%, or 30%).
If never called, at maturity a knock-in put is assessed: if the worst-of ever
closed below 60% of initial, the investor suffers a fractional loss equal to
`min(worst_of / 0.60 - 1, 0)`.  
See [`../../../payoffs/korean_autocall_3y.aria`](../../../payoffs/korean_autocall_3y.aria)
for the full script.

## Input

- **Endpoint**: `AriaMCPrice/1`
- **Script**: `payoffs/korean_autocall_3y.aria`
- **Spot**: 100 (both legs), **Vol**: 0.25, **Rate**: 0.03, **T**: 3 years
- **Paths**: 65 536, **Steps**: 756, **Seed**: 42, **RNG**: portable

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/02-exotics/korean-autocall/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price":0.04569656029343605}
```

## Interpretation

The price is expressed per unit of notional (coupons and the KI put loss are
fractions). A value of ~0.046 means the expected discounted net value to the
investor is approximately 4.6% of notional under these parameters. With both
basket legs starting at par and sharing the same flat vol/rate, the symmetric
simulation produces a moderate autocall frequency and a modest knock-in put
exposure.
