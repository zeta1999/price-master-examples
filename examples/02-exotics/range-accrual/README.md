# Range Accrual Note

## What it demonstrates

A range accrual note that pays a coupon proportional to the fraction of
observation dates on which SOFR falls within a specified corridor. The Aria
payoff lives in
[`../../../payoffs/range_accrual.aria`](../../../payoffs/range_accrual.aria).
It demonstrates:

- Mutable `var in_range_count` and `var total_count` accumulating accrual
  observations across the path.
- `rate("SOFR")` market observable checked at each observation date.
- `when(date, cashflow)` scheduling daily or periodic SOFR fixings.
- `cond(SOFR >= 2% && SOFR <= 5%, 1, 0)` counting in-range days.
- Final payoff proportional to the accrual fraction.

## Payoff

At each observation date, if SOFR is within the [2%, 5%] corridor a counter
increments. At maturity the investor receives:
`notional * 6% * (in_range_count / total_count)`.
Notional is 1,000,000.  
See [`../../../payoffs/range_accrual.aria`](../../../payoffs/range_accrual.aria)
for the full script.

## Input

- **Endpoint**: `AriaMCPrice/1`
- **Script**: `payoffs/range_accrual.aria`
- **Notional**: 1,000,000, **Vol**: 0.20, **Rate**: 0.04, **T**: 2 years
- **Paths**: 32 768, **Steps**: 504, **Seed**: 42, **RNG**: portable

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/02-exotics/range-accrual/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price":55386.98046875}
```

## Interpretation

A price of ~55,387 on 1,000,000 notional at a 6% coupon rate implies that
SOFR is expected to spend roughly 92% of observations within [2%, 5%]
(55,387 / 60,000 ≈ 0.92). With the base rate at 4% this is plausible: SOFR
starts well inside the corridor and only diffuses out of range on more extreme
paths.
