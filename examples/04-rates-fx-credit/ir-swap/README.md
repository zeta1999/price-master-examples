# IR Swap (Payer, Semi-Annual) — Monte Carlo Pricing

## What it demonstrates

Monte Carlo pricing of a 1-year payer interest-rate swap with two semi-annual cashflows.
Each cashflow is `notional * (SOFR - 4%) * 0.5`, using the `rate("SOFR")` builtin for the
floating leg and `when(date, one(KRW))` to express the payment timing. The payer-of-fixed
leg is priced via `AriaMCPrice/1` with a portable, reproducible RNG.

## Input

**Endpoint:** `AriaMCPrice/1`

| Parameter | Value |
|-----------|-------|
| notional | 1,000,000 |
| fixed rate | 4% |
| SOFR (r) | 0.05 |
| vol | 0.20 |
| T | 1 year |
| paths | 32768 |
| seed | 42 |
| rng | portable |

The inline script uses the Aria builtins: `rate("SOFR")`, `when(date, one(KRW))`.

See [`input.json`](input.json) for the full request payload.

## Run

```bash
./run_examples.sh

# or single invocation:
"$SIBELIUS_BIN" examples/04-rates-fx-credit/ir-swap/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price":9512.2958984375}
```

## Interpretation

The floating SOFR rate (~5%) exceeds the 4% fixed rate, so the payer-of-fixed receives net
positive cashflows on both semi-annual settlement dates. The discounted expected value across
32,768 paths is approximately 9,512 currency units. A positive PV confirms the trade is
in-the-money for the fixed-rate payer at current market rates.
