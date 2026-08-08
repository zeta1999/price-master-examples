// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#include "TestSibelius.h"
#include "TestBasketAnalytics.h"
#include "BasketAnalytics.h"

using namespace Sibelius;

namespace TestBasketAnalytics {
    void link() {}
}

namespace {
    double bivariate_test[28][4] = {
        // a b rho value
        {0, 0,  0,   0.2500000000},
        {0, 0, -0.5, 0.1666666667},
        {0, 0,  0.5, 0.3333333333},
        {0, -0.5, 0,    0.1542687694},
        {0, -0.5, -0.5, 0.0816597607},
        {0, -0.5, 0.5,  0.2268777781},
        {0, 0.5,    0,  0.3457312306},
        {0, 0.5,  -0.5, 0.2731222219},
        {0, 0.5,  0.5,  0.4183402393},
        {-0.5, 0, 0,    0.1542687694},
        {-0.5,0,-0.5,   0.0816597607},
        {-0.5,0, 0.5,   0.2268777781},
        {-0.5,-0.5,0,       0.0951954128},
        {-0.5,-0.5,-0.5,    0.0362981865},
        {-0.5,-0.5,0.5,     0.1633195213},
        {-0.5,0.5,0,        0.2133421259},
        {-0.5,0.5,-0.5,     0.1452180174},
        {-0.5,0.5,0.5,      0.2722393522},
        {0.5,0,0,           0.3457312306},
        {0.5,0,-0.5,        0.2731222219},
        {0.5,0,0.5,         0.4183402393},
        {0.5,-0.5,0,        0.2133421259},
        {0.5,-0.5,-0.5,     0.1452180174},
        {0.5,-0.5,0.5,      0.2722393522},
        {0.5,0.5,0,         0.4781203354},
        {0.5,0.5,-0.5,              0.4192231090},
        {0, -0.9999999, -0.9999999, 0.0000000000},
        {0.00001, -0.9999999, -0.9999999, 0.0000000000}
    };
}

SIBELIUSTEST(TestBasketAnalytics01) {
    for (int i=0; i<28; ++i) {
        double a = bivariate_test[i][0];
        double b = bivariate_test[i][1];
        double rho = bivariate_test[i][2];
        double th = bivariate_test[i][3];

        double r = GenzBivariate(a,b,rho);
        Sibelius::Log(i, "a=", a, "b=", b, "rho=", rho);
        Sibelius::Log("th=", th, " r=", r, " diff * 1e4", (r-th)*10000.0);
        SibeliusAssert(std::abs(r-th) < 1e-8);
    }
}

namespace {
    double X[12] = { 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0, 2.0, 3.0 };
    double pr_025_m05[12] = {
        1.2582,
        1.1599,
        1.0616,
        0.9634,
        0.8651,
        0.7671,
        0.6699,
        0.5748,
        0.4840,
        0.3997,
        0.0266,
        0.0010
    };
    double pr_025_0[12] = {
        1.2380,
        1.1397,
        1.0415,
        0.9432,
        0.8449,
        0.7467,
        0.6487,
        0.5517,
        0.4574,
        0.3686,
        0.0107,
        0.0001
    };
    double pr_025_05[12] = {
        1.2181,
        1.1198,
        1.0216,
        0.9233,
        0.8250,
        0.7268,
        0.6285,
        0.5303,
        0.4329,
        0.3382,
        0.0013,
        0.0000
    };
    double pr_050_m05[12] = {
        1.3188,
        1.2222,
        1.1257,
        1.0292,
        0.9332,
        0.8386,
        0.7466,
        0.6588,
        0.5764,
        0.5005,
        0.0965,
        0.0170
    };
    double pr_050_0[12] = {
        1.2769,
        1.1804,
        1.0838,
        0.9873,
        0.8908,
        0.7949,
        0.7004,
        0.6089,
        0.5221,
        0.4417,
        0.0509,
        0.0044
    };
    double pr_050_05[12] = {
        1.2363,
        1.1398,
        1.0432,
        0.9467,
        0.8501,
        0.7536,
        0.6573,
        0.5619,
        0.4691,
        0.3814,
        0.0132,
        0.0002
    };
}

// not working
SIBELIUSTEST(TestBasketAnalytics02) {
    // Haug p.204
    double S1 = 130;
    double S2 = 100;
    double r = 0.07;
    double b1 = 0.05;
    double b2 = 0.03;
    double sigma1 = 0.3;
    double sigma2 = 0.4;

    for (int i=0; i<12; ++i) { // 12
        double x = X[i];
        {
            double T = 0.25;
            double rho = -0.5;
            double th = pr_025_m05[i];
            double real = RelativeOutperformanceOption(true, S1, S2,x, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(i, T, rho, x, "th = ", th, real, " diff = ", real - th);
            SibeliusAssert(std::abs(real-th) < 1e-4);
        }
        {
            double T = 0.25;
            double rho = 0;
            double th = pr_025_0[i];
            double real = RelativeOutperformanceOption(true, S1, S2,x, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(i, T, rho, x, "th = ", th, real, " diff = ", real - th);
            SibeliusAssert(std::abs(real-th) < 1e-4);
        }
        {
            double T = 0.25;
            double rho = 0.5;
            double th = pr_025_05[i];
            double real = RelativeOutperformanceOption(true, S1, S2,x, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(i, T, rho, x, "th = ", th, real, " diff = ", real - th);
            SibeliusAssert(std::abs(real-th) < 1e-4);
        }
        {
            double T = 0.5;
            double rho = -0.5;
            double th = pr_050_m05[i];
            double real = RelativeOutperformanceOption(true, S1, S2,x, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(i, T, rho, x, "th = ", th, real, " diff = ", real - th);
            SibeliusAssert(std::abs(real-th) < 1e-4);
        }
        {
            double T = 0.5;
            double rho = 0;
            double th = pr_050_0[i];
            double real = RelativeOutperformanceOption(true, S1, S2,x, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(i, T, rho, x, "th = ", th, real, " diff = ", real - th);
            SibeliusAssert(std::abs(real-th) < 1e-4);
        }
        {
            double T = 0.5;
            double rho = 0.5;
            double th = pr_050_05[i];
            double real = RelativeOutperformanceOption(true, S1, S2,x, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(i, T, rho, x, "th = ", th, real, " diff = ", real - th);
            SibeliusAssert(std::abs(real-th) < 1e-4);
        }        
    }
}

namespace {
    double po[3][8] = {
        // s1 s2, p@rho=-0.5/T=0.1, rho=0, rho=0.5 ; p@rho=-.5/T=0.5, rho=0, rho=0.5
        {0.2, 0.3, 0.0028, 0.4289, 3.2956, 32.6132, 154.3380, 319.7141 },
        {0.3, 0.3, 0.0267, 2.4026, 13.2618, 56.7733, 266.1594, 531.7894 },
        {0.4, 0.3, 0.3535, 9.3273, 35.4908, 118.1504, 425.9402, 787.9742 }
    };
}

SIBELIUSTEST(TestBasketAnalytics03) {
    double S1 = 100;
    double S2 = 105;
    double X = 15000;
    double r = 0.07;
    double b1 = 0.02;
    double b2 = 0.05;
    for (int i=0; i<3;++i) {
        double s1 = po[i][0];
        double s2 = po[i][1];
        {
            double T = 0.1;
            {
                double rho = -0.5;
                double th = po[i][2];
                double real = ProductOption(true, S1, S2, X, r, b1, b2, s1, s2, rho, T);
                Sibelius::Log(s1, s2, rho, th, real, real - th);
                SibeliusAssert(std::abs(real-th) < 1e-4);
            }
            {
                double rho = 0.0;
                double th = po[i][3];
                double real = ProductOption(true, S1, S2, X, r, b1, b2, s1, s2, rho, T);
                Sibelius::Log(s1, s2, rho, th, real, real - th);
                SibeliusAssert(std::abs(real-th) < 1e-4);
            }
            {
                double rho = 0.5;
                double th = po[i][4];
                double real = ProductOption(true, S1, S2, X, r, b1, b2, s1, s2, rho, T);
                Sibelius::Log(s1, s2, rho, th, real, real - th);
                SibeliusAssert(std::abs(real-th) < 1e-4);
            }
        }
        {
            double T = 0.5;
            {
                double rho = -0.5;
                double th = po[i][5];
                double real = ProductOption(true, S1, S2, X, r, b1, b2, s1, s2, rho, T);
                Sibelius::Log(s1, s2, rho, th, real, real - th);
                SibeliusAssert(std::abs(real-th) < 1e-4);
            }
            {
                double rho = 0;
                double th = po[i][6];
                double real = ProductOption(true, S1, S2, X, r, b1, b2, s1, s2, rho, T);
                Sibelius::Log(s1, s2, rho, th, real, real - th);
                SibeliusAssert(std::abs(real-th) < 1e-4);
            }
            {
                double rho = 0.5;
                double th = po[i][7];
                double real = ProductOption(true, S1, S2, X, r, b1, b2, s1, s2, rho, T);
                Sibelius::Log(s1, s2, rho, th, real, real - th);
                SibeliusAssert(std::abs(real-th) < 1e-4);
            }
        }
    }
}


namespace {
    double ma[3][7] = {
        // sigma2, T=0.1, rho=-0.5, rho=0, rho=0.5 ; T=0.5, rho=-0.5, rho=0, rho=0.5
        { 0.15, 2.1251, 2.0446, 1.9736, 2.7619, 2.4793, 2.1378},
        { 0.20, 2.1986, 2.0913, 1.9891, 2.9881, 2.6496, 2.2306},
        { 0.25, 2.2827, 2.1520, 2.0189, 3.2272, 2.8472, 2.3736}
    };
}

SIBELIUSTEST(TestBasketAnalytics04) {
    double S1 = 22;
    double S2 = 20;
    double Q1 = 1;
    double Q2 = 1;
    double r = 0.1;
    double b1 = 0.04;
    double b2 = 0.06;
    double sigma1 = 0.2;

    for (int i=0; i<3; ++i) {
        double sigma2 = ma[i][0];
        {
            double T = 0.1;
            {
                double rho = -0.5;
                double th = ma[i][1];
                double real = MargrabeExchange(S1,S2,Q1,Q2,r,b1,b2,sigma1,sigma2, rho, T);
                Sibelius::Log(sigma2, rho, T, th, real, real-th);
                SibeliusAssert(std::abs(real-th) < 1e-4);
            }
            {
                double rho = 0;
                double th = ma[i][2];
                double real = MargrabeExchange(S1,S2,Q1,Q2,r,b1,b2,sigma1,sigma2, rho, T);
                Sibelius::Log(sigma2, rho, T, th, real, real-th);
                SibeliusAssert(std::abs(real-th) < 1e-4);
            }
            {
                double rho = 0.5;
                double th = ma[i][3];
                double real = MargrabeExchange(S1,S2,Q1,Q2,r,b1,b2,sigma1,sigma2, rho, T);
                Sibelius::Log(sigma2, rho, T, th, real, real-th);
                SibeliusAssert(std::abs(real-th) < 1e-4);
            }
        }
        {
            double T = 0.5;
            {
                double rho = -0.5;
                double th = ma[i][4];
                double real = MargrabeExchange(S1,S2,Q1,Q2,r,b1,b2,sigma1,sigma2, rho, T);
                Sibelius::Log(sigma2, rho, T, th, real, real-th);
                SibeliusAssert(std::abs(real-th) < 1e-4);
            }
            {
                double rho = 0;
                double th = ma[i][5];
                double real = MargrabeExchange(S1,S2,Q1,Q2,r,b1,b2,sigma1,sigma2, rho, T);
                Sibelius::Log(sigma2, rho, T, th, real, real-th);
                SibeliusAssert(std::abs(real-th) < 1e-4);
            }
            {
                double rho = 0.5;
                double th = ma[i][6];
                double real = MargrabeExchange(S1,S2,Q1,Q2,r,b1,b2,sigma1,sigma2, rho, T);
                Sibelius::Log(sigma2, rho, T, th, real, real-th);
                SibeliusAssert(std::abs(real-th) < 1e-4);
            }
        }
    }
}

SIBELIUSTEST(TestBasketAnalytics05) {
    double S1 = 100;
    double S2 = 105;
    double X = 98;
    double T = 0.5;
    double r = 0.05;
    double b1 = -0.01;
    double b2 = -0.04;
    double sigma1 = 0.11;
    double sigma2 = 0.16;
    double rho = 0.63;

    double cmax = MaximumCall(S1, S2, X, r, b1, b2, sigma1, sigma2, rho, T); 
    Sibelius::Log("cmax = ", cmax);
    SibeliusAssert(std::abs(8.0700 - cmax) < 1e-4);
    double pmax = MaximumPut(S1, S2, X, r, b1, b2, sigma1, sigma2, rho, T);
    SibeliusAssert(std::abs(1.2181 - pmax) < 1e-4);
    Sibelius::Log("pmax = ", pmax);
}

namespace {
    double cdo[3][5] {
        // X, H, rho: -0.5, 0, 0.5
        { 90, 95, 3.2941, 4.9485, 6.6592},
        {100, 95, 1.4173, 2.6150, 3.8906},
        {110, 95, 0.4737, 1.1482, 1.8949}
    };

    double cuo[3][5] {
        { 90, 105, 4.6670, 3.1827, 1.8356},
        {100, 105, 2.8198, 1.6819, 0.7367},
        {110, 105, 1.4585, 0.7385, 0.2263}
    };

    double pdo[3][5] {
        { 90, 95, 0.6184, 0.3498, 0.1141},
        {100, 95, 2.0075, 1.2821, 0.6114},
        {110, 95, 4.3298, 3.0813, 1.8816}
    };

    double puo[3][5] {
        { 90, 105, 0.0509, 0.2250, 0.4795},
        {100, 105, 0.3042, 0.8246, 1.4811},
        {110, 105, 1.0134, 1.9818, 3.0712}
    };
}

// GenzBivariate over the HIGH-|rho| range the table in TestBasketAnalytics01
// never reaches. Until 2026-08-08 three defects lived there, all invisible to
// the existing goldens because Haug's point is rho=0.63 and the 2-factor
// reference point is rho=0.6, both below the 0.75 branch cut:
//   * NG=3 indexed XX[10][3]/W[10][3] out of bounds (uninitialised stack),
//   * XX[9][2] had a misplaced decimal point,
//   * the |rho|>=0.925 branch multiplied by 2 where Genz divides.
// On an arm64 clang build the function returned NaN for EVERY |rho| >= 0.75,
// so MinimumCall(..., rho=0.8) was NaN. Reference values below are from
// independent Simpson quadrature of int phi(x) Phi((y-rho x)/sqrt(1-rho^2)) dx.
SIBELIUSTEST(TestBasketAnalytics01b) {
    struct { double x, y, rho, m; } t[] = {
        { 0.3, -0.4,  0.75, 0.3196398236866396},
        { 0.3, -0.4,  0.80, 0.3269264289957132},
        { 0.3, -0.4,  0.90, 0.3400007205347664},
        { 0.3, -0.4,  0.95, 0.3439798465965111},
        { 0.3, -0.4,  0.99, 0.3445782544410709},
        { 0.3, -0.4, -0.80, 0.0784921026819835},
        { 0.3, -0.4, -0.90, 0.0503209025247124},
        { 2.0,  0.7,  0.99, 0.7580363477765849},
        { 0.0,  0.0,  0.80, 0.3975836176504437},
        { 0.0,  0.0,  0.95, 0.4494586879478691},
    };
    for (auto& c : t) SibeliusAssert(std::abs(GenzBivariate(c.x, c.y, c.rho) - c.m) < 1e-9);
    // and the prices that depend on it must be finite and ordered at high rho
    for (double rho : {0.8, 0.9, 0.95}) {
        double cmin = MinimumCall(100, 100, 100, 0.02, 0.02, 0.02, 0.2, 0.2, rho, 1.0);
        double cmax = MaximumCall(100, 100, 100, 0.02, 0.02, 0.02, 0.2, 0.2, rho, 1.0);
        double c1 = BS(true, 100, 100, 1.0, 0.02, 0.02, 0.2);
        SibeliusAssert(std::isfinite(cmin) && std::isfinite(cmax));
        SibeliusAssert(cmin <= c1 + 1e-9 && c1 <= cmax + 1e-9);
        SibeliusAssert(std::abs((cmin + cmax) - 2.0 * c1) < 1e-9);
    }
}

// GRRR  only 2 figures are right ???  (refers to TestBasketAnalytics06 below)

// Min/max parity: pointwise, (max(S1,S2)-X)+ + (min(S1,S2)-X)+ = (S1-X)+ + (S2-X)+,
// so cmin + cmax = c(S1) + c(S2) for ANY parameters. This is the identity that
// would have caught the MinimumCall strike-term sign bug (fixed 2026-08-06:
// cmin at the ATM rho=0.6 point read 73.89 where the true worst-of is 4.8068).
// MinimumCall itself had no assertion until then — MaximumCall/Put had Haug's
// 8.0700/1.2181, the min pair had nothing.
SIBELIUSTEST(TestBasketAnalytics05b) {
    double grid_S1[3] = {90, 100, 110};
    double grid_rho[3] = {-0.5, 0, 0.63};
    for (double S1 : grid_S1) {
        for (double rho : grid_rho) {
            double S2 = 105, X = 98, T = 0.5, r = 0.05;
            double b1 = -0.01, b2 = -0.04, sigma1 = 0.11, sigma2 = 0.16;
            double cmax = MaximumCall(S1, S2, X, r, b1, b2, sigma1, sigma2, rho, T);
            double cmin = MinimumCall(S1, S2, X, r, b1, b2, sigma1, sigma2, rho, T);
            double c1 = BS(true, S1, X, T, r, b1, sigma1);
            double c2 = BS(true, S2, X, T, r, b2, sigma2);
            SibeliusAssert(std::abs((cmin + cmax) - (c1 + c2)) < 1e-9);
        }
    }
    // the 2-factor reference point, MC-banded there (4.806 +/- 0.009):
    double cmin = MinimumCall(100, 100, 100, 0.02, 0.02, 0.02, 0.2, 0.2, 0.6, 1.0);
    SibeliusAssert(std::abs(cmin - 4.806841665195) < 1e-9);
}

SIBELIUSTEST(TestBasketAnalytics06) {
    double S1 = 100;
    double S2 = 100;
    double T = 0.5;
    double sigma1 = 0.2;
    double sigma2 = 0.2;
    double r = 0.08;
    double b1 = 0.08;
    double b2 = 0.08;
    
    for (int i=0;i<3;++i) {
        double X = cdo[i][0];
        double H = cdo[i][1];
        {
            double rho = -0.5;
            double th = cdo[i][2];
            double real = TwoAssetBarrier(S1, S2, BarrierType::DOC, H, X, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(X, H, rho, "cdo", th, real, real-th);
        }
        {
            double rho = 0;
            double th = cdo[i][3];
            double real = TwoAssetBarrier(S1, S2, BarrierType::DOC, H, X, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(X, H, rho, "cdo", th, real, real-th);
        }
        {
            double rho = 0.5;
            double th = cdo[i][4];
            double real = TwoAssetBarrier(S1, S2, BarrierType::DOC, H, X, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(X, H, rho, "cdo", th, real, real-th);
        }
    }

    for (int i=0;i<3;++i) {
        double X = cuo[i][0];
        double H = cuo[i][1];
        {
            double rho = -0.5;
            double th = cuo[i][2];
            double real = TwoAssetBarrier(S1, S2, BarrierType::UOC, H, X, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(X, H, rho, "cuo", th, real, real-th);
        }
        {
            double rho = 0;
            double th = cuo[i][3];
            double real = TwoAssetBarrier(S1, S2, BarrierType::UOC, H, X, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(X, H, rho, "cuo", th, real, real-th);
        }
        {
            double rho = 0.5;
            double th = cuo[i][4];
            double real = TwoAssetBarrier(S1, S2, BarrierType::UOC, H, X, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(X, H, rho, "cuo", th, real, real-th);
        }
    }

    for (int i=0;i<3;++i) {
        double X = pdo[i][0];
        double H = pdo[i][1];
        {
            double rho = -0.5;
            double th = pdo[i][2];
            double real = TwoAssetBarrier(S1, S2, BarrierType::DOP, H, X, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(X, H, rho, "pdo", th, real, real-th);
        }
        {
            double rho = 0;
            double th = pdo[i][3];
            double real = TwoAssetBarrier(S1, S2, BarrierType::DOP, H, X, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(X, H, rho, "pdo", th, real, real-th);
        }
        {
            double rho = 0.5;
            double th = pdo[i][4];
            double real = TwoAssetBarrier(S1, S2, BarrierType::DOP, H, X, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(X, H, rho, "pdo", th, real, real-th);
        }
    }

    for (int i=0;i<3;++i) {
        double X = puo[i][0];
        double H = puo[i][1];
        {
            double rho = -0.5;
            double th = puo[i][2];
            double real = TwoAssetBarrier(S1, S2, BarrierType::UOP, H, X, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(X, H, rho, "puo", th, real, real-th);
        }
        {
            double rho = 0;
            double th = puo[i][3];
            double real = TwoAssetBarrier(S1, S2, BarrierType::UOP, H, X, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(X, H, rho, "puo", th, real, real-th);
        }
        {
            double rho = 0.5;
            double th = puo[i][4];
            double real = TwoAssetBarrier(S1, S2, BarrierType::UOP, H, X, r, b1, b2, sigma1, sigma2, rho, T);
            Sibelius::Log(X, H, rho, "puo", th, real, real-th);
        }
    }
}

SIBELIUSTEST(TestBasketAnalytics07) {
    double S1 = 100;
    double S2 = 100;
    double X = 100;
    double H = 85;
    double T = 1;
    double r = 0.1;
    double b1 = 0.1;
    double b2 = 0.1;
    double sigma1 = 0.25;
    double sigma2 = 0.3;
    {
        double rho = 0.5;
        double val = TwoAssetBarrier(S1, S2, BarrierType::DOC, H, X, r, b1, b2, sigma1, sigma2, rho, T);
        Sibelius::Log("val = ", val);
        SibeliusAssert(std::abs(val - 9.8185) < 1e-4);
    }
    {
        double rho = 0.5;
        double val = TwoAssetBarrier(S1, S2, BarrierType::DOP, H, X, r, b1, b2, sigma1, sigma2, rho, T);
        Sibelius::Log("val = ", val);
        SibeliusAssert(std::abs(val - 1.3607) < 1e-4);
    }
    {
        double rho = 0.0;
        double val = TwoAssetBarrier(S1, S2, BarrierType::DOC, H, X, r, b1, b2, sigma1, sigma2, rho, T);
        Sibelius::Log("val = ", val);
        SibeliusAssert(std::abs(val - 7.0480) < 1e-4);
    }
    {
        double rho = 0.0;
        double val = TwoAssetBarrier(S1, S2, BarrierType::DOP, H, X, r, b1, b2, sigma1, sigma2, rho, T);
        Sibelius::Log("val = ", val);
        SibeliusAssert(std::abs(val - 2.5694) < 1e-4);
    }    
    {
        double rho = -0.5;
        double val = TwoAssetBarrier(S1, S2, BarrierType::DOC, H, X, r, b1, b2, sigma1, sigma2, rho, T);
        Sibelius::Log("val = ", val);
        SibeliusAssert(std::abs(val - 4.2271) < 1e-4);
    }
    {
        double rho = -0.5;
        double val = TwoAssetBarrier(S1, S2, BarrierType::DOP, H, X, r, b1, b2, sigma1, sigma2, rho, T);
        Sibelius::Log("val = ", val);
        SibeliusAssert(std::abs(val - 3.7497) < 1e-4);
    }    
}
