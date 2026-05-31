# Vol-Surface Arbitrage Filter

## What it demonstrates

Uses `AriaArbFilter/1` to scan an implied-volatility surface for the two classic
static-arbitrage violations — **calendar** arbitrage (total variance must be
non-decreasing in maturity) and **butterfly** arbitrage (the strike-wise price
must be convex) — and to report a repaired surface.

## Input

Endpoint: `AriaArbFilter/1` — see `input.json`. A 4-maturity × 7-strike vol
surface (maturities 0.25–2.0y, strikes 80–120), spot 100, r 5%.

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/09-vol-surface/arb-filter/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "calendar_arb_free": true,
  "butterfly_arb_free": false,
  "fixed_calendar": true,
  "fixed_butterfly": false,
  "fixed_vols": [[...4x7 grid...]]
}
```

## Interpretation

The diagnostics say this surface is **calendar-arbitrage-free** but **not**
butterfly-arbitrage-free (the strike-wise convexity check fails somewhere on the
grid). `fixed_calendar: true` / `fixed_butterfly: false` indicate which repairs
were applied — here the calendar dimension needed no change and the butterfly
violation was flagged but left untouched, so `fixed_vols` equals the input grid.
The endpoint's value is the **detection report**: it tells a desk which slices
to re-mark before the surface is safe to price against. (Full `fixed_vols` grid
is in `expected/input.expected.json`.)
