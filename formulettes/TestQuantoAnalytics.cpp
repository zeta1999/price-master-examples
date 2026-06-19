// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#include "TestQuantoAnalytics.h"
#include "QuantoAnalytics.h"

namespace TestQuantoAnalytics {
	void link() {}
}

SIBELIUSTEST(QuantoAnalytics01) {
    // p 228
    // Sstar = 100
    // X = 160
    // T = 0.5
    // E = 1.5
    // r = 0.08
    // q = 0.05
    // sigmaSstar = 0.2
    // sigmaE = 0.12
    // rhoESstar = 0.45

    // c => 8.3056 
    double c = Sibelius::CurrencyTranslatedOptionValueInDomesticCurrency(
        true, // isCall
        160, // X
        0.05, // q
        0.08, // r
        1.5, // E
        100, // Sstar
        0.5, // T
        0.2, // sigmaSstar
        0.12, // sigmaE
        0.45 // rhoESstar
    );

    Sibelius::Log("call value", c);
    SibeliusAssert(std::abs(c - 8.3056) < 1e-4);
}

SIBELIUSTEST(QuantoAnalytics02) {
    // stock index @ 100
    // strike @ 105
    // pE = 1.5
    // domestic r = 8%
    // foreign IR = 5%
    // div yield 4%
    // index vol 20%
    // fx vol 10
    // rho = 0.3
    // Sstar = 100
    // Xstar = 105
    // T = 0.5
    // Ep = 1.5
    // r = 0.08
    // rf = 0.05
    // q = 0.04
    // sigmaSstar = 0.2
    // sigmaE = 0.1
    // rho = 0.3

    double c = Sibelius::Quanto(
        true, // isCall
        1.5,  // pE
        100,  // S
        105,  // X
        0.5,  // T
        0.08, // r
        0.05, // rf
        0.04, // q
        0.20, // vS
        0.10, // vE
        0.3 // rho
    );

    Sibelius::Log("c= ", c);
    SibeliusAssert(std::abs(c - 5.3280) < 1e-4);
}
