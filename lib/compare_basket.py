#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""
compare_basket.py — the two-asset min/max ("worst-of" / "best-of") must-match gate.

Checks the formulettes Stulz closed form against three independent QuantLib
computations of the same prices:

  1. formulettes analytics  (basket_cli)  -- Stulz 1982 via GenzBivariate
  2. QuantLib StulzEngine   (basket_ql --engine analytic)  -- independent closed form
  3. QuantLib MC            (basket_ql --engine mc)  -- MCEuropeanBasketEngine
  4. QuantLib 2-D PDE       (basket_ql --engine fd)  -- Fd2dBlackScholesVanillaEngine

WHY QUANTLIB SUPPLIES BOTH THE MC AND THE PDE LEG, AND WHAT THAT COSTS:
The Sibelius engine cannot price this payoff at all today. AriaMCPrice/1 takes a
single scalar spot/vol and accepts no correlation, and all three PDE endpoints
(AriaPDEPriceLV, AriaPDEPriceAsianLV, AriaPDEPriceLookbackLV) are 1-D in spot.
CATALOG.md lists "PDE 2D" and multi-asset models as backlog. So MC and PDE both
come from QuantLib. They are independent OF FORMULETTES -- different codebase,
different discretisation, different bivariate-normal implementation -- which is
what this gate needs. They are NOT independent of each other. Stated here rather
than buried, because a cross-check whose independence is overestimated is worse
than none.

THE EXPIRY-ROUNDING TRAP:
QuantLib expiries land on whole days, so the effective year fraction is
round(T*365)/365, not T. At T=0.5 that is 183/365 = 0.50137 -- a ~3e-3 move in a
basket price, three thousand times the 1e-6 analytic band. Both sides are
therefore driven from the SAME integer day count: basket_ql gets --expiry-days,
basket_cli gets --T days/365. Use floor(x+0.5), not Python round(), which is
banker's rounding and disagrees with C lround at exact .5.

Comparisons and tolerances:

  EXACT (closed form vs closed form, same model, no MC, no discretisation):
    * formulettes == QuantLib StulzEngine                    -> |d| < 1e-6

  MONTE-CARLO BAND (a true 4-sigma band from the engine's own error estimate,
  not a hand-tuned constant; 4 sigma keeps the expected false-failure rate
  across the whole gate near 0.3% instead of the ~11% a 3-sigma band would give
  over this many checks):
    * formulettes ~ QuantLib MC          -> |d| <= 4 * errorEstimate() + 1e-4

  PDE BAND (QuantLib's own basket test-suite uses 1% relative):
    * formulettes ~ QuantLib 2-D PDE     -> |d| <= 1e-2 * |ref| + 1e-2

  EXACT IDENTITIES (formulettes against itself; free, and fatal to a sign flip):
    * min/max parity  cmin + cmax == c(S1) + c(S2)           -> |d| < 1e-9
    * ordering        cmin <= min(c1,c2) <= max(c1,c2) <= cmax

Each binary is optional: if one is missing the corresponding checks are SKIPPED
(and reported), not failed -- but a run with zero checks exits 1, so an
all-skipped environment cannot report green.

Usage:
  compare_basket.py [--basket-cli PATH] [--basket-ql PATH]
                    [--samples 400000] [--seed 42] [--quick]
Exit code 0 if all *run* checks pass.
"""
import argparse
import json
import math
import os
import subprocess
import sys

# ---------------------------------------------------------------------------
# Scenarios. b is the Haug cost of carry; QuantLib gets q = r - b.
# ---------------------------------------------------------------------------
def scen(name, S1, S2, X, T, r, b1, b2, v1, v2, rho, heavy=False):
    return dict(name=name, S1=S1, S2=S2, X=X, T=T, r=r, b1=b1, b2=b2,
                v1=v1, v2=v2, rho=rho, heavy=heavy)


# The Haug market used by TestBasketAnalytics05 (cmax = 8.0700, pmax = 1.2181).
HAUG = dict(S2=105, X=98, T=0.5, r=0.05, b1=-0.01, b2=-0.04, v1=0.11, v2=0.16)

SCENARIOS = [
    # The point the sign bug blew up on: cmin read 73.894456, true 4.806841665195.
    scen("2F-ref", 100, 100, 100, 1.0, 0.02, 0.02, 0.02, 0.20, 0.20, 0.60, heavy=True),
    # Haug's published point -- the control that was always correct.
    scen("haug", 100, **HAUG, rho=0.63, heavy=True),
    # High |rho|: exercises the GenzBivariate branch that returned NaN before
    # the 2026-08-08 fixes (NG out of bounds, node typo, *2 where Genz /2).
    scen("high-rho+", 100, 100, 100, 1.0, 0.02, 0.02, 0.02, 0.20, 0.20, 0.90, heavy=True),
    scen("high-rho-", 100, 100, 100, 1.0, 0.02, 0.02, 0.02, 0.20, 0.20, -0.90, heavy=True),
    scen("near-rho1", 100, 100, 100, 1.0, 0.02, 0.02, 0.02, 0.20, 0.20, 0.98),
]
# Moneyness x correlation grid on the Haug market (analytic + identities only).
for _s1 in (90, 100, 110):
    for _rho in (-0.5, 0.0, 0.63):
        SCENARIOS.append(scen(f"grid S1={_s1} rho={_rho:+.2f}", _s1, **HAUG, rho=_rho))


def run(cmd):
    return subprocess.run(cmd, capture_output=True, text=True)


def cli_price(binary, **kw):
    args = [binary]
    for k, v in kw.items():
        args += ["--" + k.replace("_", "-"), str(v)]
    r = run(args)
    if r.returncode != 0:
        raise RuntimeError(f"{os.path.basename(binary)} failed: {r.stderr.strip()}")
    return json.loads(r.stdout)


def bs_call(S, X, T, r, b, v):
    """Haug generalized Black-Scholes call, to evaluate the parity identity."""
    d1 = (math.log(S / X) + (b + v * v / 2.0) * T) / (v * math.sqrt(T))
    d2 = d1 - v * math.sqrt(T)
    N = lambda x: 0.5 * math.erfc(-x / math.sqrt(2.0))
    return S * math.exp((b - r) * T) * N(d1) - X * math.exp(-r * T) * N(d2)


def main():
    here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    ap = argparse.ArgumentParser()
    ap.add_argument("--basket-cli", default=os.path.join(here, "formulettes/build/basket_cli"))
    ap.add_argument("--basket-ql", default=os.path.join(here, "quantlib/build/basket_ql"))
    ap.add_argument("--samples", type=int, default=400000)
    ap.add_argument("--seed", type=int, default=42)
    ap.add_argument("--xgrid", type=int, default=200)
    ap.add_argument("--ygrid", type=int, default=200)
    ap.add_argument("--tgrid", type=int, default=50)
    ap.add_argument("--quick", action="store_true",
                    help="analytic + identities only; skip the MC and PDE legs")
    args = ap.parse_args()

    have_cli = os.path.exists(args.basket_cli)
    have_ql = os.path.exists(args.basket_ql)

    fails, checks, skips = [], 0, []

    def check(label, a, b, tol, note=""):
        nonlocal checks
        d = abs(a - b)
        ok = d <= tol
        checks += 1
        print(f"  [{'OK  ' if ok else 'FAIL'}] {label}: {a:.6f} vs {b:.6f}  "
              f"|d|={d:.2e}  tol={tol:.2e}{note}")
        if not ok:
            fails.append(label)

    print("=== two-asset min/max must-match gate "
          f"(samples={args.samples}, seed={args.seed}, "
          f"pde={args.xgrid}x{args.ygrid}x{args.tgrid}) ===")

    if not have_cli:
        skips.append(f"everything (basket_cli missing at {args.basket_cli})")
    if not have_ql:
        skips.append(f"QuantLib legs (basket_ql missing at {args.basket_ql})")

    for sc in SCENARIOS:
        # Drive BOTH sides from the same integer day count -- see module docstring.
        days = int(math.floor(sc["T"] * 365.0 + 0.5))
        T_eff = days / 365.0
        q1, q2 = sc["r"] - sc["b1"], sc["r"] - sc["b2"]
        print(f"\n-- {sc['name']}:  S1={sc['S1']} S2={sc['S2']} X={sc['X']} "
              f"rho={sc['rho']:+.2f} T={T_eff:.6f} ({days}d) r={sc['r']}")

        if not have_cli:
            continue

        f = {}
        for kind in ("min", "max"):
            for cp in ("call", "put"):
                f[(kind, cp)] = cli_price(
                    args.basket_cli, kind=kind, cp=cp, S1=sc["S1"], S2=sc["S2"],
                    X=sc["X"], T=T_eff, r=sc["r"], b1=sc["b1"], b2=sc["b2"],
                    v1=sc["v1"], v2=sc["v2"], rho=sc["rho"])["price"]

        # --- exact identities, formulettes against itself (no binary needed) ---
        c1 = bs_call(sc["S1"], sc["X"], T_eff, sc["r"], sc["b1"], sc["v1"])
        c2 = bs_call(sc["S2"], sc["X"], T_eff, sc["r"], sc["b2"], sc["v2"])
        check("  parity cmin+cmax == c(S1)+c(S2)",
              f[("min", "call")] + f[("max", "call")], c1 + c2, 1e-9)
        checks += 1
        lo, hi = min(c1, c2), max(c1, c2)
        ordered = (f[("min", "call")] <= lo + 1e-9 <= hi + 1e-9 <= f[("max", "call")] + 1e-9)
        print(f"  [{'OK  ' if ordered else 'FAIL'}]   ordering "
              f"cmin={f[('min','call')]:.6f} <= {lo:.6f} <= {hi:.6f} <= cmax={f[('max','call')]:.6f}")
        if not ordered:
            fails.append(f"{sc['name']} ordering")

        if not have_ql:
            continue

        qlargs = dict(S1=sc["S1"], S2=sc["S2"], X=sc["X"], expiry_days=days,
                      r=sc["r"], q1=q1, q2=q2, v1=sc["v1"], v2=sc["v2"], rho=sc["rho"])

        for kind in ("min", "max"):
            for cp in ("call", "put"):
                lbl = f"{kind}-{cp}"
                a = cli_price(args.basket_ql, kind=kind, cp=cp, engine="analytic", **qlargs)
                assert abs(a["T_eff"] - T_eff) < 1e-12, "T_eff disagreement between sides"
                check(f"  EXACT {lbl}: formulettes==StulzEngine", f[(kind, cp)], a["price"], 1e-6)

                if args.quick or not sc["heavy"]:
                    continue

                m = cli_price(args.basket_ql, kind=kind, cp=cp, engine="mc",
                              samples=args.samples, seed=args.seed, **qlargs)
                se = m["error_estimate"]
                check(f"  MC    {lbl}: formulettes~QuantLib MC", f[(kind, cp)], m["price"],
                      4.0 * se + 1e-4, note=f"  (4*se, se={se:.2e})")

                p = cli_price(args.basket_ql, kind=kind, cp=cp, engine="fd",
                              xgrid=args.xgrid, ygrid=args.ygrid, tgrid=args.tgrid, **qlargs)
                check(f"  PDE   {lbl}: formulettes~QuantLib 2-D PDE", f[(kind, cp)], p["price"],
                      1e-2 * abs(a["price"]) + 1e-2, note="  (1% rel)")

    print(f"\n--- {checks} checks run, {len(fails)} failed ---")
    for s in skips:
        print(f"  [SKIP] {s}")
    if fails:
        print("BASKET MUST-MATCH GATE: FAIL")
        for x in fails:
            print(f"    failed: {x}")
        return 1
    if checks == 0:
        print("BASKET MUST-MATCH GATE: nothing to check (no binaries available)")
        return 1
    print("BASKET MUST-MATCH GATE: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
