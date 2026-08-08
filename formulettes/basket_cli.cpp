// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
//
// basket_cli — emit closed-form two-asset min/max ("worst-of" / "best-of")
// option prices as JSON, so the example comparison harness can check them
// against QuantLib's Stulz analytic, Monte-Carlo and 2-D PDE engines.
//
// Usage:
//   basket_cli --kind min|max --cp call|put \
//              --S1 100 --S2 105 --X 98 --T 0.5 --r 0.05 \
//              --b1 -0.01 --b2 -0.04 --v1 0.11 --v2 0.16 --rho 0.63
//
//   --kind min : payoff max(min(S1,S2) - X, 0)  [call] / max(X - min(S1,S2), 0) [put]
//   --kind max : payoff max(max(S1,S2) - X, 0)  [call] / max(X - max(S1,S2), 0) [put]
//   --b1 --b2  : cost of carry (Haug convention, b = r - q). QuantLib callers
//                must pass q_i = r - b_i.
//
// Output (stdout): {"price": <double>, "kind": "...", "cp": "..."}
//
// NOTE: Stulz (1982) via GenzBivariate. Accurate across the full correlation
// range since the 2026-08-08 GenzBivariate fixes; before those, |rho| >= 0.75
// produced NaN on some builds.

#include "BasketAnalytics.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>

int main(int argc, char** argv) {
    std::string kind = "min", cp = "call";
    double S1 = 100, S2 = 105, X = 98, T = 0.5, r = 0.05;
    double b1 = -0.01, b2 = -0.04, v1 = 0.11, v2 = 0.16, rho = 0.63;
    for (int i = 1; i < argc - 1; ++i) {
        std::string a = argv[i];
        const char* val = argv[i + 1];
        if      (a == "--kind") { kind = val; ++i; }
        else if (a == "--cp")   { cp = val; ++i; }
        else if (a == "--S1")   { S1 = atof(val); ++i; }
        else if (a == "--S2")   { S2 = atof(val); ++i; }
        else if (a == "--X")    { X = atof(val); ++i; }
        else if (a == "--T")    { T = atof(val); ++i; }
        else if (a == "--r")    { r = atof(val); ++i; }
        else if (a == "--b1")   { b1 = atof(val); ++i; }
        else if (a == "--b2")   { b2 = atof(val); ++i; }
        else if (a == "--v1")   { v1 = atof(val); ++i; }
        else if (a == "--v2")   { v2 = atof(val); ++i; }
        else if (a == "--rho")  { rho = atof(val); ++i; }
    }
    using namespace Sibelius;
    double price = 0.0;
    if      (kind == "min" && cp == "call") price = MinimumCall(S1, S2, X, r, b1, b2, v1, v2, rho, T);
    else if (kind == "min" && cp == "put")  price = MinimumPut (S1, S2, X, r, b1, b2, v1, v2, rho, T);
    else if (kind == "max" && cp == "call") price = MaximumCall(S1, S2, X, r, b1, b2, v1, v2, rho, T);
    else if (kind == "max" && cp == "put")  price = MaximumPut (S1, S2, X, r, b1, b2, v1, v2, rho, T);
    else {
        fprintf(stderr, "basket_cli: bad --kind/--cp combination\n");
        return 2;
    }
    printf("{\"price\": %.10f, \"kind\": \"%s\", \"cp\": \"%s\"}\n",
           price, kind.c_str(), cp.c_str());
    return 0;
}
