# Provenance

The C++ sources in this directory (`*.h`, `*.cpp`, `LICENSE`, `NOTICE`) are a
**verbatim copy** of the `formulettes/` analytics library from the Sibelius
repository. They are licensed under the Apache License, Version 2.0 (see
`LICENSE` / `NOTICE`) and have **no dependency on the Sibelius engine** — only a
standard C++17 compiler is required.

- Upstream: `Sibelius/formulettes`
- Copied from commit: `7cc2609e51b649dbe8f6e2c4af45236b254faf20`
- Branch: `feat/asian-options`

Files added in this repo (NOT from upstream):

- `asian_cli.cpp` — small CLI that prints Asian average-rate analytic prices as
  JSON, used by the example comparison harness.
- `CMakeLists.txt` — standalone build (analytics CLI + the upstream test
  harness); independent of the Sibelius engine build.

## Updating

To refresh from upstream, re-copy the `*.h`/`*.cpp`/`LICENSE`/`NOTICE` files and
update the commit hash above. Do not edit the copied analytics here; make
changes upstream in Sibelius and re-copy, so the analytics that the examples
compare against stay identical to the engine's.
