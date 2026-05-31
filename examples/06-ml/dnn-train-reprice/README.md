# DNN Train + Reprice (Surrogate Pricer)

## What it demonstrates

A two-step DNN surrogate workflow: first train a small neural-net repricer on
Monte-Carlo-generated call prices, then use the trained model to price new
market points instantly — no MC required at inference time.

- **Step 1** (`AriaTrainDNN`) — generates 80 Black-Scholes-MC samples for a
  European call, trains a `[3 → 16 → 16 → 1]` network (inputs: S, vol, r) for
  300 epochs with Adam (lr = 0.01), and writes the model to
  `outputs/dnn_call.model.json`.
- **Step 2** (`AriaRepriceDNN`) — loads the saved model and prices 4 new
  (S, vol, r) points in microseconds.

The model file (`outputs/dnn_call.model.json`) is a build artifact and is
gitignored; it must be produced by Step 1 before Step 2 can run.

## Input

| Step | File | Key fields |
|------|------|------------|
| 1 | `1-train.json` | `num_samples=80`, `epochs=300`, `lr=0.01`, `layers=[3,16,16,1]` |
| 2 | `2-reprice.json` | 4 points: `[[100,0.25,0.05],[105,0.30,0.04],[95,0.20,0.03],[110,0.35,0.06]]` |

## Run

Via the example runner (runs both steps in order):

```bash
./run_examples.sh
```

By hand (steps must be run in this order):

```bash
"$SIBELIUS_BIN" examples/06-ml/dnn-train-reprice/1-train.json   /tmp/train.json
"$SIBELIUS_BIN" examples/06-ml/dnn-train-reprice/2-reprice.json /tmp/reprice.json && cat /tmp/reprice.json
```

## Expected output

Step 1:

```json
{"backend":"cpu","dynamics":"bs","input_features":["S","vol","r"],"layer_sizes":[3,16,16,1],"num_samples":80,"in_sample_rmse":0.22994375610590284,"out_model":"outputs/dnn_call.model.json"}
```

Step 2:

```json
{"input_features":["S","vol","r"],"num_inputs":4,"prices":[12.959403903075527,16.546975204136821,6.7605455621767367,22.703471944229864]}
```

## Interpretation

The DNN acts as a surrogate pricer: train once on simulated prices, then
reprice at microsecond latency. `in_sample_rmse ≈ 0.23` is the training fit
error in price units — acceptable for a tiny demo net.

The 4 repriced values are plausible European call prices:

| S   | vol  | r    | DNN price |
|-----|------|------|-----------|
| 100 | 0.25 | 0.05 | 12.96     |
| 105 | 0.30 | 0.04 | 16.55     |
|  95 | 0.20 | 0.03 |  6.76     |
| 110 | 0.35 | 0.06 | 22.70     |

Higher moneyness and volatility drive higher prices as expected (e.g. deep-ITM
high-vol 110/0.35 → 22.7). Accuracy scales with more samples and more epochs;
this is an intentionally minimal demonstration of the API surface.
