# Asian — Compo/Quanto Arithmetic Call (Hybrid Local Vol)

## What it demonstrates

A composite (compo) arithmetic Asian call on a foreign equity, priced under the
**hybrid local-volatility** model: equity local-vol × FX local-vol, correlated,
with the quanto drift correction `-rho*sigma_S*sigma_X` applied to the equity.
This is the CPU `AriaMCPriceLV/1` endpoint with `dynamics:"hybrid_lv"`.

Payoff: [`../../../payoffs/asian_quanto_arith_call.aria`](../../../payoffs/asian_quanto_arith_call.aria)
— `max( mean(ASSET) * FX_T - K, 0 )`, paid in domestic currency. The equity is
averaged over every step; the terminal FX rate converts the foreign average.

## Input

- **Endpoint**: `AriaMCPriceLV/1`, **dynamics**: `hybrid_lv` (CPU only)
- **EQ leg**: `eq_atm`=0.20 (flat), anchored at S0=100
- **FX leg**: `fx_atm`=0.10 (flat), anchored at X0=1.0, `fx_rate`=1.0
- **Correlation**: −0.30, **Rate**: 0.05, **T**: 1y
- **Paths**: 400 000, **Steps**: 252, **Seed**: 42

## Run

```bash
"$SIBELIUS_BIN" examples/02-exotics/asian-quanto-hybridlv/input.json /tmp/out.json && cat /tmp/out.json
```

## Validation

There is no simple closed form for a correlated compo/quanto Asian under hybrid
local vol, so this example is **structural** (run-clean, not golden-diffed; the
MC is not bit-reproducible across platforms). It validates that the hybrid-LV
endpoint runs and produces a sensible, finite price. Sanity levers:
set `correlation` to 0 and `fx_atm` to a tiny value to approach the plain
arithmetic Asian (~5.8); negative correlation lowers the quanto-corrected price.
