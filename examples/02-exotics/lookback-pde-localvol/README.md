# Floating-strike lookback under local vol — PDE (deterministic)

Continuous floating-strike lookback call (S_T − min) under local volatility,
priced by a 2D PDE in (spot, running-extremum) with the reflecting boundary
∂V/∂m = 0 at spot = extremum (`AriaPDEPriceLookbackLV/1`). Deterministic /
bit-reproducible → exact golden.

Flat local vol σ=0.20, S=100, r=0.05, T=1, newly issued (extremum = spot). The
PDE price converges (nx=1301) to ≈ **17.28**, matching the Richardson
extrapolation of the portable-MC lookback to the continuous-monitoring limit
(~17.25). `isCall:false` prices the floating put (max − S_T).

The 1D Black–Scholes similarity reduction does **not** survive local vol (σ
depends on absolute spot), which is why this needs a genuine 2D grid.
