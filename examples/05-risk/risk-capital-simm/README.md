# ISDA SIMM Initial Margin

## What it demonstrates

Computes ISDA SIMM initial margin from a multi-asset sensitivity vector spanning
IR, EQ, FX, and CR risk classes. Shows how delta and vega sensitivities are
weighted, correlated within each bucket and risk class, and then aggregated
across risk classes to produce a single IM number.

## Input

**Endpoint:** `AriaRiskCapital/1`

Key parameters (see `input.json`):

| Parameter | Value |
|-----------|-------|
| method | `simm` |
| sensitivities | delta + vega across IR / EQ / FX / CR risk classes |

The full sensitivity vector is defined in `input.json`.

## Run

```bash
# from repo root
./run_examples.sh

# or single invocation
"$SIBELIUS_BIN" examples/05-risk/risk-capital-simm/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "method": "simm",
  "total_im": 207979.28569500067
}
```

## Interpretation

`total_im` (≈ 207 979 currency units) is the aggregated ISDA SIMM initial
margin for the book. The engine:

1. Weights each sensitivity by the SIMM risk weight for its risk class and
   tenor/bucket.
2. Applies intra-bucket correlation to net partially-offsetting positions.
3. Aggregates across buckets and then across IR, EQ, FX, and CR risk classes
   using the SIMM cross-class correlation matrix.

Compare this figure with the FRTB-SA capital charge computed on the same book
in `../risk-capital-frtb-sa/` to see how the two regulatory frameworks differ
in magnitude and composition.
