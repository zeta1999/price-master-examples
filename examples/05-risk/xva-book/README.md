# XVA — Book-Level (Portfolio) XVA

## What it demonstrates

`AriaXVA/1` computes CVA, DVA, and FVA at the **book level** — netting a portfolio of three instruments (5y payer swap + 4y swaption + 3y cap) before computing XVA, which is economically correct under a close-out netting agreement. This is distinct from `AriaXVAOnContract`, which computes XVA on a single Aria contract. The endpoint also returns `pfe_95`, the 95th-percentile potential-future-exposure profile across the life of the book.

## Input

**Endpoint:** `AriaXVA/1`

| Parameter | Value |
|---|---|
| instruments | 5y payer swap + 4y swaption + 3y cap |
| notional (each) | 1,000,000 |
| rate | 4% |
| vol | 20% |
| counterparty hazard | 2% / yr |
| LGD | 0.40 |
| funding spread | 0.5% |

See [`input.json`](input.json) for the full request.

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/05-risk/xva-book/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "cva": 350.23924960738702,
  "dva": 577.48988969322318,
  "fva": 222.89748596714853,
  "pfe_95": [ "...per-time-bucket profile array..." ]
}
```

Full `pfe_95` array in [`expected/input.expected.json`](expected/input.expected.json).

## Interpretation

**CVA** (350) is the cost of counterparty credit risk — the expected loss if the counterparty defaults when the book has positive mark-to-market. **DVA** (578) is the own-credit benefit — here DVA exceeds CVA because the netted book exposure can be negative (i.e. the firm owes the counterparty) often enough that the firm's own-default benefit outweighs the counterparty-default cost. **FVA** (223) is the funding cost of the uncollateralised exposure. `pfe_95` is the 95th-percentile exposure profile per time bucket; it peaks around 160k mid-life, reflecting the combined optionality of the swaption and cap before they expire. Compare with the single-contract example in `05-risk/xva-vanilla-call`.
