// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
//
// asian_ql — price Asian average-rate options with QuantLib and print the price
// as JSON, mirroring formulettes/asian_cli so the comparison harness can check
// that QuantLib, the formulettes analytics, and the Sibelius MC engine agree.
//
// Usage (same flags as asian_cli, plus --q dividend yield and MC controls):
//   asian_ql --type geo|arith --avg cont|disc --cp call|put \
//            --S 100 --K 100 --T 1 --r 0.05 --q 0.0 --v 0.20 \
//            [--n 252] [--engine analytic|mc] [--samples 200000] [--seed 42]
//
// Conventions matched to the references:
//   b (cost of carry) = r - q.  formulettes/Sibelius use b directly; pass q=r-b.
//   Discrete fixings land on dates today + round(i*T*365/n) days, i=1..n, so the
//   maturity (i=n) is exactly T years under Actual365Fixed.

#include <ql/quantlib.hpp>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>

using namespace QuantLib;

int main(int argc, char** argv) {
    std::string type = "geo", avg = "cont", cp = "call", engine = "analytic";
    Real S = 100, K = 100, T = 1.0, r = 0.05, q = 0.0, v = 0.20;
    Size n = 252, samples = 200000;
    BigNatural seed = 42;
    for (int i = 1; i < argc - 1; ++i) {
        std::string a = argv[i]; const char* val = argv[i + 1];
        if      (a == "--type")    { type = val; ++i; }
        else if (a == "--avg")     { avg = val; ++i; }
        else if (a == "--cp")      { cp = val; ++i; }
        else if (a == "--engine")  { engine = val; ++i; }
        else if (a == "--S")       { S = atof(val); ++i; }
        else if (a == "--K")       { K = atof(val); ++i; }
        else if (a == "--T")       { T = atof(val); ++i; }
        else if (a == "--r")       { r = atof(val); ++i; }
        else if (a == "--q")       { q = atof(val); ++i; }
        else if (a == "--v")       { v = atof(val); ++i; }
        else if (a == "--n")       { n = (Size)atoi(val); ++i; }
        else if (a == "--samples") { samples = (Size)atoi(val); ++i; }
        else if (a == "--seed")    { seed = (BigNatural)atoi(val); ++i; }
    }
    Option::Type otype = (cp == "call") ? Option::Call : Option::Put;
    Average::Type avgType = (type == "geo") ? Average::Geometric : Average::Arithmetic;

    DayCounter dc = Actual365Fixed();
    Calendar cal = NullCalendar();
    Date today(15, May, 2025);
    Settings::instance().evaluationDate() = today;

    auto spot  = ext::make_shared<SimpleQuote>(S);
    auto qTS   = ext::make_shared<FlatForward>(today, q, dc);
    auto rTS   = ext::make_shared<FlatForward>(today, r, dc);
    auto volTS = ext::make_shared<BlackConstantVol>(today, cal, v, dc);
    auto process = ext::make_shared<BlackScholesMertonProcess>(
        Handle<Quote>(spot), Handle<YieldTermStructure>(qTS),
        Handle<YieldTermStructure>(rTS), Handle<BlackVolTermStructure>(volTS));

    auto payoff = ext::make_shared<PlainVanillaPayoff>(otype, K);
    Date maturity = today + Period((Integer)std::lround(T * 365.0), Days);
    auto exercise = ext::make_shared<EuropeanExercise>(maturity);

    Real price = 0.0;
    if (avg == "cont") {
        ContinuousAveragingAsianOption option(avgType, payoff, exercise);
        if (avgType == Average::Geometric) {
            option.setPricingEngine(
                ext::make_shared<AnalyticContinuousGeometricAveragePriceAsianEngine>(process));
        } else {
            fprintf(stderr, "asian_ql: continuous arithmetic has no analytic engine; use --avg disc\n");
            return 2;
        }
        price = option.NPV();
    } else { // discrete
        std::vector<Date> fixingDates;
        for (Size i = 1; i <= n; ++i)
            fixingDates.push_back(today + Period((Integer)std::lround(double(i) * T * 365.0 / double(n)), Days));
        Real runningAccum = (avgType == Average::Geometric) ? 1.0 : 0.0;
        Size pastFixings = 0;
        DiscreteAveragingAsianOption option(avgType, runningAccum, pastFixings,
                                            fixingDates, payoff, exercise);
        if (avgType == Average::Geometric) {
            option.setPricingEngine(
                ext::make_shared<AnalyticDiscreteGeometricAveragePriceAsianEngine>(process));
        } else if (engine == "mc") {
            option.setPricingEngine(
                MakeMCDiscreteArithmeticAPEngine<LowDiscrepancy>(process)
                    .withSamples(samples)
                    .withControlVariate(true)
                    .withSeed(seed));
        } else { // analytic arithmetic = Turnbull-Wakeman moment match
            option.setPricingEngine(ext::make_shared<TurnbullWakemanAsianEngine>(process));
        }
        price = option.NPV();
    }

    printf("{\"price\": %.10f, \"type\": \"%s\", \"avg\": \"%s\", \"cp\": \"%s\", \"engine\": \"%s\"}\n",
           price, type.c_str(), avg.c_str(), cp.c_str(),
           (avg == "disc" && type == "arith") ? engine.c_str() : "analytic");
    return 0;
}
