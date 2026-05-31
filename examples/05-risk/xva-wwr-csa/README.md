# XVA — Wrong-Way Risk + CSA Collateral (TARN)

## What it demonstrates

`AriaXVAOnContract/1` prices XVA on a single Aria contract (the TARN payoff) with two advanced features enabled simultaneously: **wrong-way risk** (WWR) and **CSA collateral**. WWR means the counterparty is more likely to default precisely when the exposure is large — a positive correlation between default and exposure that inflates CVA. The CSA collateral agreement then caps the uncollateralised exposure, partially offsetting the WWR uplift. `ee_profile` and `ene_profile` trace expected positive/negative exposure per time bucket.

## Input

**Endpoint:** `AriaXVAOnContract/1`  
**Script:** `payoffs/tarn.aria`

| Parameter | Value |
|---|---|
| spot | 100 |
| vol | 0.0 (rate-driven TARN) |
| rate | 4% |
| T | 2 |
| paths | 8192 |
| steps | 96 |
| seed | 42 |
| rng | portable |
| wwr_correlation | 0.30 |
| collateral threshold | 5,000 |
| MTA | 500 |
| LGD | 0.50 |
| cpty_hazard | 0.025 |
| own_hazard | 0.005 |
| funding spread | 0.8% |

See [`input.json`](input.json) for the full request.

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/05-risk/xva-wwr-csa/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "cva": 3.751858088123194,
  "dva": 0,
  "pfe_95": "...",
  "ee_profile": [ "...mostly 0, final ≈16407..." ],
  "ene_profile": [ "..." ]
}
```

Full `ee_profile`, `ene_profile`, and `pfe_95` arrays in [`expected/input.expected.json`](expected/input.expected.json).

## Interpretation

The TARN's exposure concentrates near maturity, which is visible in `ee_profile` (near-zero early, rising to ~16,407 at the final bucket). WWR (correlation 0.30) pushes CVA upward relative to a no-WWR baseline — the counterparty is more likely to default when the TARN is in-the-money. The CSA collateral (threshold 5,000; MTA 500) then claws some of that back by capping uncollateralised exposure whenever MtM exceeds the threshold. `dva` is 0 here because own-hazard is small relative to the exposure profile. `vol=0` because the TARN is purely interest-rate-driven with no equity component. Compare with `05-risk/xva-vanilla-call` (no WWR, no collateral).
