# American Put — Longstaff-Schwartz LSM

## What it demonstrates

Uses the `AriaLSMPrice/1` endpoint to price an American put option with the Longstaff-Schwartz least-squares Monte Carlo (LSM) method.
LSM determines the optimal early-exercise boundary by regressing continuation values against basis functions at each exercise date.
The output includes the early-exercise premium — the extra value the holder obtains by being able to exercise before expiry — which is the defining quantity that separates American from European put pricing.

## Input

Endpoint: `AriaLSMPrice/1` — see `input.json` for the full payload.

Key parameters:

| Parameter       | Value                        |
|-----------------|------------------------------|
| Payoff          | `max(100 - S, 0)` (put, strike 100) |
| Exercise window | 2025-01-01 to 2026-01-01    |
| Spot S          | 100                          |
| Volatility      | 0.30                         |
| Rate r          | 0.05                         |
| Maturity T      | 1 year                       |
| Paths           | 262 144                      |
| Steps           | 252                          |
| Exercise dates  | 12                           |
| Seed            | 42                           |
| RNG             | portable                     |

## Run

```bash
./run_examples.sh                 # runs this and every other example
# or just this one:
"$SIBELIUS_BIN" examples/01-vanilla/american-put-lsm/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "price": 9.8002451838075846,
  "early_exercise_premium": 0.42898268253503069,
  "exercise_count": 343615,
  "gpu": "metal"
}
```

## Interpretation

**price (9.8002)** is the full American put value.
**early_exercise_premium (0.4290)** is the American put price minus the equivalent European put price; it quantifies how much extra value comes from the right to exercise early. The American put is always worth at least as much as the European put, and for in-the-money puts with non-trivial interest rates this premium is significant.
**exercise_count (343 615)** counts the path-date pairs where the LSM algorithm determined early exercise was optimal out of 262 144 paths × 12 exercise dates = 3 145 728 opportunities (~10.9% early-exercise rate).

The `"gpu": "metal"` field shows this run used Apple Metal GPU acceleration, which the endpoint enables automatically when a compatible device is present. The recorded numbers are from a macOS/Metal run; CPU-only runs will produce values close but not bit-identical to these.
