# European Call Greeks — PDE (Finite Difference)

## What it demonstrates

Uses the `AriaGreeks/1` endpoint with `method = "pde"` to price a European call and compute all first-order Greeks via a finite-difference grid.
The PDE solver discretises the Black-Scholes PDE on a space-time grid and re-prices with bumped inputs (bump-and-reprice) to obtain delta, gamma, vega, rho, and theta.
Because the PDE solution is deterministic (no Monte Carlo noise), this example serves as the reference price against which MC results are validated.

## Input

Endpoint: `AriaGreeks/1` — see `input.json` for the full payload.

Key parameters:

| Parameter  | Value   |
|------------|---------|
| Spot S     | 100     |
| Strike K   | 100     |
| Volatility | 0.25    |
| Rate r     | 0.05    |
| Maturity T | 1 year  |
| Type       | call    |
| Method     | pde     |

## Run

```bash
./run_examples.sh                 # runs this and every other example
# or just this one:
"$SIBELIUS_BIN" examples/01-vanilla/greeks-pde/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "pv": 12.336611900409881,
  "delta": 0.62735887474058405,
  "gamma": 0.015173296027215954,
  "vega": 37.844348102756165,
  "rho": 50.405741759069755,
  "theta": -0.019875832570452445,
  "method": "pde"
}
```

## Interpretation

**pv (12.3366)** is the deterministic Black-Scholes price; the MC example `european-call-vs-bs` reproduces this to ~0.1%.

**delta (0.6274)** is the rate of change of price with respect to spot — it closely matches the analytical N(d1) ≈ 0.627 for an at-the-money call with these parameters.

**gamma (0.0152)** is the convexity of price in spot; small and positive as expected for a standard call.

**vega (37.84)** is the price sensitivity per unit of volatility (i.e., per 1.00 in vol units, or equivalently ≈ 0.38 per 1% vol move).

**rho (50.41)** is sensitivity per unit of interest rate (≈ 0.50 per 1 bp).

**theta (−0.0199)** is the daily time decay per time-step bump — negative, as option value erodes with time.

This PDE output is the deterministic ground truth used to sanity-check Monte Carlo and AAD results elsewhere in the examples.
