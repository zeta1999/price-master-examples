# Barrier Down-and-Out Call

## What it demonstrates

A discretely-monitored down-and-out barrier call option. The Aria payoff is
written inline in `input.json` (no separate `.aria` file). It demonstrates:

- Mutable `var alive` state that persists across monitoring dates.
- `cond(S > 80, 1, 0)` multiplied into `alive` at each of the 252 steps,
  knocking the option out the moment the spot breaches the barrier.
- The terminal payoff `alive * max(S - 100, 0)` combining path-state with
  the vanilla call payoff.

## Payoff

At every discrete monitoring step the barrier flag is updated:
`alive = alive * cond(S > 80, 1, 0)`.  
At maturity the holder receives `max(S - 100, 0)` only if the spot never
closed at or below 80 during the life of the trade; otherwise the option
expires worthless.  
The payoff script is embedded directly in `input.json`.

## Input

- **Endpoint**: `AriaMCPrice/1`
- **Spot**: 100, **Vol**: 0.30, **Rate**: 0.05, **T**: 1 year
- **Paths**: 65 536, **Steps**: 252, **Seed**: 42, **RNG**: portable

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/02-exotics/barrier-down-and-out/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price":13.417598957079523}
```

## Interpretation

The vanilla call at the same parameters is worth approximately 14.2.
The barrier option is cheaper because any path that closes at or below 80
during the year is knocked out and pays nothing. The discount of ~0.8 reflects
the knock-out probability multiplied by the conditional call value on those
paths.
