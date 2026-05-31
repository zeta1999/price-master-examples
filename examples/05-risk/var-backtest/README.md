# VaR Backtest

## What it demonstrates

Simulates 20 days of book PnL for a rates book (swap, swaption, cap) and
computes basic VaR statistics including 95% 1-day Value-at-Risk, PnL volatility,
and a Sharpe ratio. Useful for validating model-generated risk numbers against a
synthetic historical window.

## Input

**Endpoint:** `AriaBacktest/1`

Key parameters (see `input.json`):

| Parameter | Value |
|-----------|-------|
| book | swap, swaption, cap |
| simulation days | 20 |
| seed | 42 |

## Run

```bash
# from repo root
./run_examples.sh

# or single invocation
"$SIBELIUS_BIN" examples/05-risk/var-backtest/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "daily_pnl": [ "...20 values..." ],
  "expected_pnl": -189.79,
  "pnl_vol": 6825.77,
  "var_95": 12632.45,
  "sharpe": -0.4414
}
```

A few representative `daily_pnl` values are shown in `input.expected.json`;
the full 20-element array is there as well.

## Interpretation

- **var_95** (≈ 12 632): 95% 1-day VaR — the loss not exceeded with 95%
  confidence over a single trading day, given this book and scenario set.
- **pnl_vol** (≈ 6 826): daily PnL standard deviation across the 20 simulated
  days; reflects the interest-rate sensitivity of the book.
- **expected_pnl** (−189.79): slightly negative mean daily PnL in this short
  synthetic window, driven by theta decay on the options positions.
- **sharpe** (−0.44): negative because of the small negative mean; not
  statistically meaningful over only 20 days — the window is deliberately short
  for a fast CI fixture. In production, use 250+ days for reliable Sharpe
  estimates.
