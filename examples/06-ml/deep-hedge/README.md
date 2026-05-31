# Deep Hedging — REINFORCE Train + Evaluate

## What it demonstrates

A two-step reinforcement-learning hedging workflow: train a neural-net hedging
policy via REINFORCE, then evaluate it against the Black-Scholes delta-hedge
baseline over held-out paths.

- **Step 1** (`AriaDeepHedgeTrain`) — REINFORCE-trains a `[4 → 16 → 16 → 1]`
  policy network for a short 1-month ATM European call (T ≈ 0.0794, 20 trading
  days) over 2000 episodes, and writes the model to
  `outputs/deephedge_call.model.json`.
- **Step 2** (`AriaDeepHedgeEvaluate`) — scores the trained policy against the
  BS-delta hedge over 1000 Monte Carlo paths, reporting P&L statistics for both.

The model file (`outputs/deephedge_call.model.json`) is a build artifact and is
gitignored; it must be produced by Step 1 before Step 2 can run.

## Input

| Step | File | Key fields |
|------|------|------------|
| 1 | `1-train.json` | `num_episodes=2000`, `num_days=20`, `layers=[4,16,16,1]` |
| 2 | `2-evaluate.json` | `num_paths=1000`, `num_days=20` |

## Run

Via the example runner (runs both steps in order):

```bash
./run_examples.sh
```

By hand (steps must be run in this order):

```bash
"$SIBELIUS_BIN" examples/06-ml/deep-hedge/1-train.json   /tmp/train.json
"$SIBELIUS_BIN" examples/06-ml/deep-hedge/2-evaluate.json /tmp/evaluate.json && cat /tmp/evaluate.json
```

## Expected output

Step 1:

```json
{"layer_sizes":[4,16,16,1],"num_days":20,"num_episodes":2000,"out_model":"outputs/deephedge_call.model.json"}
```

Step 2:

```json
{"num_days":20,"num_paths":1000,"bs":{"mean_abs_pnl":0.43284907,"std_pnl":0.51832126,"max_abs_pnl":2.29285785,"sharpe":0.41057001},"dnn":{"mean_abs_pnl":2.87724917,"std_pnl":3.70757188,"max_abs_pnl":17.72460749,"sharpe":-0.02564437}}
```

## Interpretation

The trained RL policy does **not** beat the BS-delta baseline here — and that
is expected. Lower `mean_abs_pnl` is better:

| Hedger | mean |abs| P&L | std P&L | Sharpe |
|--------|-------------|---------|--------|
| BS delta | **0.43** | 0.52 | 0.41 |
| DNN policy | 2.88 | 3.71 | −0.03 |

REINFORCE is a high-variance policy-gradient algorithm, and a vanilla short
call in a frictionless Black-Scholes world is already near-optimally hedged by
the analytical delta. 2000 episodes is far too few for the RL agent to discover
a comparably tight hedge.

This example exists to exercise the **train → evaluate API surface**, not to
ship a production hedger. The real value of deep hedging emerges in settings
where BS delta is sub-optimal: transaction costs, market impact, incomplete
markets, multi-asset portfolios, and path-dependent payoffs. Scaling up
episodes, adding a reward-shaping term, or switching to a lower-variance
algorithm (PPO, SAC) would close the gap in those richer environments.
