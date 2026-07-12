# Arithmetic Asian under local vol — PDE (deterministic)

Fixed-strike arithmetic Asian call under local volatility, priced by a 2D PDE in
(spot, running-integral): spot diffuses, the integral advects (dI = S·dt), solved
with semi-Lagrangian (cubic) advection + implicit Crank–Nicolson in spot
(`AriaPDEPriceAsianLV/1`). Deterministic / bit-reproducible → exact golden.

Flat local vol σ=0.20, S=K=100, r=0.05, T=1. The PDE price ≈ **5.778** agrees with
the portable-MC Asian (`asian-arithmetic-localvol`, 5.777) to ~0.02% and with the
Levy moment-matched approximation (5.783).
