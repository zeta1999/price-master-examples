# Day-over-Day PnL Attribution (Rates Book)

## What it demonstrates

Attributes day-over-day PnL for a rates book (swap, swaption, cap) into delta
(curve move), vega (vol move), theta (time decay), and an unexplained residual
that captures second-order and cross-term effects.

## Input

**Endpoint:** `AriaPnLExplain/1`

Key parameters (see `input.json`):

| Parameter | Value |
|-----------|-------|
| positions | swap, swaption, cap |
| curves | two yield curves: day 0 (`d0`) and day 1 (`d1`) |
| vols | two vol surfaces: day 0 and day 1 |

## Run

```bash
# from repo root
./run_examples.sh

# or single invocation
"$SIBELIUS_BIN" examples/05-risk/pnl-explain/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

Two representative positions:

```json
[
  {
    "position": 1,
    "delta_pnl": -4230,
    "vega_pnl": 0,
    "theta_pnl": -8,
    "total_pnl": -4230,
    "unexplained": 8
  },
  {
    "position": 2,
    "delta_pnl": 1406,
    "vega_pnl": 315,
    "theta_pnl": 8,
    "total_pnl": 1709,
    "unexplained": 0
  }
]
```

Full three-position output (including position 3: delta 912, vega 493,
theta −80, total ≈ 1428, unexplained ≈ 104) is in `input.expected.json`.

## Interpretation

- **delta_pnl**: PnL from the curve shift between d0 and d1, computed as
  DV01 × rate move.
- **vega_pnl**: PnL from the vol surface change; zero for the plain swap
  (position 1) which has no vol sensitivity.
- **theta_pnl**: time-decay contribution over one business day.
- **unexplained**: `total_pnl − (delta + vega + theta)`. Small residuals
  (positions 1–2) indicate good first-order attribution; the larger residual on
  position 3 (≈ 104, or ≈ 7%) reflects second-order / cross-Greek terms for
  the cap, where curvature is material.
