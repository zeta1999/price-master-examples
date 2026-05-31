# Credit Contingent Leg — Monte Carlo Pricing

## What it demonstrates

Monte Carlo pricing of a credit contingent leg that pays `notional * LGD` upon a credit event,
using the `credit_event("ISSUER")` and `survival("ISSUER", t)` Aria builtins. This example
shows the contract wiring for credit-sensitive payoffs within the `AriaMCPrice/1` engine.

## Input

**Endpoint:** `AriaMCPrice/1`

| Parameter | Value |
|-----------|-------|
| notional | 1,000,000 |
| LGD | 0.6 |
| r | 0.03 |
| T | 1 year |
| paths | 32768 |
| seed | 42 |
| rng | portable |

The inline script uses the Aria builtins: `credit_event("ISSUER")`, `survival("ISSUER", t)`.

See [`input.json`](input.json) for the full request payload.

## Run

```bash
./run_examples.sh

# or single invocation:
"$SIBELIUS_BIN" examples/04-rates-fx-credit/credit-leg/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price":0}
```

## Interpretation

The price is 0 because no issuer hazard/default curve is configured in this minimal fixture.
With default intensity = 0, `credit_event` never fires and survival stays 1 throughout every
path. This is expected and honest: the example exists to demonstrate the credit builtins
(`credit_event`, `survival`) and the contract wiring, not to produce a CVA-style number.
To get a non-trivial value, supply issuer hazard-rate market data (see the repo `CATALOG.md`
credit entries and the `aria_mc_cds` fixture). The plumbing works — wire in a hazard curve.
