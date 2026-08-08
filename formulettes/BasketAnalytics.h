// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#pragma once
#include "BlackScholes.h"
#include "BarrierAnalytics.h"

namespace Sibelius {
    // p. 476/478
    inline double GenzBivariate(double x, double y, double rho) {
        int i;
        int ISs;
        int LG;
        int NG;
        double XX[10][3];
        double W[10][3];
        double h;
        double k;
        double hk;
        double hs;
        double BVN;
        double Ass;
        double asr;
        double sn;
        double A;
        double b;
        double bs;
        double c;
        double d;
        double xs;
        double rs;
        W[0][0] = 0.1713244923791705;
        XX[0][0] = -0.9324695142031522;
        W[1][0] = 0.3607615730481384;
        XX[1][0] = -0.6612093864662647;
        W[2][0] = 0.4679139345726904;
        XX[2][0] = -0.2386191860831970;

        W[0][1] = 0.4717533638651177e-1;
        XX[0][1] = -0.9815606342467191;
        W[1][1] = 0.1069393259953183;
        XX[1][1] = -0.9041172563704750;
        W[2][1] = 0.1600783285433464;
        XX[2][1] = -0.7699026741943050;
        W[3][1] = 0.2031674267230659;
        XX[3][1] = -0.5873179542866171;
        W[4][1] = 0.2334925365383547;
        XX[4][1] = -0.3678314989981802;
        W[5][1] = 0.2491470458134029;
        XX[5][1] = -0.125233408511469;

        W[0][2] = 0.1761400713915212e-1;
        XX[0][2] = -0.9931285991850949;
        W[1][2] = 0.4060142980038694e-1;
        XX[1][2] = -0.9639719272779138;
        W[2][2] = 0.6267204833410906e-1;
        XX[2][2] = -0.9122344282513259;
        W[3][2] = 0.8327674157670475e-1;
        XX[3][2] = -0.8391169718222188;
        W[4][2] = 0.1019301198172404;
        XX[4][2] = -0.7463319064601508;
        W[5][2] = 0.1181945319615184;
        XX[5][2] = -0.6360536807265150;
        W[6][2] = 0.1316886384491766;
        XX[6][2] = -0.5108670019508271;
        W[7][2] = 0.1420961093183821;
        XX[7][2] = -0.3737060887154196;
        W[8][2] = 0.1491729864726037;
        XX[8][2] = -0.2277858511416451;
        W[9][2] = 0.1527533871307259;
        // Was -0.7652652113349733 until 2026-08-08: a misplaced decimal point.
        // The 20-point Gauss-Legendre node is -0.0765265211334973, and the
        // column is monotone increasing toward 0 like every other column here.
        XX[9][2] = -0.0765265211334973;

        if (std::abs(rho) < 0.3) {
            NG = 0;
            LG = 3;
        } else {
            if (std::abs(rho) < 0.75) {
                NG= 1;
                LG = 6;
            } else {
                // Was NG = 3 until 2026-08-08, indexing XX[10][3]/W[10][3] out
                // of bounds (valid columns are 0..2) and reading uninitialised
                // stack. Genz's original is 1-based; the 10-node column is 2.
                NG = 2;
                LG = 10;
            }
        }

        h = -x;
        k = -y;
        hk = h*k;
        BVN = 0;

        if (std::abs(rho) < 0.925) {
            if (std::abs(rho) > 0) {
                hs = (h*h + k*k) * 0.5;
                asr = std::asin(rho);
                for (int i=0; i<LG; ++i) {
                    for (int ISs = -1; ISs <= 1; ISs +=2) {
                        sn = sin(asr * (double(ISs)*XX[i][NG] + 1) * 0.5);
                        BVN += W[i][NG] * std::exp((sn * hk - hs) / (1.0 - sn * sn));
                    } 
                }
                BVN *= asr / (4 * pi);
            }
            BVN = BVN + phi(-h) * phi(-k);
        } else {
            if (rho < 0) {
                k = -k;
                hk = -hk;
            }
            if (std::abs(rho) < 1.0) {
                Ass = (1.0 - rho) * (1.0 + rho);
                A = std::sqrt(Ass);
                bs = (h - k)*(h-k);
                c = (4.0 - hk) / 8.0;
                d = (12.0 - hk) / 16.0;
                // Genz DIVIDES by 2 here; this multiplied until 2026-08-08,
                // which cost ~4e-3 absolute at rho = 0.95.
                asr = - (bs / Ass + hk) / 2.0;
                if (asr > -100.0) { BVN = A*std::exp(asr) * (1.0 - c * (bs - Ass) * (1-d * bs / 5.0) / 3.0 + c * d * Ass * Ass / 5.0 ); }
                if (- hk < 100.0) {
                    b = std::sqrt(bs);
                    BVN += - std::exp(-hk/2.0) * std::sqrt(2.0*pi) * phi(-b/A)
                                * b * (1.0-c*bs*(1.0 - d*bs/5.0)/3.0);
                }
                A = A / 2.0;
                for (int i=0; i<LG; ++i) {
                    for (int ISs = -1; ISs <= 1; ISs +=2) {
                        auto tt = (A*(double(ISs) *XX[i][NG] + 1.0));
                        xs = tt*tt;
                        rs = std::sqrt(1.0 - xs);
                        asr = - (bs / xs + hk) / 2.0;
                        if (asr > -100.0) {
                            BVN += A * W[i][NG] * std::exp(asr)
                                * (std::exp(-hk * (1.0 - rs) / (2.0 * (1.0 + rs))) / rs   
                                - (1.0 + c*xs*(1.0 + d * xs)));
                        }
                    }
                }
                BVN = -BVN / (2.0 * pi);
            }
            if (rho > 0) {
                BVN += phi(-std::max(h, k));
            } else {
                BVN = -BVN;
                if (k > h) { BVN += phi(k) - phi(h); }
            }   
        }

        return BVN;
    }

    // p. 204
    // max(S1/S2 - X, 0)
    // max(X - S1/S2, 0)
    // b_ = r - y_
    // adjusted to match option on futures/forward formula
    inline double RelativeOutperformanceOption(bool isCall, double S1, double S2, double X, double r, double b1, double b2, double s1, double s2, double rho, double T) {
        double sigmahat = std::sqrt(s1*s1 + s2*s2 - 2.0*rho*s1*s2);
        double F = (S1/S2)*std::exp((b1 - b2 + s2*s2 - rho * s1 * s2)*T);
        double st = std::sqrt(T);
        double d1 = (std::log(F/X) + T * sigmahat * sigmahat / 2.0) / (sigmahat*st);
        double d2 = d1 - sigmahat*st;

        if (isCall) {
            double c = std::exp(-r*T)*(F*phi(d1) - X*phi(d2));
            return c;
        } else {
            double p = std::exp(-r*T)*(X*phi(-d2) - F*phi(-d1));
            return p;
        }
    }

    // p. 205
    // adjusted to match option on futures/forward formula
    inline double ProductOption(bool isCall, double S1, double S2, double X, double r, double b1, double b2, double s1, double s2, double rho, double T) {
        double sigmahat = std::sqrt(s1*s1 + s2*s2 + 2.0*rho*s1*s2);
        double F = (S1*S2)*std::exp((b1 + b2 + rho * s1 * s2)*T);
        double st = std::sqrt(T);
        double d1 = (std::log(F/X) + T * sigmahat * sigmahat / 2.0) / (sigmahat*st);
        double d2 = d1 - sigmahat*st;

        double phid1 = phi(d1);
        double phid2 = phi(d2);
        double phi_d1 = phi(-d1);
        double phi_d2 = phi(-d2);
        //double phi2d1 = phi2(d1);
        //double phi2d2 = phi2(d2);

        if (isCall) {
            double c = std::exp(-r*T)*(F*phid1 - X*phid2);
            return c;
        } else {
            double p = std::exp(-r*T)*(X*phi_d2 - F*phi_d1);
            return p;
        }
    }

    // option to exchange Q1 S1 vs. Q2 S2 at maturity
    // max q1s1 - q2s2
    inline double MargrabeExchange(double S1, double S2, double Q1, double Q2, double r, double b1, double b2, double sigma1, double sigma2, double rho, double T) {
        double sigmahat = std::sqrt(sigma1*sigma1 + sigma2*sigma2 - 2.0 *rho*sigma1*sigma2);
        double sst = sigmahat * std::sqrt(T);
        double d1 = (std::log((Q1*S1)/(Q2*S2)) + (b1-b2+sigmahat*sigmahat/2.0)*T)/sst;
        double d2 = d1 - sst;
        double c = Q1*S1*std::exp((b1-r)*T) * phi(d1) - Q2*S2*std::exp((b2-r)*T) * phi(d2);
        return c;
    }

    // min
    // payoff max(min(S1,S2) - X, 0)
    inline double MinimumCall(double S1, double S2, double X, double r, double b1, double b2, double sigma1, double sigma2, double rho, double T) {
        double sigma = std::sqrt(sigma1*sigma1 + sigma2*sigma2 - 2.0 *rho * sigma1 * sigma2);
        double rho1 = (sigma1 - rho * sigma2) / sigma;
        double rho2 = (sigma2 - rho * sigma1) / sigma;
        double y1 = (std::log(S1/X) + (b1 + sigma1*sigma1/2.0)*T) / (sigma1 * std::sqrt(T));
        double y2 = (std::log(S2/X) + (b2 + sigma2*sigma2/2.0)*T) / (sigma2 * std::sqrt(T));
        double d = (std::log(S1/S2) + (b1 - b2 + sigma*sigma/2.0)*T) / (sigma * std::sqrt(T));

        // Stulz: the strike term is SUBTRACTED (Haug p. 211, eq. for cmin).
        // This carried a + for the X term until 2026-08-06; the parity test
        // cmin + cmax = c(S1) + c(S2) in TestBasketAnalytics.cpp pins it now
        // (the bug produced cmin = 73.89 where the true ATM worst-of is 4.81,
        // caught by an independent 2-factor Monte-Carlo cross-check).
        double cmin = S1 * std::exp((b1 - r)*T) * GenzBivariate(y1, -d, -rho1)
                    + S2 * std::exp((b2 - r)*T) * GenzBivariate(y2, d - sigma * std::sqrt(T), - rho2)
                    - X * std::exp(-r*T) * GenzBivariate(y1 - sigma1 * std::sqrt(T), y2 - sigma2 * std::sqrt(T), rho);
        return cmin;
    }

    // max
    // payoff max(max(S1,S2) - X, 0)
    inline double MaximumCall(double S1, double S2, double X, double r, double b1, double b2, double sigma1, double sigma2, double rho, double T) {
        double sigma = std::sqrt(sigma1*sigma1 + sigma2*sigma2 - 2.0 *rho * sigma1 * sigma2);
        double rho1 = (sigma1 - rho * sigma2) / sigma;
        double rho2 = (sigma2 - rho * sigma1) / sigma;
        double y1 = (std::log(S1/X) + (b1 + sigma1*sigma1/2.0)*T) / (sigma1 * std::sqrt(T));
        double y2 = (std::log(S2/X) + (b2 + sigma2*sigma2/2.0)*T) / (sigma2 * std::sqrt(T));
        double d = (std::log(S1/S2) + (b1 - b2 + sigma*sigma/2.0)*T) / (sigma * std::sqrt(T));

        double cmax = S1 * std::exp((b1 - r)*T) * GenzBivariate(y1, d, rho1)
                    + S2 * std::exp((b2 - r)*T) * GenzBivariate(y2, -d + sigma * std::sqrt(T), rho2)
                    - X*std::exp(-r*T)*(1.0 - GenzBivariate(-y1 + sigma1*std::sqrt(T), -y2 + sigma2*std::sqrt(T), rho));

        return cmax;
    }

    inline double MinimumPut(double S1, double S2, double X, double r, double b1, double b2, double sigma1, double sigma2, double rho, double T) {
        double sigma = std::sqrt(sigma1*sigma1 + sigma2*sigma2 - 2.0 *rho * sigma1 * sigma2);
        double rho1 = (sigma1 - rho * sigma2) / sigma;
        double rho2 = (sigma2 - rho * sigma1) / sigma;
        double y1 = (std::log(S1/X) + (b1 + sigma1*sigma1/2.0)*T) / (sigma1 * std::sqrt(T));
        double y2 = (std::log(S2/X) + (b2 + sigma2*sigma2/2.0)*T) / (sigma2 * std::sqrt(T));
        double d = (std::log(S1/S2) + (b1 - b2 + sigma*sigma/2.0)*T) / (sigma * std::sqrt(T));

        double cmin0 = S1 * std::exp((b1 -r)*T)
                        - S1 * std::exp((b1-r)*T)*phi(d)
                        + S2 * std::exp((b2-r)*T)*phi(d - sigma * std::sqrt(T));
        double cmin = MinimumCall(S1, S2, X, r, b1, b2, sigma1, sigma2, rho, T);
        double pmin = X*std::exp(-r*T) - cmin0 + cmin;
        return pmin;
    }

    inline double MaximumPut(double S1, double S2, double X, double r, double b1, double b2, double sigma1, double sigma2, double rho, double T) {    
        double sigma = std::sqrt(sigma1*sigma1 + sigma2*sigma2 - 2.0 *rho * sigma1 * sigma2);
        double rho1 = (sigma1 - rho * sigma2) / sigma;
        double rho2 = (sigma2 - rho * sigma1) / sigma;
        double y1 = (std::log(S1/X) + (b1 + sigma1*sigma1/2.0)*T) / (sigma1 * std::sqrt(T));
        double y2 = (std::log(S2/X) + (b2 + sigma2*sigma2/2.0)*T) / (sigma2 * std::sqrt(T));
        double d = (std::log(S1/S2) + (b1 - b2 + sigma*sigma/2.0)*T) / (sigma * std::sqrt(T));

        double cmax0 = S2 * std::exp((b2 - r)*T)
                        + S1 * std::exp((b1 - r)*T)*phi(d)
                        - S2 * std::exp((b2 - r)*T)*phi(d - sigma * std::sqrt(T));
        double cmax = MaximumCall(S1, S2, X, r, b1, b2, sigma1, sigma2, rho, T);
        double pmax = X*std::exp(-r*T) - cmax0 + cmax;
        return pmax;
    }

    // barrier
    // p 215
    // two-asset barrier option
    // H: barrier
    // X: strike
    inline double TwoAssetBarrier(double S1, double S2, BarrierType bt, double H, double X, double r, double b1, double b2, double sigma1, double sigma2, double rho, double T) {
        double mu1 = b1 - sigma1*sigma1 / 2.0;
        double mu2 = b2 - sigma2*sigma2 / 2.0;
        double e1 = (std::log(H/S2) - (mu2 + rho*sigma1*sigma2)*T) / (sigma2 * std::sqrt(T));
        double e2 = e1 + rho*sigma1*std::sqrt(T);
        double e3 = e1 - (2.0*std::log(H/S2)) / (sigma2*std::sqrt(T));
        double e4 = e2 - (2.0*std::log(H/S2)) / (sigma2*std::sqrt(T));
        double d1 = (std::log(S1/X) + (mu1 + sigma1*sigma1)*T)/(sigma1*std::sqrt(T));
        double d2 = d1 - sigma1*std::sqrt(T);
        double d3 = d1 + (2.0*rho*std::log(H/S2))/(sigma2*std::sqrt(T));
        double d4 = d2 + (2.0*rho*std::log(H/S2))/(sigma2*std::sqrt(T));

        double eta = 0;
        double phi = 0;

        switch(bt) {
            case BarrierType::DOC:
            {
                eta = 1;
                phi = -1;
                break;
            }
            case BarrierType::UOC:
            {
                eta = 1;
                phi = 1;
                break;
            }
            case BarrierType::DOP:
            {
                eta = -1;
                phi = -1;
                break;
            }
            case BarrierType::UOP:
            {
                eta = -1;
                phi = 1;
                break;
            }
            case BarrierType::DIC:
            {
                // => call - cdo
                eta = 1;
                phi = -1;
                break;
            }
            case BarrierType::UIC:
            {
                // => call - cuo
                eta = 1;
                phi = -1;
                break;
            }
            case BarrierType::DIP:
            {
                eta = -1;
                phi = -1;
                break;
            }
            case BarrierType::UIP:
            {
                eta = -1;
                phi = 1;
                break;
            }
            default:
                Sibelius::Error("bad barrier type");
                return 0;            
        }

        double acolade1 = GenzBivariate(eta*d1, phi*e1, - eta*phi*rho)
            -std::exp((2.0*(mu2 + rho*sigma1*sigma2)*std::log(H/S2)) / (sigma2*sigma2)) * GenzBivariate(eta*d3, phi*e3, -eta*phi*rho);
        double acolade2 = GenzBivariate(eta*d2, phi*e2, -eta * phi * rho)
            -std::exp((2.0*mu2*std::log(H/S2))/(sigma2*sigma2))*GenzBivariate(eta*d4, phi*e4, - eta*phi*rho);
        double w = eta*S1*std::exp((b1-r)*T)*acolade1 - eta*X*std::exp(-r*T)*acolade2;

        switch(bt) {
            case BarrierType::DOC:
            case BarrierType::UOC:
            case BarrierType::DOP:
            case BarrierType::UOP:
                return w;

            case BarrierType::DIC:
            {
                double call = BS(true, S1, X, T, r, b1, sigma1);
                return call - w;
            }
            case BarrierType::UIC:
            {
                double call = BS(true, S1, X, T, r, b1, sigma1);
                return call - w;
            }
            case BarrierType::DIP:
            {
                double put = BS(false, S1, X, T, r, b1, sigma1);
                return put - w;
            }
            case BarrierType::UIP:
            {
                double put = BS(false, S1, X, T, r, b1, sigma1);
                return put - w;             
            }

            default:
                Sibelius::Error("bad barrier type");
                return 0;
        }
    }
}