# GPU Longstaff-Schwartz — American Put

## What it demonstrates

GPU-accelerated Longstaff-Schwartz Monte Carlo (`AriaLSMPrice`) for an
American put option. Demonstrates early-exercise valuation at scale: 262,144
paths with 12 exercise dates, matching the CPU american-put-lsm example but
running on the GPU backend.

## Input

`input.json` — American put, LSM method, GPU backend:

| Parameter | Value |
|-----------|-------|
| S | 100 |
| vol | 0.30 |
| r | 0.05 |
| T | 1 |
| num_paths | 262,144 |
| exercise_dates | 12 |
| method | `"gpu"` |

## Run

Requires a CUDA or Metal GPU device. `./run_examples.sh` will report **SKIP**
for this example if no compatible device is detected.

```bash
"$SIBELIUS_BIN" examples/07-gpu/gpu-lsm-american/input.json /tmp/gpu-lsm.json && cat /tmp/gpu-lsm.json
```

The recorded output below was produced on macOS/Metal. GPU output is
device-dependent, so the runner performs a structural ("ran clean") check only
— it does not diff the price value.

## Expected output

```json
{"gpu":"metal","price":9.8002451838075846,"early_exercise_premium":0.42898268253503069,"exercise_count":343615}
```

## Interpretation

The American put prices at 9.80, matching the value from the CPU
`01-vanilla/american-put-lsm` example (also Metal). The key quantities:

- **`early_exercise_premium` = 0.429** — the value added by the early-exercise
  right; American put − European put value. This is the economic reason to
  price Americans rather than Europeans.
- **`exercise_count` = 343,615** — out of 262,144 paths × 12 dates, this many
  path-date pairs triggered optimal early exercise, indicating the put is
  frequently in-the-money before expiry at these parameters.

The GPU LSM backend parallelises both the forward simulation and the
backward-induction regression across paths, making it practical to run
hundreds of thousands of paths for accurate early-exercise boundaries.
