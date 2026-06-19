// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#include "TestSpline.h"
#include "TestSibelius.h"
#include "Spline.h"

namespace TestSpline {
    void link() {}
}

SIBELIUSTEST(TestSpline01) {
    float x[] { 1,2,3,4,5,6,7,8,9};
    float y[] { 2,3,4,5,4,6,7,3,7};
    int n = 9;
    float yp1 = 0;
    float ypn = 0;
    float y2[] = { 0,0,0,0,0,0,0,0,0 };
    Sibelius::spline(x, y, n, yp1, ypn, y2);

    float y10 = 0;
    Sibelius::splint(x,y,y2, n, 1.0, &y10);
    Sibelius::Log("splint", y10);
    float y20 = 0;
    Sibelius::splint(x,y,y2, n, 2.0, &y20);
    Sibelius::Log("splint", y20);
    float y90 = 0;
    Sibelius::splint(x,y,y2, n, 9.0, &y90);
    Sibelius::Log("splint", y90); 

    SibeliusAssert(std::abs(y10 - 2.0) < 1e-12);
    SibeliusAssert(std::abs(y20 - 3.0) < 1e-12);
    SibeliusAssert(std::abs(y90 - 7.0) < 1e-12);               
}
