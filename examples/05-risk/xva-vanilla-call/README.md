# XVA on a Vanilla European Call

## What it demonstrates

Computes the full XVA decomposition (CVA, DVA, FVA, MVA, KVA) for a single
vanilla European call option using Monte Carlo simulation. Demonstrates how
credit, funding, margin, and capital adjustments combine into a total XVA
charge alongside the expected-exposure and PFE profiles.

## Input

**Endpoint:** `AriaXVAOnContract/1`

Key parameters (see `input.json`):

| Parameter | Value |
|-----------|-------|
| payoff | `max(S-100, 0)` |
| spot | 100 |
| vol | 0.20 |
| r | 0.03 |
| T | 1 year |
| paths | 16 384 |
| seed | 42 |
| rng | `portable` |
| lgd | 0.40 |
| cpty_hazard | 0.02 |
| own_hazard | 0.01 |
| funding_spread | 0.005 |
| threshold / mta | 0 |
| wwr_correlation | 0 |
| im_percentage | 0.10 |
| capital_charge | 0.08 |
| roe_target | 0.10 |

## Run

```bash
# from repo root
./run_examples.sh

# or single invocation
"$SIBELIUS_BIN" examples/05-risk/xva-vanilla-call/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "cva": 0.00028752,
  "dva": 0,
  "fva": 0.00018333,
  "mva": 1.8333e-05,
  "kva": 0.00020533,
  "total_xva": 0.00069452,
  "pfe_95": 39.7253
}
```

`ee_profile` and `ene_profile` are arrays of 253 time-bucket values (mostly 0,
with the final EE point ≈ 9.52). Full output in `input.expected.json`.

## Interpretation

- **CVA** (0.000288): counterparty-default risk adjustment, driven by the
  counterparty hazard rate (2%) and LGD (40%).
- **DVA** (0): the long-call holder has no future liability to the counterparty,
  so own-default exposure is essentially zero.
- **FVA** (0.000183): funding cost of holding the uncollateralised position.
- **MVA** (0.0000183): cost of funding the 10% initial-margin proxy over the
  trade life.
- **KVA** (0.000205): return-on-capital charge at 8% RWA / 10% ROE target.
- **total_xva** (0.000695): sum of all components; expressed per 1 unit against
  a call fair value of ≈ 9.5, these are tiny fractions of notional.
- **pfe_95** (39.73): 95th-percentile peak potential future exposure over the
  trade horizon.
- `ee_profile` / `ene_profile`: time-bucketed expected positive and negative
  exposure profiles used internally to derive CVA/DVA. A richer variant
  incorporating wrong-way risk and CSA collateral is described in `CATALOG.md`.
