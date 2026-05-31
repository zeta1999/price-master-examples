# Snowblade — Snowball with Knock-Out Barrier Reset

## What it demonstrates

`AriaMCPrice/1` prices a **snowblade**: a snowball accumulator that carries an extra rule — whenever the SOFR rate breaches a 5% barrier, the accumulated coupon **resets to zero** rather than continuing to grow. This example deliberately sets the rate at 5.5% (above the barrier) to show the extreme case: the coupon is reset every period and never accumulates, driving the note value to zero. The snowblade script lives in `payoffs/snowblade.aria`.

## Input

**Endpoint:** `AriaMCPrice/1`  
**Script:** `payoffs/snowblade.aria`

| Parameter | Value |
|---|---|
| spot | 100 |
| vol | 0.20 |
| rate | 0.055 (above 5% barrier) |
| T | 2 |
| paths | 32768 |
| steps | 504 |
| seed | 42 |
| rng | portable |

See [`input.json`](input.json) for the full request.

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/02-exotics/snowblade/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{"price": 0}
```

## Interpretation

With the rate held at 5.5% — above the 5% knock-out barrier — the barrier-reset fires every period and the coupon never accumulates, so the note pays zero. This is the deliberate stress contrast to `02-exotics/snowball`, which prices at ~240,010 when the rate is 4% (below the barrier) and the coupon accrues freely. The snowblade and snowball payoffs are identical below the barrier; the reset provision is what distinguishes them and creates this cliff-like sensitivity. Lower the rate below 5% and the snowblade value converges toward the snowball value.
