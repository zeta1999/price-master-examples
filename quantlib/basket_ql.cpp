// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
//
// basket_ql — price two-asset min/max ("worst-of" / "best-of") European options
// with QuantLib, three independent ways, and print the price as JSON. Mirrors
// formulettes/basket_cli so the comparison harness can check that the
// formulettes closed form, an independent closed form, a Monte-Carlo and a 2-D
// PDE all agree.
//
//   --engine analytic : StulzEngine (Stulz 1982) -- independent closed form
//   --engine mc       : MCEuropeanBasketEngine, reports errorEstimate()
//   --engine fd       : Fd2dBlackScholesVanillaEngine -- 2-D finite difference
//
// Usage (same market flags as basket_cli, but dividend yields instead of carry):
//   basket_ql --kind min|max --cp call|put --engine analytic|mc|fd \
//             --S1 100 --S2 105 --X 98 --T 0.5 --r 0.05 \
//             --q1 0.06 --q2 0.09 --v1 0.11 --v2 0.16 --rho 0.63 \
//             [--samples 400000] [--seed 42] \
//             [--xgrid 200 --ygrid 200 --tgrid 50] [--expiry-days N]
//
// Conventions matched to asian_ql.cpp so the two references stay comparable:
//   Actual/365 Fixed, NullCalendar, evaluation date 15 May 2025, and the
//   expiry set a whole number of DAYS out.
//
//   b (cost of carry) = r - q.  formulettes/Sibelius use b directly; pass q=r-b.
//
// THE EXPIRY TRAP: maturity must land on a whole day, so the effective year
// fraction is round(T*365)/365, NOT T. At T=0.5 that is 183/365 = 0.50137,
// which moves a basket price by ~3e-3 -- three thousand times a 1e-6 gate. Pass
// --expiry-days explicitly, and give formulettes the SAME days/365, or the
// comparison measures the calendar rather than the maths. "T_eff" is always
// echoed in the output so a caller can assert the two sides used one number.

#include <ql/quantlib.hpp>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <string>
#include <vector>

using namespace QuantLib;

int main(int argc, char** argv) {
    std::string kind = "min", cp = "call", engine = "analytic";
    Real S1 = 100, S2 = 105, X = 98, T = 0.5, r = 0.05;
    Real q1 = 0.06, q2 = 0.09, v1 = 0.11, v2 = 0.16, rho = 0.63;
    Size samples = 400000, xGrid = 200, yGrid = 200, tGrid = 50;
    BigNatural seed = 42;
    Integer expiryDays = -1;   // <0 => derive from T

    for (int i = 1; i < argc - 1; ++i) {
        std::string a = argv[i]; const char* val = argv[i + 1];
        if      (a == "--kind")        { kind = val; ++i; }
        else if (a == "--cp")          { cp = val; ++i; }
        else if (a == "--engine")      { engine = val; ++i; }
        else if (a == "--S1")          { S1 = atof(val); ++i; }
        else if (a == "--S2")          { S2 = atof(val); ++i; }
        else if (a == "--X")           { X = atof(val); ++i; }
        else if (a == "--T")           { T = atof(val); ++i; }
        else if (a == "--r")           { r = atof(val); ++i; }
        else if (a == "--q1")          { q1 = atof(val); ++i; }
        else if (a == "--q2")          { q2 = atof(val); ++i; }
        else if (a == "--v1")          { v1 = atof(val); ++i; }
        else if (a == "--v2")          { v2 = atof(val); ++i; }
        else if (a == "--rho")         { rho = atof(val); ++i; }
        else if (a == "--samples")     { samples = (Size)atoi(val); ++i; }
        else if (a == "--seed")        { seed = (BigNatural)atoi(val); ++i; }
        else if (a == "--xgrid")       { xGrid = (Size)atoi(val); ++i; }
        else if (a == "--ygrid")       { yGrid = (Size)atoi(val); ++i; }
        else if (a == "--tgrid")       { tGrid = (Size)atoi(val); ++i; }
        else if (a == "--expiry-days") { expiryDays = (Integer)atoi(val); ++i; }
    }
    if (expiryDays < 0) expiryDays = (Integer)std::floor(T * 365.0 + 0.5);
    Real T_eff = expiryDays / 365.0;

    Option::Type otype = (cp == "call") ? Option::Call : Option::Put;

    DayCounter dc = Actual365Fixed();
    Calendar cal = NullCalendar();
    Date today(15, May, 2025);
    Settings::instance().evaluationDate() = today;

    auto spot1 = ext::make_shared<SimpleQuote>(S1);
    auto spot2 = ext::make_shared<SimpleQuote>(S2);
    auto rTS   = ext::make_shared<FlatForward>(today, r, dc);
    auto qTS1  = ext::make_shared<FlatForward>(today, q1, dc);
    auto qTS2  = ext::make_shared<FlatForward>(today, q2, dc);
    auto vTS1  = ext::make_shared<BlackConstantVol>(today, cal, v1, dc);
    auto vTS2  = ext::make_shared<BlackConstantVol>(today, cal, v2, dc);

    auto p1 = ext::make_shared<BlackScholesMertonProcess>(
        Handle<Quote>(spot1), Handle<YieldTermStructure>(qTS1),
        Handle<YieldTermStructure>(rTS), Handle<BlackVolTermStructure>(vTS1));
    auto p2 = ext::make_shared<BlackScholesMertonProcess>(
        Handle<Quote>(spot2), Handle<YieldTermStructure>(qTS2),
        Handle<YieldTermStructure>(rTS), Handle<BlackVolTermStructure>(vTS2));

    Date maturity = today + Period(expiryDays, Days);
    auto exercise = ext::make_shared<EuropeanExercise>(maturity);
    auto vanilla  = ext::make_shared<PlainVanillaPayoff>(otype, X);

    ext::shared_ptr<BasketPayoff> payoff;
    if      (kind == "min") payoff = ext::make_shared<MinBasketPayoff>(vanilla);
    else if (kind == "max") payoff = ext::make_shared<MaxBasketPayoff>(vanilla);
    else { fprintf(stderr, "basket_ql: --kind must be min or max\n"); return 2; }

    BasketOption option(payoff, exercise);

    if (engine == "analytic") {
        option.setPricingEngine(ext::make_shared<StulzEngine>(p1, p2, rho));
    } else if (engine == "mc") {
        std::vector<ext::shared_ptr<StochasticProcess1D> > procs = { p1, p2 };
        Matrix corr(2, 2, rho);
        for (Integer j = 0; j < 2; ++j) corr[j][j] = 1.0;
        auto process = ext::make_shared<StochasticProcessArray>(procs, corr);
        // European under GBM: one step is exact, so steps do not bias the price.
        option.setPricingEngine(
            MakeMCEuropeanBasketEngine<PseudoRandom, Statistics>(process)
                .withSteps(1)
                .withSamples(samples)
                .withSeed(seed));
    } else if (engine == "fd") {
        option.setPricingEngine(ext::make_shared<Fd2dBlackScholesVanillaEngine>(
            p1, p2, rho, xGrid, yGrid, tGrid));
    } else {
        fprintf(stderr, "basket_ql: --engine must be analytic, mc or fd\n");
        return 2;
    }

    Real price = option.NPV();

    // errorEstimate() is only populated by the MC engine; the others throw.
    double err = -1.0;
    if (engine == "mc") {
        try { err = option.errorEstimate(); } catch (...) { err = -1.0; }
    }

    printf("{\"price\": %.10f, \"kind\": \"%s\", \"cp\": \"%s\", \"engine\": \"%s\", "
           "\"expiry_days\": %ld, \"T_eff\": %.12f, \"error_estimate\": ",
           price, kind.c_str(), cp.c_str(), engine.c_str(), (long)expiryDays, T_eff);
    if (err >= 0.0) printf("%.10f}\n", err); else printf("null}\n");
    return 0;
}
