# American Put under Local Volatility (PDE)

## What it demonstrates

An **American** put priced under a **Dupire local-volatility** surface via the
`AriaPDEPriceLV/1` endpoint — a finite-difference (PDE) solver with early-exercise
projection at every time step.

This is the engine's answer for **American options under local vol**: the LSM
Monte-Carlo endpoint (`AriaLSMPrice/1`) is Black-Scholes only, and the local-vol
MC endpoint (`AriaMCPriceLV/1`) has no early exercise. Being a PDE, it is
deterministic and — on the demo binaries — **never subject to the path cap**.

The endpoint returns the American price, the European price under the same
surface, and the **early-exercise premium** (their difference).

## Input

- **Endpoint**: `AriaPDEPriceLV/1`
- **Spot** 100, **Strike** 100, **Rate** 0.05, **T** 1 year, **put**, **american**
- **Surface**: flat 0.20 Dupire grid (`dynamics:"dupire"`)
- Optional fields: `"vol"` (flat scalar instead of a surface), `"div_yield"`
  (cost of carry `b = rate − div_yield`), `"pde_nx"` / `"pde_nsigma"` (grid).

## Expected

```json
{"american":true,"dynamics":"dupire","european_price":5.5735992730459909,
 "early_exercise_premium":0.5150462532732849,"price":6.0886455263192758,
 "isCall":false,"method":"pde_lv","pde_nx":601,"pde_nsigma":5,"div_yield":0}
```

**Cross-checks** (flat 0.20 surface ⇒ Black-Scholes): the European leg
`5.5736` matches the analytic BS put `5.5735`, and the American price `6.0886`
matches the engine's Black-Scholes PDE American put (`AriaGreeks/1`,
`method:"pde"`, `american:true`) to the last digit. A genuine local-vol **smile**
in the surface would move these; the flat surface is used here so the result is
analytically anchored.
