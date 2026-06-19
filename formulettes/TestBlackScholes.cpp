// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#include "TestSibelius.h"
#include "TestBlackScholes.h"
#include "BlackScholes.h"

using namespace Sibelius;

namespace TestBlackScholes {
    void link() {}
}


SIBELIUSTEST(TestBlackScholes01) {
    // b = r-y
    // test: put 75 70 0.5 0.1 0.05 0.35 = 4.0870
    // inline double BS(bool isCall, double S, double X, double T, double r, double b, double v) {
    double pv = BS(false, 75, 70, 0.5, 0.1, 0.05, 0.35);
    Sibelius::Log(pv);
    SibeliusAssert(std::abs(pv - 4.0870) < 1e-4);
}

namespace {
    void CheckBSEuropean(double div, double divt, double X, double expectedPV) {
        double S = 100;
        double r = 0.06;
        double b = r;
        double sigma = 0.30;
        double discountedDiv = div * std::exp(-r*divt);
        double T = 1;
        double PV = BSEscrowed(true, S, discountedDiv, X, T, r, b, sigma);
        SibeliusAssert(std::abs(PV - expectedPV) < 1e-4);
    }    
}

// p 384
// European calls with dividend of 7
// European calls with dividend of 50
SIBELIUSTEST(TestBlackScholes02) {
    double pv = BS(true, 100, 100, 1, 0.06, 0.06, 0.30);
    Sibelius::Log("pv / X = 100", pv);
    SibeliusAssert(std::abs(pv - 14.7171) < 1e-4);
    double pv2 = BS(true, 100, 130, 1, 0.06, 0.06, 0.30);
    Sibelius::Log("pv / X = 130", pv2);
    SibeliusAssert(std::abs(pv2 - 4.9196) < 1e-4);
    double pv3 = BS(true, 100, 70, 1, 0.06, 0.06, 0.30);
    Sibelius::Log("pv / X = 70", pv3);
    SibeliusAssert(std::abs(pv3 - 34.9844) < 1e-4);
    CheckBSEuropean(7, 0.0001, 100, 10.5805);
    CheckBSEuropean(7, 0.5000, 100, 10.6932);
    CheckBSEuropean(7, 0.9999, 100, 10.8031);        
    CheckBSEuropean(7, 0.0001, 130, 3.0976);
    CheckBSEuropean(7, 0.5000, 130, 3.1437);        
    CheckBSEuropean(7, 0.9999, 130, 3.1889);
    CheckBSEuropean(7, 0.0001,  70, 28.5332);
    CheckBSEuropean(7, 0.5000,  70, 28.7200);
    CheckBSEuropean(7, 0.9999,  70, 28.9016);
    CheckBSEuropean(50, 0.0001, 100, 0.1282);
    CheckBSEuropean(50, 0.5000, 100, 0.1696);
    CheckBSEuropean(50, 0.9999, 100, 0.2192);
    CheckBSEuropean(50, 0.0001, 130, 0.0094);
    CheckBSEuropean(50, 0.5000, 130, 0.0133);
    CheckBSEuropean(50, 0.9999, 130, 0.0184);
    CheckBSEuropean(50, 0.0001,  70, 1.6510);
    CheckBSEuropean(50, 0.5000,  70, 1.9982);
    CheckBSEuropean(50, 0.9999,  70, 2.3780);                    
}

// vega formula
SIBELIUSTEST(TestBlackScholes03) {
    {
        double S = 100;
        double X = 110;
        double r = 0.05;
        double b = 0.04;
        double T = 0.75;
        double v = 0.25;

        double vega_num = (BS(true, S, X, T, r, b, v+0.01) - BS(true, S, X, T, r, b, v)) / 0.01;
        double vega = BSVega(S, X, T, r, b, v);
        double vega_num_put = (BS(false, S, X, T, r, b, v+0.01) - BS(false, S, X, T, r, b, v)) / 0.01;

        Sibelius::Log("vegas", vega_num, vega, vega_num_put);
        SibeliusAssert(std::abs(vega - vega_num) < 6e-2);
        SibeliusAssert(std::abs(vega_num - vega_num_put) < 1e-6);

    }
    {
        double S = 260; // 160 -> 50
        double X = 110;
        double r = 0.05;
        double b = 0.04;
        double T = 0.75;
        double v = 0.25;

        double vega_num = (BS(true, S, X, T, r, b, v+0.0001) - BS(true, S, X, T, r, b, v)) / 0.0001;
        double vega = BSVega(S, X, T, r, b, v);
        double vega_num_put = (BS(false, S, X, T, r, b, v+0.0001) - BS(false, S, X, T, r, b, v)) / 0.0001;

        Sibelius::Log("vegas", vega_num, vega, vega_num_put, vega / vega_num, vega / vega_num_put);
        SibeliusAssert(std::abs(vega - vega_num) < 1e-4);
        SibeliusAssert(std::abs(vega_num - vega_num_put) < 1e-6);

    }    
}

// inverse formulas
SIBELIUSTEST(TestBlackScholes04) {
    for (int i=0; i<4; ++i) {
        for (int j=0; j<4; ++j) {
            for (int k=0; k<4; ++k) {
                double S= 80 + 10*i;
                double X = 80 + 10*j;
                double r = 0.05;
                double y = 0.01 * k;
                double T = (k+2)/4.0;
                double b = r-y;
                double div = 4;

                {
                    double v = 0.1;

                    double pvc = BS(true, S, X, T, r, b, v);
                    double ivc = BSImplied(true, S, X, T, r, b, pvc);
                    double pvp = BS(false, S, X, T, r, b, v);
                    double ivp = BSImplied(false, S, X, T, r, b, pvp);

                    SibeliusAssert(std::abs(ivc - v) < 1e-4);
                    SibeliusAssert(std::abs(ivp - v) < 1e-4);      

                    double epvc = BSEscrowed(true, S, div, X, T, r, b, v);
                    double eivc = BSEscrowedImplied(true, S, div, X, T, r, b, epvc);
                    double epvp = BSEscrowed(false, S, div, X, T, r, b, v);
                    double eivp = BSEscrowedImplied(false, S, div, X, T, r, b, epvp);

                    SibeliusAssert(std::abs(eivc - v) < 1e-4);
                    SibeliusAssert(std::abs(eivp - v) < 1e-4);                             
                }

                {
                    double v = 0.2;

                    double pvc = BS(true, S, X, T, r, b, v);
                    double ivc = BSImplied(true, S, X, T, r, b, pvc);
                    double pvp = BS(false, S, X, T, r, b, v);
                    double ivp = BSImplied(false, S, X, T, r, b, pvp);

                    SibeliusAssert(std::abs(ivc - v) < 1e-4);
                    SibeliusAssert(std::abs(ivp - v) < 1e-4);      

                    double epvc = BSEscrowed(true, S, div, X, T, r, b, v);
                    double eivc = BSEscrowedImplied(true, S, div, X, T, r, b, epvc);
                    double epvp = BSEscrowed(false, S, div, X, T, r, b, v);
                    double eivp = BSEscrowedImplied(false, S, div, X, T, r, b, epvp);

                    SibeliusAssert(std::abs(eivc - v) < 1e-4);
                    SibeliusAssert(std::abs(eivp - v) < 1e-4);                      
                }

                {
                    double v = 0.3;

                    double pvc = BS(true, S, X, T, r, b, v);
                    double ivc = BSImplied(true, S, X, T, r, b, pvc);
                    double pvp = BS(false, S, X, T, r, b, v);
                    double ivp = BSImplied(false, S, X, T, r, b, pvp);

                    SibeliusAssert(std::abs(ivc - v) < 1e-4);
                    SibeliusAssert(std::abs(ivp - v) < 1e-4);      

                    double epvc = BSEscrowed(true, S, div, X, T, r, b, v);
                    double eivc = BSEscrowedImplied(true, S, div, X, T, r, b, epvc);
                    double epvp = BSEscrowed(false, S, div, X, T, r, b, v);
                    double eivp = BSEscrowedImplied(false, S, div, X, T, r, b, epvp);

                    SibeliusAssert(std::abs(eivc - v) < 1e-4);
                    SibeliusAssert(std::abs(eivp - v) < 1e-4);  
                }

                {
                    double v = 0.4;

                    double pvc = BS(true, S, X, T, r, b, v);
                    double ivc = BSImplied(true, S, X, T, r, b, pvc);
                    double pvp = BS(false, S, X, T, r, b, v);
                    double ivp = BSImplied(false, S, X, T, r, b, pvp);

                    SibeliusAssert(std::abs(ivc - v) < 1e-4);
                    SibeliusAssert(std::abs(ivp - v) < 1e-4);      

                    double epvc = BSEscrowed(true, S, div, X, T, r, b, v);
                    double eivc = BSEscrowedImplied(true, S, div, X, T, r, b, epvc);
                    double epvp = BSEscrowed(false, S, div, X, T, r, b, v);
                    double eivp = BSEscrowedImplied(false, S, div, X, T, r, b, epvp);

                    SibeliusAssert(std::abs(eivc - v) < 1e-4);
                    SibeliusAssert(std::abs(eivp - v) < 1e-4);  
                }
            }
        }
    }
}