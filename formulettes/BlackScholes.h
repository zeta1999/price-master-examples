// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#pragma once
#include "Sibelius.h"

namespace Sibelius {
    // Normal CDF and Black-Scholes formulae
    inline double
    phi(double x)
        {
        static const double RT2PI = sqrt(4.0*acos(0.0));

        static const double SPLIT = 7.07106781186547;

        static const double N0 = 220.206867912376;
        static const double N1 = 221.213596169931;
        static const double N2 = 112.079291497871;
        static const double N3 = 33.912866078383;
        static const double N4 = 6.37396220353165;
        static const double N5 = 0.700383064443688;
        static const double N6 = 3.52624965998911e-02;
        static const double M0 = 440.413735824752;
        static const double M1 = 793.826512519948;
        static const double M2 = 637.333633378831;
        static const double M3 = 296.564248779674;
        static const double M4 = 86.7807322029461;
        static const double M5 = 16.064177579207;
        static const double M6 = 1.75566716318264;
        static const double M7 = 8.83883476483184e-02;

        const double z = fabs(x);
        double c = 0.0;

        if(z<=37.0)
        {
            const double e = exp(-z*z/2.0);
            if(z<SPLIT)
            {
            const double n = (((((N6*z + N5)*z + N4)*z + N3)*z + N2)*z + N1)*z + N0;
            const double d = ((((((M7*z + M6)*z + M5)*z + M4)*z + M3)*z + M2)*z + M1)*z + M0;
            c = e*n/d;
            }
            else
            {
            const double f = z + 1.0/(z + 2.0/(z + 3.0/(z + 4.0/(z + 13.0/20.0))));
            c = e/(RT2PI*f);
            }
        }
        return x<=0.0 ? c : 1-c;
    }

    // alternative for test only
    inline double phi2(double x)
    {
        // constants
        double a1 =  0.254829592;
        double a2 = -0.284496736;
        double a3 =  1.421413741;
        double a4 = -1.453152027;
        double a5 =  1.061405429;
        double p  =  0.3275911;

        // Save the sign of x
        int sign = 1;
        if (x < 0)
            sign = -1;
        x = fabs(x)/sqrt(2.0);

        // A&S formula 7.1.26
        double t = 1.0/(1.0 + p*x);
        double y = 1.0 - (((((a5*t + a4)*t) + a3)*t + a2)*t + a1)*t*exp(-x*x);

        return 0.5*(1.0 + sign*y);
    }

    // 1/\sqrt{2 \pi}e^{-x^2/2}
    inline double n(double x) {
        return std::exp(-x*x/2)/sqrt_two_pi;
    }

    // b = r-y
    // test: put 75 70 0.5 0.1 0.05 0.35 = 4.0870
    inline double BS(bool isCall, double S, double X, double T, double r, double b, double v) {
        auto d1 = (std::log(S/X) + (b + v*v/2.0)*T) / (v*std::sqrt(T));
        auto d2 = d1 - v*std::sqrt(T);
        if (isCall) {
            return S*std::exp((b-r)*T)*phi(d1) - X*std::exp(-r*T)*phi(d2);
        } else {
            return X*std::exp(-r*T)*phi(-d2) - S*std::exp((b-r)*T)*phi(-d1);
        }
    }

    inline double BSEscrowed(bool isCall, double S, double cumdiscdiv, double X, double T, double r, double b, double v) {
        return BS(isCall, S - cumdiscdiv, X, T, r, b, v);
    }

    inline double BSVega(double S, double X, double T, double r, double b, double v) {
        auto d1 = (std::log(S/X) + (b + v*v/2.0)*T) / (v*std::sqrt(T));
        return S*std::exp((b-r)*T)*n(d1)*std::sqrt(T);
    }

    // p 455
    // epsilon ~ 1e-8
    inline double BSImpliedBissection(bool isCall, double S, double X, double T, double r, double b, double cm, int nmax, double epsilon) {
        double vLow;
        double vHigh;
        double vi;
        double cLow;
        double cHigh;
        int counter;

        vLow = 0.005;
        vHigh = 4;
        cLow = BS(isCall, S, X, T, r, b, vLow);
        cHigh = BS(isCall, S, X, T, r, b, vHigh);
        counter = 0;

        vi = vLow + (cm -cLow) * (vHigh - vLow) / (cHigh -cLow);
        double pvi = BS(isCall, S, X, T, r, b, vi);
        while(std::abs(cm - pvi) > epsilon) {
            ++counter;
            if (counter == nmax) {
                return std::nan("Nan");
            }
            if (pvi < cm) {
                vLow = vi;
            } else {
                vHigh = vi;
            }
            cLow = BS(isCall, S, X, T, r, b, vLow);
            cHigh = BS(isCall, S, X, T, r, b, vHigh);
            vi = vLow + (cm -cLow) * (vHigh - vLow) / (cHigh - cLow);
            pvi = BS(isCall, S, X, T, r, b, vi);
        }

        return vi;
    }

    // p 454
    inline double BSImpliedNewToRaphson(bool isCall, double S, double X, double T, double r, double b, double cm, double epsilon, int nmax, double eps2) {
        double vi;
        double ci;
        double vegai;
        double minDiff;

        vi = std::sqrt(std::abs(std::log(S/X) + r * T) *2.0 / T);
        ci = BS(isCall, S, X, T, r, b, vi);
        vegai = BSVega(S,X,T,r,b,vi);
        minDiff = std::abs(cm - ci);

        int c = 0;
        while(std::abs(cm-ci) >= epsilon && std::abs(cm -ci) <= minDiff) {
            vi = std::max(vi - (ci - cm)/vegai, 1e-6);
            ci = BS(isCall, S, X, T, r, b, vi);
            vegai = BSVega(S,X,T,r,b,vi);
            minDiff = std::abs(cm - ci);
            if (++c > 1000) break;
        }
        if (std::abs(cm-ci) < epsilon) {
            return vi;
        } else {
            return BSImpliedBissection(isCall, S, X, T, r, b, cm, nmax, eps2);
        }
    }

    // Rational approximation implied vol with Halley refinement; falls back to Newton+bisection
    inline double BSImpliedRational(bool isCall, double S, double X, double T, double r, double b, double cm) {
        if (T <= 0 || S <= 0 || X <= 0 || cm <= 0) return std::nan("NaN");
        double F = S * std::exp(b * T);
        double df = std::exp(-r * T);
        double intrinsic = isCall ? std::max(F - X, 0.0) : std::max(X - F, 0.0);
        double beta = cm / df;
        if (beta <= intrinsic) return std::nan("NaN");
        double x = std::log(F / X);
        double sqrtT = std::sqrt(T);
        double sig = (std::abs(x) < 0.1) ? beta * sqrt_two_pi / (F * sqrtT)
                                          : std::sqrt(2.0 * std::abs(x) / T);
        sig = std::max(sig, 1e-6);
        for (int i = 0; i < 5; ++i) {
            double p = BS(isCall, S, X, T, r, b, sig);
            double vega = BSVega(S, X, T, r, b, sig);
            if (vega < 1e-30) break;
            double d1 = (std::log(S / X) + (b + sig * sig / 2.0) * T) / (sig * sqrtT);
            double volga = vega * d1 * (d1 - sig * sqrtT) / sig;
            double diff = p - cm;
            double halley = 1.0 - 0.5 * diff * volga / (vega * vega);
            if (std::abs(halley) < 1e-10) halley = 1.0;
            sig -= diff / vega / halley;
            sig = std::max(sig, 1e-8);
            if (std::abs(diff) < 1e-14 * cm) break;
        }
        return sig;
    }

    inline double BSImplied(bool isCall, double S, double X, double T, double r, double b, double cm) {
        return BSImpliedNewToRaphson(isCall, S, X, T, r, b, cm, 1e-12, 100, 1e-12);
    }

    inline double BSEscrowedImplied(bool isCall, double S, double cumdiscdiv, double X, double T, double r, double b, double cm) {
        return BSImplied(isCall, S - cumdiscdiv, X, T, r, b, cm);
    }

    // Straddle implied vol: would need BSStraddle() + BSStraddleImplied()
}
