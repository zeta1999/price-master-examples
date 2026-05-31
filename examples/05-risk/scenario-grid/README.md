# Scenario Grid (Spot × Vol Stress)

## What it demonstrates

Prices a vanilla call across a 7×5 grid of spot bumps and vol bumps, returning
both a numeric price matrix and a ready-to-print ASCII table. Useful for
desk-level stress testing and quick visual P&L scenario analysis.

## Input

**Endpoint:** `AriaScenario/1`

Key parameters (see `input.json`):

| Parameter | Value |
|-----------|-------|
| spot_bumps | −20%, −10%, −5%, 0%, +5%, +10%, +20% |
| vol_bumps | −5%, −2%, 0%, +2%, +5% |
| instrument | vanilla call (base: spot=100, vol=0.25, r=0.05, T=1, K=100) |

## Run

```bash
# from repo root
./run_examples.sh

# or single invocation
"$SIBELIUS_BIN" examples/05-risk/scenario-grid/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "spot_bumps": [-0.2, -0.1, -0.05, 0, 0.05, 0.1, 0.2],
  "vol_bumps":  [-0.05, -0.02, 0, 0.02, 0.05],
  "prices": [[ "...7x5 matrix..." ]],
  "ascii": "...printable table..."
}
```

Selected price anchors:

| Scenario | Price |
|----------|-------|
| base (0%, 0%) | ≈ 12.34 |
| deep down + low vol (−20%, −5%) | ≈ 1.86 |
| up + high vol (+20%, +5%) | ≈ 28.88 |

The `ascii` field contains a ready-to-print table identical in structure. The
full 7×5 numeric matrix is in `input.expected.json`.

## Interpretation

Price increases monotonically both with spot (higher underlying → deeper ITM)
and with vol (higher vol → wider distribution → higher call value), as expected
from Black-Scholes. The grid provides an at-a-glance stress surface: the largest
adverse move (−20% spot / −5% vol) reduces the call to ≈ 1.86, while the most
favourable scenario (+20% spot / +5% vol) nearly triples it to ≈ 28.88.
