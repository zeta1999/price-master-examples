# Book Pricer

## What it demonstrates

Prices a multi-trade equity options book in a single call, returning a combined
book PV and per-trade PVs. Demonstrates how the book pricer scales across
notionals and auto-selects GPU acceleration (Metal on macOS).

## Input

**Endpoint:** `AriaBookPrice/1`

Key parameters (see `input.json`):

| Parameter | Value |
|-----------|-------|
| spot | 100 |
| vol | 0.25 |
| r | 0.05 |
| T | 1 year |
| paths | 262 144 |
| seed | 42 |
| rng | `portable` |
| trade 1 | call, K=100, notional 1 000 000 |
| trade 2 | call, K=110, notional 500 000 |
| trade 3 | put, K=90, notional 750 000 |

## Run

```bash
# from repo root
./run_examples.sh

# or single invocation
"$SIBELIUS_BIN" examples/05-risk/book-price/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "num_trades": 3,
  "book_pv": 19160181.577143639,
  "trade_pvs": [
    12341633.875914669,
    4014932.3220225596,
    2803615.3792064129
  ],
  "max_PFE_95": 0,
  "max_PFE_99": 0,
  "gpu": "metal"
}
```

## Interpretation

- **book_pv** (≈ 19.16 M): weighted sum of per-trade fair values — each
  `trade_pv` is the unit option price multiplied by its notional.
- **trade_pvs**: individual notional-weighted PVs for the two calls and the put.
- **max_PFE_95 / max_PFE_99** (both 0): no exposure simulation was requested in
  this fixture; set `run_pfe: true` in `input.json` to populate these fields.
- **gpu: "metal"**: the pricer auto-detected and used the Metal GPU on this
  macOS host. Output values were recorded on macOS/Metal; results on other
  backends may differ by rounding at the last digit.
