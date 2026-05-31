# FRTB Standardised Approach Capital

## What it demonstrates

Computes FRTB SA market-risk capital on a multi-asset book using delta, vega,
and curvature sensitivities. Returns the three capital components separately and
as a total charge, following BCBS d457 (the FRTB Standardised Approach).

## Input

**Endpoint:** `AriaRiskCapital/1`

Key parameters (see `input.json`):

| Parameter | Value |
|-----------|-------|
| method | `frtb_sa` |
| sensitivities | delta (type 0), vega (type 1), curvature (type 2) |

The full sensitivity vector is the same book as `../risk-capital-simm/`.

## Run

```bash
# from repo root
./run_examples.sh

# or single invocation
"$SIBELIUS_BIN" examples/05-risk/risk-capital-frtb-sa/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "method": "frtb_sa",
  "delta": 179857.12787016973,
  "vega": 56675,
  "curvature": 2700,
  "total_charge": 239232.12787016973
}
```

## Interpretation

The FRTB SA capital has three additive components (BCBS d457):

- **delta** (≈ 179 857): sensitivity-based charge for first-order directional
  risk across all risk classes.
- **vega** (≈ 56 675): sensitivity-based charge for volatility risk.
- **curvature** (2 700): residual non-linear risk not captured by delta/vega.
- **total_charge** (≈ 239 232): sum of the three components.

Compared with the SIMM IM (≈ 207 979) computed in `../risk-capital-simm/` for
the same book, the FRTB SA total is larger by ≈ 15%, reflecting the more
conservative regulatory calibration of FRTB relative to SIMM.
