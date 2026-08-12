# TESTING.md — build the engine, run the examples, check the results

This manual is **self-contained and validated**: following it from a clean
checkout produces a green run. It has three parts:

1. Build a `SibeliusSaga` binary (binary-only) from the sibling `../Sibelius` repo.
2. Run the examples in this repo against that binary.
3. Understand and verify the results.

> This repo holds **no engine source and no binary** — only example inputs,
> `.aria` payoff scripts, docs, a runner, and a standalone Python comparator.
> The binary comes from `../Sibelius`.

---

## 0. Prerequisites

- A C++17 toolchain and CMake ≥ 3.5 (to build the engine in `../Sibelius`).
- Python 3 (for the tolerant JSON comparator `lib/validate.py` — standard
  library only, no packages).
- Layout: this repo and `Sibelius` are siblings:
  ```
  work/
    Sibelius/                 # the engine (source)
    price-master-examples/    # this repo
  ```
- Optional: a CUDA or Metal GPU. Without one, the `07-gpu/*` examples report
  `SKIP` instead of running.

---

## 1. Get a binary

### Option A — use a prebuilt demo binary (no build)

This repo ships ready-to-run **demo** binaries in [`bin/`](bin/) for common
platforms (`linux-amd64`, `linux-amd64-cuda`, `linux-arm64`, and — built on a
Mac — `macos-arm64-metal`). `run_examples.sh` auto-detects the one matching your
platform, so you can skip straight to [§2](#2-run-the-examples). These binaries
cap **generic scripted** Monte-Carlo at 16,384 paths; PDE and the recognized
vanilla payoff families (vanilla/barrier/asian/american/lookback) are
unrestricted — see [`bin/README.md`](bin/README.md).

### Option B — build the binary yourself (binary-only)

The examples only need the `SibeliusSaga` CLI target — not the test binary.
A source build is **uncapped** (the demo cap is a build option,
`-DSIBELIUS_DEMO=ON`, that the `bin/` binaries were built with; a plain build
leaves it OFF). From the engine repo:

```bash
cd ../Sibelius

# Binary-only build: configure once, then build just the SibeliusSaga target.
rm -rf build_release && mkdir build_release && cd build_release
cmake -DCMAKE_BUILD_TYPE=Release \
      -DUSE_CUDA=OFF -DUSE_JULIA=OFF -DUSE_OPENMP=OFF -DUSE_METAL=ON \
      -DCMAKE_POLICY_VERSION_MINIMUM=3.5 ..
make SibeliusSaga -j"$(sysctl -n hw.ncpu 2>/dev/null || nproc)"
cd ../../price-master-examples
```

This produces `../Sibelius/build_release/SibeliusSaga`, which `run_examples.sh`
auto-detects.

Notes:
- On a machine with CUDA, set `-DUSE_CUDA=ON` to enable the CUDA GPU path
  (Metal is the macOS default above). Either way, GPU examples that find no
  device simply `SKIP`.
- The full `../Sibelius/build.sh` also works — it builds everything and runs
  the engine's own native test suite (slower). The binary-only `make
  SibeliusSaga` target above is the fast path when you only want the CLI.
- The binary resolves its own runtime config (`Sibelius.chai`) relative to its
  own location inside `../Sibelius`, so you can invoke it from anywhere — you do
  **not** need to copy any config into this repo.

Confirm it runs:

```bash
"../Sibelius/build_release/SibeliusSaga" \
    examples/01-vanilla/european-call-vs-bs/input.json /tmp/out.json
cat /tmp/out.json
# -> {"price":12.350920164901867,"num_paths":65536,"num_steps":252,"rng":"portable"}
```

(The binary prints a banner / config dump to stdout; the *result* is written to
the output file, which is clean JSON. `run_examples.sh` discards the banner.)

---

## 2. Run the examples

```bash
# auto-detect (see the resolution order below):
./run_examples.sh

# or point at any binary explicitly:
SIBELIUS_BIN=/path/to/SibeliusSaga ./run_examples.sh
./run_examples.sh /path/to/SibeliusSaga
```

**Resolution order**, highest first — `run_examples.sh` is the only place this
is decided, and `ci.sh` / `run_asian_compare.sh` defer to it:

1. `SIBELIUS_BIN`, or the path passed as an argument
2. the shipped demo binary in [`bin/`](bin/) for your platform (reassembled from
   its `.partNN` chunks and sha256-checked on the fly)
3. `../Sibelius/build_release/SibeliusSaga`, then `../Sibelius/build_metal/SibeliusSaga`

Note that **`bin/` outranks a sibling dev build**: the shipped binary is pinned
by sha256, a dev build is whatever was last compiled there and can silently be
months stale. If you are iterating on the engine, export `SIBELIUS_BIN` so your
build is used deliberately rather than by accident. Every run prints the binary
it chose *and* which of the three sources it came from — check that line before
believing a result.

> Agents: [`CLAUDE.md`](CLAUDE.md) collects the non-obvious traps in this repo
> (duplicate vendored headers, when a binary rebuild is pure metadata churn,
> why parallelism is pinned). Worth reading before changing CI or `bin/`.

Expected tail on a machine **with** a GPU (CUDA or Metal):

```
Results: 34 pass, 0 fail, 0 skip, 0 new, 0 recorded
```

On a machine **without** a GPU, the three `07-gpu/*` steps report `SKIP`:

```
Results: 31 pass, 0 fail, 3 skip, 0 new, 0 recorded
```

Either way the exit code is **0** when there are no failures. A non-zero exit
or any `FAIL` line means something is wrong — the failing example's diff (or
error) is printed inline.

### Useful flags

```bash
./run_examples.sh --no-compare     # run everything, don't diff goldens
./run_examples.sh --update         # re-record goldens (after an intended change)
ARIA_REL_TOL=1e-4 ./run_examples.sh # tighten the numeric tolerance (default 1e-3)
```

### Running one example by hand

Single-step example:

```bash
"$SIBELIUS_BIN" examples/03-models/heston-closed-form/input.json /tmp/out.json
cat /tmp/out.json   # {"price":10.39...,"implied_vol":0.198...}
```

Multi-step example (run the numbered steps in order — step 1 writes a model that
step 2 reads, into `outputs/`):

```bash
"$SIBELIUS_BIN" examples/06-ml/dnn-train-reprice/1-train.json   /tmp/train.json
"$SIBELIUS_BIN" examples/06-ml/dnn-train-reprice/2-reprice.json /tmp/reprice.json
cat /tmp/reprice.json
```

Always invoke from the repo root: exotics reference `payoffs/<name>.aria` and
the ML steps write to `outputs/` using paths relative to the current directory.

---

## 3. What "correct" looks like

`run_examples.sh` compares each non-GPU example's output to a recorded golden in
that example's `expected/` directory, using `lib/validate.py`:

- **Numbers** must agree within relative tolerance `1e-3` / absolute `1e-6`.
- **Structure** (keys, list lengths) must match exactly.
- Run-dependent keys — `elapsed_ms`, `gpu`, `rng`, timestamps — are ignored.

Goldens were recorded with the engine's **portable RNG** (`"rng":"portable"`),
which is bit-reproducible across OS and compiler, so Monte-Carlo prices match
everywhere. Deterministic endpoints (Heston closed form, calibration, capital,
scenario) don't depend on RNG at all.

**GPU examples (`07-gpu/*`) are structural-only.** They pass if they run clean,
and `SKIP` if no device is present; their device-specific numbers are *not*
diffed (the values in their `expected/` dirs are reference samples captured on
macOS/Metal). The same is true in spirit for any CPU example whose endpoint
transparently used GPU acceleration where available (e.g. `AriaLSMPrice`,
`AriaBookPrice` report `"gpu":"metal"`); the `gpu` field is ignored by the
comparator and the priced values are reproducible via portable RNG.

Per-example expected values and their interpretation are in each example's own
`README.md`. A few worth knowing up front:

| Example | Headline | Sanity check |
|---------|----------|--------------|
| `01-vanilla/european-call-vs-bs` | price ≈ 12.351 | matches PDE pv 12.337 (≈0.1%) |
| `01-vanilla/greeks-pde` | delta ≈ 0.627 | ≈ N(d1) for ATM call |
| `03-models/heston-closed-form` | price ≈ 10.394, iv ≈ 19.85% | iv just under 20% (rho<0) |
| `04-.../credit-leg` | price = 0 | **expected** — no issuer hazard curve configured (see its README) |
| `05-risk/xva-vanilla-call` | total_xva ≈ 6.9e-4 | DVA = 0 for a long call |
| `06-ml/deep-hedge` | DNN worse than BS | **expected** — minimal REINFORCE demo (see its README) |

---

## 3b. Asian options: the 3-way "must match" cross-check

The Asian examples are validated against two independent analytics, not just a
recorded golden. See [docs/ASIAN_OPTIONS.md](docs/ASIAN_OPTIONS.md) for the maths.

```bash
# Builds formulettes/asian_cli and (once, slow) QuantLib v1.38, then compares
# the analytics, QuantLib, and Sibelius MC prices:
SIBELIUS_BIN=../Sibelius/build_release/SibeliusSaga ./run_asian_compare.sh
# skip the slow QuantLib build:
./run_asian_compare.sh --no-quantlib
```

Expected: the continuous-geometric price matches between `formulettes` and
QuantLib to ~1e-9 (both exact closed forms); the Monte-Carlo prices match the
analytics within a documented Monte-Carlo band; a flat local-vol surface
reproduces the Black-Scholes price. The local-vol / hybrid-LV examples are
`structural` in `run_examples.sh` (run-clean, not golden-diffed) because their MC
output is not bit-reproducible across platforms.

### Dev container (reproducible, multi-arch)

A `.devcontainer/` (Ubuntu 24.04, arch-agnostic — linux/amd64 and linux/arm64)
builds everything and runs `ci.sh` on create. `ci.sh` is the manual CI entry
point (no GitHub Actions): formulettes unit tests → QuantLib must-match gate →
full example suite (if a `SibeliusSaga` binary is present). Pin the architecture
with `DEV_PLATFORM=linux/amd64` (or `linux/arm64`).

---

## 4. Troubleshooting

| Symptom | Cause / fix |
|---------|-------------|
| `ERROR: no SibeliusSaga binary found` | Build step 1, or `export SIBELIUS_BIN=...`, or pass the path as an argument. |
| QuantLib build is very slow the first time | Expected — it fetches + compiles QuantLib v1.38 from source once, then caches. |
| `MUST-MATCH GATE: nothing to check` | Neither `asian_cli`, `asian_ql`, nor `SIBELIUS_BIN` was found — build them or set the path. |
| All MC prices differ by ~0.1–1% | Your binary predates portable RNG, or you removed `"rng":"portable"`. Rebuild from current `../Sibelius`. |
| `07-gpu/*` all `SKIP` | No CUDA/Metal device — expected; not a failure. |
| `FAIL ... (error in output)` | The first 300 chars of the engine's error are printed; inspect the input and the engine version. |
| A `NEW` line appears | A new example has no golden yet — run `./run_examples.sh --update` once to record it, then re-run to confirm. |

---

## 5. Adding an example (and keeping this green)

1. Create `examples/<NN-category>/<name>/` with an `input.json` (use
   `"rng":"portable"` for any Monte-Carlo endpoint). Multi-step? Use
   `1-...json`, `2-...json` so the producer runs before the consumer.
2. Put any payoff script in `payoffs/` and reference it as
   `"script_file": "payoffs/<name>.aria"`.
3. Write a `README.md` (see existing ones for the house style).
4. `./run_examples.sh --update` to record `expected/`, then `./run_examples.sh`
   to confirm it diffs green.
5. Add a catalog row in `CATALOG.md` (flip the endpoint from ✱ backlog to ✔).
