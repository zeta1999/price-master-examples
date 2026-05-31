# Credit Default Swap — Protection Buyer

## What it demonstrates

`AriaMCPrice/1` prices a single-name CDS from the **protection buyer's** perspective using the `payoffs/cds.aria` script, which combines the `credit_event`, `survival`, and credit-leg builtins. The premium leg pays a spread while the name survives; the protection leg receives notional × LGD on default. Unlike the bare `04-.../credit-leg` example (which returns 0 because no hazard is configured), this script wires in the engine's default hazard rate, producing a non-trivial credit-sensitive value.

## Input

**Endpoint:** `AriaMCPrice/1`  
**Script:** `payoffs/cds.aria`

| Parameter | Value |
|---|---|
| spot | 100 |
| vol | 0.0 |
| rate | 3% |
| T | 1 |
| paths | 16384 |
| steps | 64 |
| seed | 42 |
| rng | portable |
| issuer hazard | ~0.02 / yr (engine default) |

See [`input.json`](input.json) for the full request.

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/04-rates-fx-credit/cds/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price": -9584.0537109375}
```

## Interpretation

The **negative price** is the protection buyer's net present value: at this hazard rate and spread configuration the premium paid slightly exceeds the expected protection received over the 1-year horizon, so the leg carries a small negative value (~−9,584 currency units). The sign would flip toward positive if the issuer's hazard rate rose above the spread-implied default rate — i.e., the market-implied default probability exceeded what the CDS spread compensates. Compare with `04-rates-fx-credit/credit-leg`, which returns zero because it exercises no default mechanism.
