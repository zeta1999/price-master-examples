# Cross-Method Price Validation

## What it demonstrates

Uses `AriaValidate/1` to price the **same** vanilla European call by every
independent method the engine has — closed-form Black-Scholes, the QuantLib
reference, Heston characteristic function, a PDE solver, and Monte Carlo — and
to check they all agree. This is the engine's own correctness cross-check.

## Input

Endpoint: `AriaValidate/1` — see `input.json`. ATM call: spot 100, strike 100,
T=1, r=5%, vol=25%.

## Run

```bash
./run_examples.sh
# or just this one:
"$SIBELIUS_BIN" examples/09-vol-surface/cross-method-validate/input.json /tmp/out.json && cat /tmp/out.json
```

## Expected output

```json
{
  "passed": true,
  "bs_price":    12.335998930368714,
  "ql_price":    12.335998930368714,
  "heston_cf":   12.335997173349275,
  "pde_price":   12.336611900409881,
  "mc_price":    12.199489928243793,
  "max_rel_diff": 4.9689534234529124e-05,
  "delta": 0.6273, "cva": 0.0471, "pfe95": 10.4283
}
```

## Interpretation

All deterministic methods agree to a relative `4.97e-5` (`max_rel_diff`), which
is why `passed: true`. Black-Scholes and QuantLib match to machine precision;
the Heston CF (with vol² as variance) and the PDE grid agree to ~1e-4; the
`mc_price` (12.20) is the loosest, well within Monte-Carlo error of the 12.336
reference. This is the single best example to run after building the engine —
green here means the whole pricing stack is internally consistent. (`delta`,
`cva`, `pfe95` are extra reference quantities the endpoint reports alongside the
price agreement.)
