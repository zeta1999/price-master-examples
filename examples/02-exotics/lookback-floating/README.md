# Lookback — Floating-Strike Call

## What it demonstrates

A **floating-strike lookback call**: payoff `S_T − min_t S`, where the minimum
is taken over the simulated fixing dates. The Aria payoff lives in
[`../../../payoffs/lookback_float_call.aria`](../../../payoffs/lookback_float_call.aria)
and tracks a running minimum with a `cond`-based accumulator:

```
var mn = 1000000.0
mn := cond(S < mn, S, mn)
one(KRW) |> scale(max(S - mn, 0.0)) |> when(2026-01-01)
```

Lookback is one of the engine's **recognized vanilla payoff families**
(vanilla / barrier / asian / american / lookback). On the shipped **demo**
binaries it is therefore **exempt from the generic Monte-Carlo path cap** — this
example requests **100,000 paths and keeps them** (`num_paths: 100000` in the
output), whereas an unrecognized user script would be capped at 16,384. See
[../../../bin/README.md](../../../bin/README.md).

## Input

- **Endpoint**: `AriaMCPrice/1`
- **Script**: `payoffs/lookback_float_call.aria`
- **Spot**: 100, **Vol**: 0.25, **Rate**: 0.05, **T**: 1 year
- **Paths**: 100,000 (uncapped — recognized payoff), **Steps**: 252, **RNG**: portable

## Expected

```json
{"num_paths":100000,"num_steps":252,"price":19.887103061646926,"rng":"portable"}
```

`price ≈ 19.89`. The floating-strike lookback is always in the money
(`S_T ≥ min_t S`), so the value is well above a plain ATM call. `elapsed_ms` is
not compared.
