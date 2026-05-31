# Two-Way Quote with Hedging Costs

## What it demonstrates

Generates a two-way (bid/ask) quote for a vanilla call option by computing
the fair-value mid price and then building the spread from the cost of hedging
each Greek across the relevant market bid-ask spreads (spot, vol, rate).

## Input

**Endpoint:** `AriaQuotePrice/1`

Key parameters (see `input.json`):

| Parameter | Value |
|-----------|-------|
| spot | 100 |
| vol | 0.25 |
| r | 0.05 |
| T | 1 year |
| K | 100 |
| spot_spread | 0.1% |
| vol_spread | 0.005 |
| rate_spread | 0.0005 |

## Run

```bash
# from repo root
./run_examples.sh

# or single invocation
"$SIBELIUS_BIN" examples/05-risk/quote-price/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "mid": 12.336611900409881,
  "quote": 12.475268016323705,
  "quote_bid": 12.197955784496058,
  "delta": 0.6274,
  "gamma": 0.01517,
  "vega": 37.844,
  "rho": 50.406,
  "delta_cost": 0.03137,
  "gamma_cost": 7.59e-05,
  "vega_cost": 0.09461,
  "rho_cost": 0.01260,
  "total_cost": 0.13866
}
```

## Interpretation

- **mid** (12.337): PDE fair value of the ATM call.
- **quote** / **quote_bid** (12.475 / 12.198): ask and bid straddle the mid by
  the total hedging cost (≈ 0.139) on each side.
- **total_cost** (0.13866): sum of per-Greek hedging costs — the price of
  crossing each market's bid-ask spread to establish the hedge:
  - `delta_cost` (0.031): cost of hedging Δ = 0.627 across a 0.1% spot spread.
  - `gamma_cost` (0.000076): very small because Γ is small in absolute terms.
  - `vega_cost` (0.095): dominant cost; vega (37.84) × vol spread (0.005).
  - `rho_cost` (0.013): rho (50.41) × rate spread (0.0005).
- The ask is `mid + total_cost` and the bid is `mid − total_cost`.
