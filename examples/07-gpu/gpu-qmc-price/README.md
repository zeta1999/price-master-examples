# GPU Quasi-Monte Carlo — European Call (Sobol)

## What it demonstrates

GPU quasi-Monte Carlo pricing of a European call using a Sobol low-discrepancy
sequence (`AriaQMCPrice`). QMC converges faster than pseudo-random MC for the
same path count, allowing a more accurate price with fewer paths.

## Input

`input.json` — same European call as the GPU-MC example, Sobol QMC backend:

| Parameter | Value |
|-----------|-------|
| S | 100 |
| vol | 0.25 |
| r | 0.05 |
| T | 1 |
| num_paths | 262,144 |
| num_steps | 100 |

## Run

Requires a CUDA or Metal GPU device. `./run_examples.sh` will report **SKIP**
for this example if no compatible device is detected.

```bash
"$SIBELIUS_BIN" examples/07-gpu/gpu-qmc-price/input.json /tmp/gpu-qmc.json && cat /tmp/gpu-qmc.json
```

The recorded output below was produced on macOS/Metal. GPU output is
device-dependent, so the runner performs a structural ("ran clean") check only
— it does not diff the price value.

## Expected output

```json
{"gpu":"metal","num_paths":262144,"price":12.335883365116389}
```

## Interpretation

With only 262,144 paths (one quarter of the pseudo-random GPU run), the Sobol
QMC price of 12.3359 lands within 0.001 of the PDE reference value of 12.3366.
This illustrates the core QMC advantage: the low-discrepancy Sobol sequence
fills the state space more uniformly than pseudo-random draws, giving
O(log(N)^d / N) convergence rather than O(1/√N). For smooth payoffs like a
vanilla call, this translates directly into tighter prices at lower path counts.
