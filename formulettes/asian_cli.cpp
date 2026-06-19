// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
//
// asian_cli — emit closed-form / approximate Asian average-rate option prices as
// JSON, so the example comparison harness can check the Sibelius Monte-Carlo and
// QuantLib prices against these analytics.
//
// Usage:
//   asian_cli --type geo|arith --avg cont|disc --cp call|put \
//             --S 100 --K 100 --T 1 --r 0.05 --b 0.05 --v 0.20 [--n 12]
//
//   --type geo   : geometric average  (EXACT)
//   --type arith : arithmetic average (Turnbull-Wakeman / Levy moment match)
//   --avg cont   : continuous averaging over [0,T]
//   --avg disc   : discrete averaging with n equally-spaced fixings t_i=T*i/n
//   --n          : number of fixings for --avg disc (default 12)
//
// Output (stdout): {"price": <double>, "type": "...", "avg": "...", "cp": "..."}

#include "AsianAnalytics.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>

int main(int argc, char** argv) {
    std::string type = "geo", avg = "cont", cp = "call";
    double S = 100, K = 100, T = 1.0, r = 0.05, b = 0.05, v = 0.20;
    int n = 12;
    for (int i = 1; i < argc - 1; ++i) {
        std::string a = argv[i];
        const char* val = argv[i + 1];
        if      (a == "--type") { type = val; ++i; }
        else if (a == "--avg")  { avg = val; ++i; }
        else if (a == "--cp")   { cp = val; ++i; }
        else if (a == "--S")    { S = atof(val); ++i; }
        else if (a == "--K")    { K = atof(val); ++i; }
        else if (a == "--T")    { T = atof(val); ++i; }
        else if (a == "--r")    { r = atof(val); ++i; }
        else if (a == "--b")    { b = atof(val); ++i; }
        else if (a == "--v")    { v = atof(val); ++i; }
        else if (a == "--n")    { n = atoi(val); ++i; }
    }
    bool isCall = (cp == "call");
    double price = 0.0;
    using namespace Sibelius;
    if (type == "geo" && avg == "cont")
        price = GeometricAsianContinuous(isCall, S, K, T, r, b, v);
    else if (type == "geo" && avg == "disc")
        price = GeometricAsianDiscrete(isCall, S, K, T, r, b, v, EquallySpacedFixings(n, T));
    else if (type == "arith" && avg == "cont")
        price = ArithmeticAsianTurnbullWakeman(isCall, S, K, T, r, b, v);
    else if (type == "arith" && avg == "disc")
        price = ArithmeticAsianTurnbullWakemanDiscrete(isCall, S, K, T, r, b, v, EquallySpacedFixings(n, T));
    else {
        fprintf(stderr, "asian_cli: bad --type/--avg combination\n");
        return 2;
    }
    printf("{\"price\": %.10f, \"type\": \"%s\", \"avg\": \"%s\", \"cp\": \"%s\"}\n",
           price, type.c_str(), avg.c_str(), cp.c_str());
    return 0;
}
