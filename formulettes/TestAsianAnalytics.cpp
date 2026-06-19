// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#include "TestSibelius.h"
#include "TestAsianAnalytics.h"
#include "AsianAnalytics.h"

using namespace Sibelius;

namespace TestAsianAnalytics {
    void link() {}
}

// Continuous geometric average-rate option: EXACT closed form.
// Published benchmark (Haug 2007, "The Complete Guide to Option Pricing
// Formulas", pp.96-97; also QuantLib's AnalyticContinuousGeometricAveragePrice
// test): S=80, X=85, T=0.25, r=0.05, b=0.08, v=0.20 -> geometric PUT = 4.6922.
SIBELIUSTEST(AsianGeometricContinuous01) {
    double put = GeometricAsianContinuous(false, 80, 85, 0.25, 0.05, 0.08, 0.20);
    Sibelius::Log("geo cont put", put);
    SibeliusAssert(std::abs(put - 4.6922) < 1e-4);

    // Independent erf-based reference (math.erf), same scenario, call side.
    double call = GeometricAsianContinuous(true, 80, 85, 0.25, 0.05, 0.08, 0.20);
    Sibelius::Log("geo cont call", call);
    SibeliusAssert(std::abs(call - 0.4818855546) < 1e-6);

    // Generalized put-call parity for geometric average-rate options:
    //   call - put = e^{-rT} (F_G - X), with F_G = S e^{bA T}, bA = 1/2(b - v^2/6).
    double S = 80, X = 85, T = 0.25, r = 0.05, b = 0.08, v = 0.20;
    double bA = 0.5 * (b - v * v / 6.0);
    double parity = std::exp(-r * T) * (S * std::exp(bA * T) - X);
    SibeliusAssert(std::abs((call - put) - parity) < 1e-10);
}

// Discrete geometric average: EXACT. Reference values from an independent
// math.erf implementation; 12 monthly fixings over 1y, paid at T=1.
SIBELIUSTEST(AsianGeometricDiscrete01) {
    auto t12 = EquallySpacedFixings(12, 1.0);
    double call = GeometricAsianDiscrete(true, 100, 100, 1.0, 0.05, 0.05, 0.20, t12);
    double put  = GeometricAsianDiscrete(false, 100, 100, 1.0, 0.05, 0.05, 0.20, t12);
    Sibelius::Log("geo disc 12mo call/put", call, put);
    SibeliusAssert(std::abs(call - 5.9402002216) < 1e-6);
    SibeliusAssert(std::abs(put  - 3.6517341759) < 1e-6);

    // Convergence: as the number of fixings -> infinity the discrete geometric
    // price converges to the continuous closed form.
    auto tFine = EquallySpacedFixings(4000, 1.0);
    double discFine = GeometricAsianDiscrete(true, 100, 100, 1.0, 0.05, 0.05, 0.20, tFine);
    double cont     = GeometricAsianContinuous(true, 100, 100, 1.0, 0.05, 0.05, 0.20);
    Sibelius::Log("geo disc(fine) vs cont", discFine, cont);
    SibeliusAssert(std::abs(discFine - cont) < 5e-3);
}

// Arithmetic average (Turnbull-Wakeman / Levy two-moment match).
SIBELIUSTEST(AsianArithmeticTurnbullWakeman01) {
    // Continuous arithmetic, independent erf reference.
    double call = ArithmeticAsianTurnbullWakeman(true, 100, 100, 1.0, 0.05, 0.05, 0.20);
    double put  = ArithmeticAsianTurnbullWakeman(false, 100, 100, 1.0, 0.05, 0.05, 0.20);
    Sibelius::Log("arith TW cont call/put", call, put);
    SibeliusAssert(std::abs(call - 5.7828383380) < 1e-6);
    SibeliusAssert(std::abs(put  - 3.3646297895) < 1e-6);

    // Arithmetic average >= geometric average (AM-GM): the arithmetic call must
    // be worth at least the geometric call under identical parameters.
    double geo = GeometricAsianContinuous(true, 100, 100, 1.0, 0.05, 0.05, 0.20);
    SibeliusAssert(call > geo);

    // Discrete arithmetic, 12 monthly fixings, independent erf reference.
    auto t12 = EquallySpacedFixings(12, 1.0);
    double dcall = ArithmeticAsianTurnbullWakemanDiscrete(true, 100, 100, 1.0, 0.05, 0.05, 0.20, t12);
    double dput  = ArithmeticAsianTurnbullWakemanDiscrete(false, 100, 100, 1.0, 0.05, 0.05, 0.20, t12);
    Sibelius::Log("arith TW disc 12mo call/put", dcall, dput);
    SibeliusAssert(std::abs(dcall - 6.1741711490) < 1e-6);
    SibeliusAssert(std::abs(dput  - 3.5526107507) < 1e-6);
}

// b=0 edge case must not blow up (removable singularity handled via fallback).
SIBELIUSTEST(AsianArithmeticZeroCarry01) {
    double call = ArithmeticAsianTurnbullWakeman(true, 100, 100, 1.0, 0.05, 0.0, 0.20);
    Sibelius::Log("arith TW b=0 call", call);
    SibeliusAssert(std::isfinite(call) && call > 0.0);
}
