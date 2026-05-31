# Multi-Curve Query — OIS / LIBOR-3M Basis

## What it demonstrates

`AriaMultiCurveQuery/1` bootstraps two yield curves simultaneously from par swap rates — an OIS discount curve and a LIBOR-3M forecast curve — then queries forward rates on each and computes the **tenor basis spread** (LIBOR-3M minus OIS) at each maturity. This is the canonical post-2008 multi-curve picture: use OIS for discounting, a separate curve for forecasting IBOR fixings, and observe the non-zero wedge between them that reflects credit and liquidity risk in unsecured interbank lending.

## Input

**Endpoint:** `AriaMultiCurveQuery/1`

| Parameter | Value |
|---|---|
| curves | OIS, LIBOR_3M |
| bootstrap | par swap rates |
| query | forward rates + basis spreads per maturity |

See [`input.json`](input.json) for the full par-rate inputs and tenor schedule.

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/04-rates-fx-credit/multicurve-query/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "basis_spreads": [
    {
      "t1": 1, "t2": 1.25,
      "discount": "OIS",    "discount_rate": 0.027162,
      "forecast": "LIBOR_3M", "forecast_rate": 0.033254,
      "spread_bps": 60.92
    },
    {
      "t1": 2, "...", "spread_bps": 58.33
    },
    "..."
  ],
  "forwards": [ "..." ]
}
```

Full `basis_spreads` and `forwards` arrays in [`expected/input.expected.json`](expected/input.expected.json).

## Interpretation

`spread_bps` of 58–61 bps is the **LIBOR-OIS basis** — the excess of the unsecured interbank forward rate over the near-risk-free OIS forward rate at the same maturity. At the 1y point the spread is 60.92 bps; it narrows slightly to 58.33 bps by 2y, reflecting the term structure of credit/liquidity risk. `forecast_rate` (LIBOR) sits above `discount_rate` (OIS) at every tenor. The result confirms that single-curve pricing (using one curve for both discounting and forecasting) would systematically mis-price floating-rate instruments in a post-crisis environment.
