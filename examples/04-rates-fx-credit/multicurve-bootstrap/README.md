# Multi-Curve Bootstrap — OIS Zero Curve

## What it demonstrates

Bootstraps an OIS zero curve from 5 par swap rates, outputting continuously-compounded zero
rates and discount factors at both the input knot points and a set of interpolated query
tenors. Demonstrates the `AriaMultiCurveBootstrap/1` endpoint as the foundation for
multi-curve discounting in subsequent pricing steps.

## Input

**Endpoint:** `AriaMultiCurveBootstrap/1`

Par swap rates (knots):

| Tenor | Par Rate |
|-------|----------|
| 1y | 3.0% |
| 2y | 3.2% |
| 3y | 3.4% |
| 5y | 3.6% |
| 10y | 3.8% |

Query tenors (log-linear interpolation): `[0.25, 0.5, 1, 1.5, 2, 3, 5, 7, 10]`

See [`input.json`](input.json) for the full request payload.

## Run

```bash
./run_examples.sh

# or single invocation:
"$SIBELIUS_BIN" examples/04-rates-fx-credit/multicurve-bootstrap/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

Representative rows (full curve is in [`input.expected.json`](input.expected.json)):

```json
{
  "knots": [
    {"tenor": "1y",  "zero_rate": 0.029559, "df": 0.970874},
    {"tenor": "5y",  "zero_rate": 0.035268, "df": 0.838333},
    {"tenor": "10y", "zero_rate": 0.036106, "df": 0.696934}
  ],
  "table": ["... all query tenors with zero_rate and df ..."]
}
```

## Interpretation

Par swap rates go in; continuously-compounded zero rates and discount factors come out.
Log-linear interpolation fills in the query tenors between knots. The resulting discount
factors (e.g., `df(1y) ≈ 0.9709`, `df(10y) ≈ 0.6969`) form the OIS curve consumed by
`AriaMultiCurvePrice/1` and other endpoints that require multi-curve discounting.
