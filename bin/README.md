# `bin/` — prebuilt **demo** SibeliusSaga binaries

These are ready-to-run, **capacity-limited demo** builds of the `SibeliusSaga`
engine, so you can run the examples in this repo without building from source.
`run_examples.sh` auto-detects the binary matching your platform.

| file | platform | GPU backend | status |
|------|----------|-------------|--------|
| `SibeliusSaga-linux-amd64`        | Linux x86-64            | none (CPU) | ✅ shipped |
| `SibeliusSaga-linux-amd64-cuda`   | Linux x86-64 + NVIDIA   | CUDA | ✅ shipped |
| `SibeliusSaga-linux-arm64`        | Linux aarch64           | none (CPU) | built on an arm64 host (or a host with QEMU `binfmt`) via `Sibelius/build-demos.sh linux-arm64` |
| `SibeliusSaga-macos-arm64-metal`  | macOS Apple-Silicon     | Metal | built on a Mac — see the engine repo's `build-demos-macos.md` / CI |
| `SibeliusSaga-macos-arm64`        | macOS Apple-Silicon     | none (CPU) | built on a Mac via `Sibelius/build-demos.sh macos-arm64` |

On Apple Silicon `run_examples.sh` prefers the `-metal` binary and falls back to
the CPU-only one.

Every endpoint now has a CPU path: `AriaLSMPrice/1` gained a CPU
Longstaff-Schwartz backend (2026-08-08), so American pricing no longer needs a
GPU. It agrees with Metal to ~8e-5 relative on `01-vanilla/american-put-lsm`
(9.799480 vs 9.800245); the result carries `"gpu": "cpu"` or `"metal"` so you
can always tell which backend priced it, and that example now carries an
`expected/.tolerance` covering the spread.

One example still does not pass on the CPU-only build: `05-risk/book-price`,
whose golden was recorded on Metal — the CPU reduction order moves `book_pv` by
~0.2% and one `trade_pvs` entry by ~1%. So the CPU-only binary scores
54 pass / 1 fail / 2 skip against Metal-recorded goldens, versus 57/57 for
`-metal`. **Prefer `-metal` for golden diffing on a Mac**; the CPU-only binary
is for hosts where the Metal endpoints are unwanted or unavailable.

`MANIFEST.json` records each shipped binary's platform, SHA-256 and its part
list. The `linux-arm64` and `macos-arm64-metal` binaries are produced on their
respective runners and dropped in here (the amd64 build host used for this drop
has no arm64/macOS cross-build capability); the build recipes for all four are in
the engine repo.

## Reassemble first — the binaries ship split into ≤30 MB parts

Each ~100 MB binary is too large for a single git blob, so it is shipped as a set
of **`SibeliusSaga-<platform>.partNN`** chunks (≤30 MB each) plus a
**`.sha256`** sidecar. Concatenate them back before use:

```bash
./reassemble.sh                    # rebuild every platform present, verify sha256
./reassemble.sh linux-amd64-cuda   # just one
# -> writes ./SibeliusSaga-<platform> (chmod +x), checks it against .sha256
```

`run_examples.sh` does this automatically for the platform it needs, so if you
only run the examples you can skip the manual step. To reassemble by hand:

```bash
cat SibeliusSaga-linux-amd64.part* > SibeliusSaga-linux-amd64
chmod +x SibeliusSaga-linux-amd64
```

## What "demo" means

The demo cap limits **only generic scripted Monte-Carlo capacity**:

- **Generic scripted Monte-Carlo is capped at 16,384 paths** (= 65536 / 4).
  This applies to `AriaMCPrice/1`, `AriaMCPriceLV/1`, `AriaGPUPrice/1`,
  `AriaQMCPrice/1` when the payoff is an *arbitrary user script*, and to
  `AriaBookPrice/1` unless **every** trade in the book is a recognized payoff
  (per-trade recognition — one generic trade caps the whole book).
- **PDE is never capped** (it has no path count) — full-accuracy Greeks etc.
- **Recognized vanilla payoff families are never capped**, at full accuracy,
  under **any** model (Black-Scholes, Dupire local-vol, hybrid-LV):
  **vanilla European, barrier, asian, american, lookback**.
  American early-exercise via `AriaLSMPrice/1` is likewise uncapped.

Recognition is by payoff identity (a hash of the normalized payoff script), so a
recognized family is exempt for **any** strike / barrier / maturity — but a
hand-written script that isn't one of the recognized families runs in
generic-scripted mode and is capped. The recognized payoff scripts are the ones
shipped in [`../payoffs/`](../payoffs) (asian, barrier, lookback) and the inline
vanilla/barrier scripts used by the `01-vanilla` / `02-exotics` examples.

When a request is capped, the reply says so explicitly:

```json
{ "price": 17.02, "num_paths": 16384, "demo_capped": true, "num_paths_requested": 1000000, ... }
```

## See the cap (and the exemption) yourself

```bash
BIN=bin/SibeliusSaga-linux-amd64   # or your platform's binary

# 1) Arbitrary script asking for 1,000,000 paths -> capped to 16,384.
cat > /tmp/generic.json <<'JSON'
{"name":"AriaMCPrice/1","arguments":[{
  "script":"contract Weird { let S = spot(\"X\") one(KRW) |> scale(log(S) + max(S - 100.0, 0.0)) |> when(2026-01-01) }",
  "spot":100,"vol":0.25,"rate":0.05,"T":1.0,"num_paths":1000000,"num_steps":50,"seed":42,"rng":"portable"}]}
JSON
$BIN /tmp/generic.json /tmp/generic.out; cat /tmp/generic.out
# -> {"demo_capped":true,"num_paths":16384,"num_paths_requested":1000000, ...}

# 2) A recognized asian payoff asking for 1,000,000 paths -> kept.
cat > /tmp/asian.json <<'JSON'
{"name":"AriaMCPrice/1","arguments":[{
  "script_file":"payoffs/asian_arith_call.aria",
  "spot":100,"vol":0.25,"rate":0.05,"T":1.0,"num_paths":1000000,"num_steps":50,"seed":42,"rng":"portable"}]}
JSON
$BIN /tmp/asian.json /tmp/asian.out; cat /tmp/asian.out
# -> {"num_paths":1000000, ...}   (no demo_capped: recognized payoff)
```

Each binary also prints a one-line banner to **stderr** on first use:

```
*** DEMO BUILD — generic scripted Monte-Carlo capped at 16384 paths; PDE and
    recognized vanilla payoffs (vanilla/barrier/asian/american/lookback) are unrestricted. ***
```
