#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""
compare_asian.py — the Asian "must match" gate.

Checks that the three independent implementations of Asian average-rate option
prices agree:

  1. formulettes analytics   (asian_cli)         -- closed form / Turnbull-Wakeman
  2. QuantLib                (asian_ql)          -- pinned v1.38, FetchContent
  3. Sibelius Monte Carlo    (SibeliusSaga)      -- AriaMCPrice / AriaMCPriceLV

Comparisons and tolerances:

  EXACT (closed-form vs closed-form, no Monte-Carlo, no fixing-date convention):
    * Continuous geometric: formulettes == QuantLib            -> |Δ| < 1e-4

  MONTE-CARLO BAND (one side is MC, so allow Monte-Carlo + approximation error):
    * Sibelius geo MC      ~ formulettes discrete-geo (n=steps) -> |Δ| < 0.03
    * Sibelius arith MC    ~ formulettes Turnbull-Wakemen disc  -> |Δ| < 0.06
    * Sibelius LV(flat) MC ~ formulettes arith analytic         -> |Δ| < 0.06
    * QuantLib arith MC    ~ Sibelius arith MC                  -> |Δ| < 0.06  (if QL present)

Each tool is optional: if a binary is missing the corresponding checks are
SKIPPED (reported), not failed, so the gate still runs in partial environments.

Usage:
  compare_asian.py [--saga PATH] [--asian-cli PATH] [--asian-ql PATH]
                   [--steps 252] [--paths 400000] [--seed 42]
Exit code 0 if all *run* checks pass.
"""
import argparse
import json
import os
import subprocess
import sys

# Canonical scenario (b = r, i.e. q = 0; matches the example inputs).
S, K, T, R, Q, V = 100.0, 100.0, 1.0, 0.05, 0.0, 0.20
B = R - Q


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def cli_price(asian_cli, **kw):
    args = [asian_cli]
    for k, v in kw.items():
        args += [f"--{k}", str(v)]
    r = run(args)
    if r.returncode != 0:
        raise RuntimeError(f"asian_cli failed: {r.stderr.strip()}")
    return json.loads(r.stdout)["price"]


def ql_price(asian_ql, **kw):
    args = [asian_ql]
    for k, v in kw.items():
        args += [f"--{k}", str(v)]
    r = run(args)
    if r.returncode != 0:
        raise RuntimeError(f"asian_ql failed: {r.stderr.strip()}")
    return json.loads(r.stdout)["price"]


def saga_price(saga, script_file, extra, steps, paths, seed, name="AriaMCPrice"):
    arg = {"script_file": script_file, "spot": S, "rate": R, "T": T,
           "num_paths": paths, "num_steps": steps, "seed": seed}
    if name == "AriaMCPrice":
        arg["vol"] = V
        arg["rng"] = "portable"
    arg.update(extra)
    job = {"name": f"{name}/1", "arguments": [arg]}
    inp = "/tmp/_cmp_in.json"
    out = "/tmp/_cmp_out.json"
    with open(inp, "w") as f:
        json.dump(job, f)
    r = run([saga, inp, out])
    if r.returncode != 0 or not os.path.exists(out):
        raise RuntimeError(f"SibeliusSaga failed: {r.stderr[-300:]}")
    with open(out) as f:
        return json.load(f)["price"]


def main():
    here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    ap = argparse.ArgumentParser()
    ap.add_argument("--saga", default=os.environ.get("SIBELIUS_BIN", ""))
    ap.add_argument("--asian-cli", default=os.path.join(here, "formulettes/build/asian_cli"))
    ap.add_argument("--asian-ql", default=os.path.join(here, "quantlib/build/asian_ql"))
    ap.add_argument("--payoffs", default=os.path.join(here, "payoffs"))
    ap.add_argument("--steps", type=int, default=252)
    ap.add_argument("--paths", type=int, default=400000)
    ap.add_argument("--seed", type=int, default=42)
    args = ap.parse_args()

    have_cli = os.path.exists(args.asian_cli)
    have_ql = os.path.exists(args.asian_ql)
    have_saga = args.saga and os.path.exists(args.saga)

    n = args.steps
    fails, checks, skips = [], 0, []

    def check(label, a, b, tol):
        nonlocal checks
        d = abs(a - b)
        ok = d <= tol
        checks += 1
        status = "OK  " if ok else "FAIL"
        print(f"  [{status}] {label}: {a:.6f} vs {b:.6f}  |Δ|={d:.6f}  tol={tol}")
        if not ok:
            fails.append(label)

    print("=== Asian must-match gate "
          f"(S={S} K={K} T={T} r={R} q={Q} v={V}, n={n}, paths={args.paths}) ===")

    # 1. EXACT: continuous geometric, formulettes vs QuantLib.
    if have_cli and have_ql:
        for cp in ("call", "put"):
            a = cli_price(args.asian_cli, type="geo", avg="cont", cp=cp,
                          S=S, K=K, T=T, r=R, b=B, v=V)
            b = ql_price(args.asian_ql, type="geo", avg="cont", cp=cp,
                         S=S, K=K, T=T, r=R, q=Q, v=V)
            check(f"EXACT cont-geo {cp}: formulettes==QuantLib", a, b, 1e-4)
        # discrete geometric (date-rounded fixings -> looser tol)
        for cp in ("call", "put"):
            a = cli_price(args.asian_cli, type="geo", avg="disc", cp=cp,
                          S=S, K=K, T=T, r=R, b=B, v=V, n=n)
            b = ql_price(args.asian_ql, type="geo", avg="disc", cp=cp,
                         S=S, K=K, T=T, r=R, q=Q, v=V, n=n)
            check(f"disc-geo {cp}: formulettes~QuantLib", a, b, 5e-3)
    else:
        skips.append("formulettes/QuantLib analytic checks (binary missing)")

    # 2. MC BAND: Sibelius geometric MC vs formulettes discrete-geo(n).
    if have_saga and have_cli:
        mc = saga_price(args.saga, os.path.join(args.payoffs, "asian_geo_call.aria"),
                        {}, n, args.paths, args.seed)
        an = cli_price(args.asian_cli, type="geo", avg="disc", cp="call",
                       S=S, K=K, T=T, r=R, b=B, v=V, n=n)
        check("MC geo: Sibelius~formulettes disc-geo", mc, an, 0.03)

        mc = saga_price(args.saga, os.path.join(args.payoffs, "asian_arith_call.aria"),
                        {}, n, args.paths, args.seed)
        an = cli_price(args.asian_cli, type="arith", avg="disc", cp="call",
                       S=S, K=K, T=T, r=R, b=B, v=V, n=n)
        check("MC arith: Sibelius~formulettes TW-disc", mc, an, 0.06)

        # LV flat surface must reproduce the BS arithmetic price.
        flat = {"dynamics": "dupire",
                "surface": {"t_grid": [0.0, 2.0], "logS_grid": [3.0, 6.2],
                            "vol": [[V, V], [V, V]]}}
        mc = saga_price(args.saga, os.path.join(args.payoffs, "asian_arith_call.aria"),
                        flat, n, args.paths, args.seed, name="AriaMCPriceLV")
        an = cli_price(args.asian_cli, type="arith", avg="disc", cp="call",
                       S=S, K=K, T=T, r=R, b=B, v=V, n=n)
        check("MC LV-flat: Sibelius~formulettes arith (==BS)", mc, an, 0.06)
    else:
        skips.append("Sibelius MC checks (SIBELIUS_BIN / asian_cli missing)")

    # 3. QuantLib arithmetic MC vs Sibelius arithmetic MC.
    if have_saga and have_ql:
        qmc = ql_price(args.asian_ql, type="arith", avg="disc", cp="call",
                       S=S, K=K, T=T, r=R, q=Q, v=V, n=n, engine="mc",
                       samples=args.paths, seed=args.seed)
        smc = saga_price(args.saga, os.path.join(args.payoffs, "asian_arith_call.aria"),
                         {}, n, args.paths, args.seed)
        check("MC arith: QuantLib~Sibelius", qmc, smc, 0.06)

    print(f"--- {checks} checks run, {len(fails)} failed ---")
    for s in skips:
        print(f"  [SKIP] {s}")
    if fails:
        print("MUST-MATCH GATE: FAIL")
        return 1
    if checks == 0:
        print("MUST-MATCH GATE: nothing to check (no binaries available)")
        return 1
    print("MUST-MATCH GATE: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
