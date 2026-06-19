// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#include "TestNormal.h"
#include "TestSibelius.h"
#include "Normal.h"

namespace TestNormal {
    void link();
}

SIBELIUSTEST(TestNormal01) {
    Sibelius::Log("test normal 01");

    double density = Sibelius::normalCDF(0.0);
    double inv = Sibelius::normalInverse(0.5);
    double inv2 = Sibelius::normalInverse(1e-7);


    Sibelius::Log(">>", density, inv, inv2);

}

