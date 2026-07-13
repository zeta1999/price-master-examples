// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
//
// barrier_cli — emit closed-form barrier-option prices as JSON, so the example
// comparison harness can cross-check the quantum / Monte-Carlo prices against
// these analytics. Continuous = Reiner–Rubinstein; discrete = the same with the
// Broadie–Glasserman–Kou continuity correction (--n monitoring dates).
//
// Usage:
//   barrier_cli --bt uoc|uic|doc|dic|uop|uip|dop|dip \
//               --S 100 --X 100 --H 130 --K 0 --T 1 --r 0.05 --b 0.05 --v 0.20 \
//               [--avg cont|disc] [--n 52]
//
//   --bt   : barrier type (u/d = up/down, o/i = out/in, c/p = call/put)
//   --H    : barrier level
//   --K    : rebate (default 0)
//   --b    : cost of carry (= r − q); use b = r for q = 0
//   --avg  : cont = continuously monitored, disc = m discrete monitoring dates
//   --n    : number of monitoring dates for --avg disc (default 52)
//
// Output (stdout): {"price": <double>, "bt": "...", "avg": "...", "n": <int>}

#include "BarrierAnalytics.h"
#include <cstdio>
#include <cstdlib>
#include <string>

static Sibelius::BarrierType parseBt(const std::string& s) {
    using namespace Sibelius;
    if (s == "doc") return DOC;
    if (s == "uoc") return UOC;
    if (s == "dop") return DOP;
    if (s == "uop") return UOP;
    if (s == "dic") return DIC;
    if (s == "uic") return UIC;
    if (s == "dip") return DIP;
    if (s == "uip") return UIP;
    fprintf(stderr, "barrier_cli: bad --bt '%s'\n", s.c_str());
    exit(2);
}

int main(int argc, char** argv) {
    std::string bt = "uoc", avg = "cont";
    double S = 100, X = 100, H = 130, K = 0, T = 1.0, r = 0.05, b = 0.05, v = 0.20;
    int n = 52;
    for (int i = 1; i < argc - 1; ++i) {
        std::string a = argv[i];
        const char* val = argv[i + 1];
        if      (a == "--bt")  { bt = val; ++i; }
        else if (a == "--avg") { avg = val; ++i; }
        else if (a == "--S")   { S = atof(val); ++i; }
        else if (a == "--X")   { X = atof(val); ++i; }
        else if (a == "--H")   { H = atof(val); ++i; }
        else if (a == "--K")   { K = atof(val); ++i; }
        else if (a == "--T")   { T = atof(val); ++i; }
        else if (a == "--r")   { r = atof(val); ++i; }
        else if (a == "--b")   { b = atof(val); ++i; }
        else if (a == "--v")   { v = atof(val); ++i; }
        else if (a == "--n")   { n = atoi(val); ++i; }
    }
    Sibelius::BarrierType t = parseBt(bt);
    double price = (avg == "disc")
        ? Sibelius::BarrierOptionDiscrete(t, S, X, H, K, b, r, T, v, n)
        : Sibelius::BarrierOption(t, S, X, H, K, b, r, T, v);
    printf("{\"price\": %.10f, \"bt\": \"%s\", \"avg\": \"%s\", \"n\": %d}\n",
           price, bt.c_str(), avg.c_str(), (avg == "disc") ? n : 0);
    return 0;
}
