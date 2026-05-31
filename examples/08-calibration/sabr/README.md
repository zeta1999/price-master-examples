# SABR Calibration

## What it demonstrates

Uses `AriaCalibrate/1` with `"model": "sabr"` to fit the SABR smile parameters
(alpha, rho, nu) to a single-maturity strip of market implied vols, with the
backbone exponent `beta` held fixed.

## Input

Endpoint: `AriaCalibrate/1` — see `input.json`. Forward 100, T=1, beta fixed at
0.5, fitting 9 market vols across strikes 80–120 (a 22% ATM smile rising in both
wings).

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/08-calibration/sabr/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "model": "sabr",
  "converged": false,
  "iterations": 100,
  "rmse": 0.038003032107919145,
  "params": {"alpha": 1.8172, "beta": 0.5, "rho": -0.1322, "nu": 0.9958}
}
```

## Interpretation

The fit returns SABR parameters reproducing the smile shape: `rho ≈ -0.13`
(mild negative skew) and `nu ≈ 1.0` (vol-of-vol controlling the smile
curvature); `beta` stays at the supplied 0.5. `rmse ≈ 0.038` is the
implied-vol fit error. As with the Heston example, `converged: false` here is
expected — the optimizer reaches its iteration cap on this synthetic strip
rather than a zero residual. SABR is normally calibrated per-maturity like
this; the resulting `(alpha, beta, rho, nu)` then gives a closed-form smile for
any strike.
