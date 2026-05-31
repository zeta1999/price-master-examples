# Spot-Ladder PnL Explain

## What it demonstrates

Reprices a 3-option equity book across a spot grid from 80 to 120 and
attributes the day PnL (spot move 100→103, vol 25%→26%) into delta, gamma,
vega, and theta per spot bucket for each position. Useful for stress-testing
and identifying where first-order attribution breaks down.

## Input

**Endpoint:** `AriaSpotLadderPnL/1`

Key parameters (see `input.json`):

| Parameter | Value |
|-----------|-------|
| book | 3-option equity book |
| spot grid | 80 to 120 |
| spot move | 100 → 103 |
| vol move | 25% → 26% |

## Run

```bash
# from repo root
./run_examples.sh

# or single invocation
"$SIBELIUS_BIN" examples/05-risk/spot-ladder-pnl/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

Top-level summary and one representative position headline:

```json
{
  "total_pnl": 2935716.33
}
```

```json
{
  "position": 1,
  "delta_pnl": "...",
  "gamma_pnl": "...",
  "vega_pnl": "...",
  "theta_pnl": "...",
  "total_pnl": "...",
  "unexplained": "...",
  "unexplained_pct": "...",
  "ladder": [...]
}
```

Each position carries a per-bucket `ladder` array with delta/gamma contributions
at every spot step. Full output — all positions and all ladder buckets — is in
`input.expected.json`.

## Interpretation

- **total_pnl** (≈ 2.94 M): aggregate PnL across the book for the dS = +3
  spot move and dσ = +1% vol move.
- The `ladder` array isolates delta and gamma PnL per spot bucket; the actual
  PnL is realised in the bucket containing the move (the 100→105 bucket,
  dS = 3).
- **unexplained_pct** flags positions where first-order attribution is weak. The
  OTM put shows ≈ 29% unexplained, reflecting high non-linearity near the
  strike boundary where delta/gamma do not fully capture the repricing.
