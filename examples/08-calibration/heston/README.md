# Heston Calibration

## What it demonstrates

Uses `AriaCalibrate/1` with `"model": "heston"` to fit the five Heston
parameters (V0, kappa, theta, xi, rho) to a grid of market option prices by
least-squares optimization, starting from an initial guess.

## Input

Endpoint: `AriaCalibrate/1` — see `input.json`. Targets: 10 European call prices
across strikes 80–120 and maturities 0.5y / 1.0y, spot 100, r 5%. Initial guess
V0=theta=0.04, kappa=2.0, xi=0.3, rho=-0.5.

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/08-calibration/heston/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "model": "heston",
  "converged": false,
  "iterations": 200,
  "max_error": 0.23014133075390575,
  "rmse": 0.090722682177360181,
  "params": {"V0": 0.0687, "kappa": 2.4633, "theta": 0.0611, "xi": 0.0897, "rho": -0.99}
}
```

## Interpretation

The optimizer returns the best-fit Heston parameters with a price RMSE of
≈0.091 (in price units) over the 10 quotes. `converged: false` is **honest and
expected here**: the synthetic target quotes are not perfectly arbitrage-free
Heston prices, so the fit hits the 200-iteration cap at a local optimum rather
than driving the residual to zero. `max_error ≈ 0.23` is the worst single-quote
price error; `rho` pinned at the -0.99 bound reflects the strong negative skew
in the targets. For a real calibration you would feed consistent market vols and
typically see `converged: true` with a smaller RMSE.
