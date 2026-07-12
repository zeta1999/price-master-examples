# Barrier under local vol — PDE (deterministic)

Continuously-monitored down-and-out call under local volatility, priced by a 1D
Crank–Nicolson PDE with a Dirichlet knock-out boundary (`AriaPDEPriceLV/1` with
`lower_barrier`). Unlike the Monte-Carlo `barrier-localvol` example, this is
**deterministic and bit-reproducible across platforms**, so it carries an exact
golden.

Flat local vol σ=0.30, S=K=100, B=80, r=0.05, T=1. The PDE price ≈ **13.245**
matches the Reiner–Rubinstein continuous-barrier analytic (13.244869) to ~5e-6.

Note this is the *continuous*-monitoring price; the MC example
(`barrier-localvol`) monitors discretely at 252 steps and so is legitimately
higher (~13.4) by the discrete-monitoring bias.
