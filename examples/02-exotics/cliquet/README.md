# Cliquet / Ratchet Option

## What it demonstrates

A cliquet (ratchet) option that sums per-period returns each locally capped
and floored, then multiplies by notional. The Aria payoff lives in
[`../../../payoffs/cliquet.aria`](../../../payoffs/cliquet.aria).
It demonstrates:

- Mutable `var prev_spot` carrying the previous observation's spot level.
- `spot(...)` market observable sampled at quarterly reset dates.
- `when(date, cashflow)` scheduling quarterly return observations.
- `min(max(return, -2%), 5%)` applying the per-period floor (-2%) and
  cap (+5%) using nested `cond` or `smooth_step` constructs.
- Accumulation of capped/floored returns into a final sum payoff.

## Payoff

At each quarterly observation the local return is `S_t / S_{t-1} - 1`,
floored at -2% and capped at +5%. The final payoff is
`sum_of_capped_returns * notional`. Notional is 1,000,000.  
See [`../../../payoffs/cliquet.aria`](../../../payoffs/cliquet.aria) for the
full script.

## Input

- **Endpoint**: `AriaMCPrice/1`
- **Script**: `payoffs/cliquet.aria`
- **Notional**: 1,000,000, **Vol**: 0.20, **Rate**: 0.04, **T**: 2 years
- **Paths**: 32 768, **Steps**: 504, **Seed**: 42, **RNG**: portable

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/02-exotics/cliquet/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price":16075.757018265896}
```

## Interpretation

A price of ~16,076 on 1,000,000 notional (~1.6% of notional) reflects the
asymmetric cap/floor structure. The +5% cap limits upside in strong quarters
while the -2% floor partially cushions downside, resulting in a modest net
expected discounted return over 8 quarterly periods at 20% vol.
