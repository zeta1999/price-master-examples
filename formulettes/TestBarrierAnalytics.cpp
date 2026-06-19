// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#include "TestSibelius.h"
#include "TestBarrierAnalytics.h"
#include "BarrierAnalytics.h"

using namespace Sibelius;

namespace TestBarrierAnalytics {
    void link() {}
}

namespace {
    double cdo[6][4] {
        // X,H, sigma = 0.25, sigma=0.3
        {90,  95, 9.0246, 8.8334},
        {100, 95, 6.7924, 7.0285},
        {110, 95, 4.8759, 5.4137},
        {90, 99.999999, 3.0000, 3.0000},
        {100,99.999999, 3.0000, 3.0000},
        {110,99.999999, 3.0000, 3.0000}
    };

    double cuo[3][4] {
        {90, 105, 2.6789, 2.6341},
        {100,105, 2.3580, 2.4389},
        {110,105, 2.3453, 2.4315}
    };

    double pdo[6][4] {
        {90,  95, 2.2798, 2.4170},
        {100, 95, 2.2947, 2.4258},
        {110, 95, 2.6252, 2.6246},
        {90, 99.999999, 3.0000, 3.0000},
        {100,99.999999, 3.0000, 3.0000},
        {110,99.999999, 3.0000, 3.0000}
    };

    double puo[3][4] {
        {90, 105, 3.7760, 4.2293},
        {100,105, 5.4932, 5.8032},
        {110,105, 7.5187, 7.5649}
    };

    double cdi[6][4] {
        {90,  95, 7.7627, 9.0093},
        {100, 95, 4.0109, 5.1370},
        {110, 95, 2.0576, 2.8517},
        {90, 99.999999, 13.8333, 14.8816},
        {100,99.999999, 7.8494, 9.2045},
        {110,99.999999, 3.9795, 5.3043}
    };

    double cui[3][4] {
        {90, 105, 14.1112, 15.2098},
        {100,105, 8.4482, 9.7278},
        {110,105, 4.5910, 5.8350}
    };

    double pdi[6][4] {
        {90,  95, 2.9586, 3.8769},
        {100, 95, 6.5677, 7.7989},
        {110, 95, 11.9752, 13.3078},
        {90, 99.999999, 2.2845, 3.3328},
        {100,99.999999, 5.9085, 7.2636},
        {110,99.999999, 11.6465, 12.9713}
    };

    double pui[3][4] {
        {90, 105, 1.4653, 2.0658},
        {100,105, 3.3721, 4.4226},
        {110,105, 7.0846, 8.3686}
    };
}

SIBELIUSTEST(TestBarrierAnalytics01) {
    double S = 100;
    double K = 3;
    double T = 0.5;
    double r = 0.08;
    double b = 0.04;

    for (int i=0; i<6; ++i) {
        double X = cdo[i][0];
        double H = cdo[i][1];
        {
            double sigma = 0.25;
            double th = cdo[i][2];
            double real = BarrierOption(BarrierType::DOC, S, X, H, K, b, r, T, sigma);
            Sibelius::Log("cdo", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);
        }
        {
            double sigma = 0.30;
            double th = cdo[i][3];
            double real = BarrierOption(BarrierType::DOC, S, X, H, K, b, r, T, sigma);            
            Sibelius::Log("cdo", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);            
        }
    }

    for (int i=0; i<3; ++i) {
        double X = cuo[i][0];
        double H = cuo[i][1];
        {
            double sigma = 0.25;
            double th = cuo[i][2];
            double real = BarrierOption(BarrierType::UOC, S, X, H, K, b, r, T, sigma);
            Sibelius::Log("cuo", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);            
        }
        {
            double sigma = 0.30;
            double th = cuo[i][3];
            double real = BarrierOption(BarrierType::UOC, S, X, H, K, b, r, T, sigma);            
            Sibelius::Log("cuo", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);            
        }
    }

    for (int i=0; i<6; ++i) {
        double X = pdo[i][0];
        double H = pdo[i][1];
        {
            double sigma = 0.25;
            double th = pdo[i][2];
            double real = BarrierOption(BarrierType::DOP, S, X, H, K, b, r, T, sigma);
            Sibelius::Log("pdo", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);            
        }
        {
            double sigma = 0.30;
            double th = pdo[i][3];
            double real = BarrierOption(BarrierType::DOP, S, X, H, K, b, r, T, sigma);            
            Sibelius::Log("pdo", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);            
        }
    }

    for (int i=0; i<3; ++i) {
        double X = puo[i][0];
        double H = puo[i][1];
        {
            double sigma = 0.25;
            double th = puo[i][2];
            double real = BarrierOption(BarrierType::UOP, S, X, H, K, b, r, T, sigma);
            Sibelius::Log("puo", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);            
        }
        {
            double sigma = 0.30;
            double th = puo[i][3];
            double real = BarrierOption(BarrierType::UOP, S, X, H, K, b, r, T, sigma);            
            Sibelius::Log("puo", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);            
        }
    }

    for (int i=0; i<6; ++i) {
        double X = cdi[i][0];
        double H = cdi[i][1];
        {
            double sigma = 0.25;
            double th = cdi[i][2];
            double real = BarrierOption(BarrierType::DIC, S, X, H, K, b, r, T, sigma);
            Sibelius::Log("cdi", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);
        }
        {
            double sigma = 0.30;
            double th = cdi[i][3];
            double real = BarrierOption(BarrierType::DIC, S, X, H, K, b, r, T, sigma);            
            Sibelius::Log("cdi", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);
        }
    }

    for (int i=0; i<3; ++i) {
        double X = cui[i][0];
        double H = cui[i][1];
        {
            double sigma = 0.25;
            double th = cui[i][2];
            double real = BarrierOption(BarrierType::UIC, S, X, H, K, b, r, T, sigma);
            Sibelius::Log("cui", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);
        }
        {
            double sigma = 0.30;
            double th = cui[i][3];
            double real = BarrierOption(BarrierType::UIC, S, X, H, K, b, r, T, sigma);            
            Sibelius::Log("cui", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);            
        }
    }

    for (int i=0; i<6; ++i) {
        double X = pdi[i][0];
        double H = pdi[i][1];
        {
            double sigma = 0.25;
            double th = pdi[i][2];
            double real = BarrierOption(BarrierType::DIP, S, X, H, K, b, r, T, sigma);
            Sibelius::Log("pdi", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);            
        }
        {
            double sigma = 0.30;
            double th = pdi[i][3];
            double real = BarrierOption(BarrierType::DIP, S, X, H, K, b, r, T, sigma);            
            Sibelius::Log("pdi", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);            
        }
    }    


    for (int i=0; i<3; ++i) {
        double X = pui[i][0];
        double H = pui[i][1];
        {
            double sigma = 0.25;
            double th = pui[i][2];
            double real = BarrierOption(BarrierType::UIP, S, X, H, K, b, r, T, sigma);
            Sibelius::Log("pui", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);            
        }
        {
            double sigma = 0.30;
            double th = pui[i][3];
            double real = BarrierOption(BarrierType::UIP, S, X, H, K, b, r, T, sigma);            
            Sibelius::Log("pui", X, H, real, th, real-th);
            SibeliusAssert(std::abs(real-th) < 1e-4);            
        }
    }       
}

