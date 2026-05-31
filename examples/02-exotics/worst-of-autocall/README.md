# Worst-of Autocall (2-Asset, 2-Year)

## What it demonstrates

A 2-year semi-annual worst-of autocallable on two equity underlyings with
step-down barriers, escalating coupons, and a knock-in put at maturity. The
Aria payoff lives in
[`../../../payoffs/worst_of_autocall.aria`](../../../payoffs/worst_of_autocall.aria).
It demonstrates:

- Mutable `var` state tracking the knock-in put trigger and autocall status.
- `spot("ASSET1")` / `spot("ASSET2")` multi-asset observables with a
  worst-of `min(...)` reduction.
- `when(date, cashflow)` scheduling semi-annual observation dates.
- Step-down autocall barriers (95% → 80%) and escalating coupons (5% → 20%)
  via `cond` comparisons.
- KI put at 60% activating only if the product reaches maturity uncalled.

## Payoff

On each of the four semi-annual observation dates the worst-of return is
checked against the current autocall barrier (stepping down 95% → 80%).
If above the barrier, the product redeems at notional plus the scheduled
coupon (5%, 10%, 15%, or 20%). If never called, at maturity a knock-in put
applies if the worst-of ever closed below 60%: the investor suffers a
proportional loss.  
See [`../../../payoffs/worst_of_autocall.aria`](../../../payoffs/worst_of_autocall.aria)
for the full script.

## Input

- **Endpoint**: `AriaMCPrice/1`
- **Script**: `payoffs/worst_of_autocall.aria`
- **Spot**: 100 (both assets), **Vol**: 0.25, **Rate**: 0.03, **T**: 2 years
- **Paths**: 32 768, **Steps**: 504, **Seed**: 42, **RNG**: portable

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/02-exotics/worst-of-autocall/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price":0.046918671289120084}
```

## Interpretation

The price is per unit of notional. A value of ~0.047 (~4.7% of notional) is
consistent with the Korean autocall example and reflects a similar structure
over a shorter 2-year horizon with slightly higher barriers, producing a
comparable balance between autocall probability and knock-in put risk.
