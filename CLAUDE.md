# Notes for agents working in this repo

Hard-won facts that are **not** derivable from reading the code, each one paid
for by a real failure. Read this before touching CI, `bin/`, or the analytics.

## 1. Binary resolution lives in `run_examples.sh` and nowhere else

Order is: `SIBELIUS_BIN` → path argument → `bin/` (with `.partNN` reassembly and
sha256 check) → `../Sibelius/build_release` → `../Sibelius/build_metal`.
**The shipped `bin/` binary outranks any sibling dev build.** `run_asian_compare.sh`
mirrors this order deliberately.

Do not add a second resolver. `ci.sh` had one, with dev builds ahead of `bin/`,
and on 2026-08-12 it scored a full run against a `../Sibelius/build_release`
binary that predated the local-vol / PDE-exotic endpoints: **51/57, six
"failures" that were nothing but a stale artifact**. Nothing in the output said
so beyond one `Binary:` line. That is why the run now also prints `Source:`.

To pin a specific binary, export `SIBELIUS_BIN`. That is the supported override
and it is honoured first.

**The general rule this repo keeps relearning:** a gate that quietly runs against
the wrong inputs still prints a verdict. If a comparison names N engines, it must
compare N engines or fail loudly — never pass quietly having skipped one. The
Asian gate shipped for months comparing 2 of the 3 engines in its own title.

## 2. The engine vendors the formulettes headers TWICE — fix both

In `../Sibelius`:

- `formulettes/BasketAnalytics.h` etc. — the Apache-licensed standalone library
- `BasketAnalytics.h` etc. at the **repo root** — what `CMakeLists.txt` actually
  compiles (`BasketAnalytics.cpp` is a one-line `#include`, and
  `include_directories(.)` resolves to the root copy)

Patching `formulettes/` alone leaves every built binary on the old source. The
two copies are byte-identical apart from the SPDX header on the `formulettes/`
side — keep them that way.

This repo's `formulettes/` is a third copy, vendored from the engine. A fix made
here has to be carried upstream by hand; nothing automates it.

## 3. Fixing the basket analytics does not change any binary

Every function in `BasketAnalytics.h` is `inline`, and **no production TU
ODR-uses them** — they are reachable only from the test suite and the
`*_cli` binaries. Nothing is emitted into `SibeliusSaga`.

Verified empirically: after fixing four defects in those headers, rebuilding
`linux-amd64` and `linux-arm64` reproduced the previously shipped binaries
**bit-for-bit**, and neither the wrong nor the corrected Gauss–Legendre node
appears anywhere in either binary. So: do not expect a pricing change from an
analytics fix here, and do not "rebuild the binaries" as if it were one.

## 4. `bin/` — what is tracked, and when a rebuild is noise

Only `*.partNN` + `*.sha256` + `reassemble.sh` + `MANIFEST.json` are tracked;
`.gitignore` excludes the reassembled ~100 MB binaries. `build-demos.sh` in the
engine repo stages them.

A macOS rebuild of *identical source* still produces different bytes: `LC_UUID`
(16 B), the ad-hoc code signature (~541 B), and `__LINKEDIT` debug-map object
timestamps (~96 B). Linux/ELF rebuilds are reproducible and come out
bit-identical. **Before committing 12 MB of binary churn, diff it** — if the
delta is only those three regions, it is metadata, not a change:

```bash
cmp -l old new | wc -l          # a few hundred scattered bytes ⇒ suspect noise
```

Cross-builds for `linux-amd64` / `linux-arm64` work from an Apple-Silicon Mac via
`docker buildx` (`./build-demos.sh linux-arm64 linux-amd64`); arm64 is native
under Docker and amd64 goes through Rosetta at usable speed. `macos-*` must be
built natively on a Mac; `linux-amd64-cuda` needs an x86_64 host with nvcc.

## 5. Build parallelism must be an explicit number

Every `cmake --build` passes `-j"$BUILD_JOBS"` (`BUILD_JOBS="${BUILD_JOBS:-4}"`).
A bare `-j` means *unlimited* under Unix Makefiles, and a command-line `-j`
overrides `MAKEFLAGS`, so it cannot be capped from the environment — the number
has to live in the scripts. QuantLib TUs run ~1–1.5 GB per compiler.

Acceptance: `grep -nE "cmake --build.* -j( |$)" ci.sh run_*.sh` returns nothing.

## 6. Odds and ends

- `fixes/` is gitignored local scratch: patches and requirement notes that have
  no home on the remote. Check it for pending work, but never commit it.
- A QuantLib build failure does **not** fail the gate — `compare_asian.py`
  defaults to a possibly-stale `quantlib/build/asian_ql`, so a broken toolchain
  can leave the gate comparing against an older revision while printing PASS.
  Still open; same family as everything else on this page.
- Green means `./ci.sh` prints `ALL GREEN`: formulettes tests, Asian gate 8/8,
  basket gate 116/116, `bin/` sha256 OK on all five, examples 57/57/0 skip.
