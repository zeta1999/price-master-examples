// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#pragma once
#include "BlackScholes.h"
#include <vector>

// =============================================================================
// Asian (average-rate) option analytics.
//
// Conventions (shared verbatim with the Aria payoff scripts and the QuantLib
// reference programs in ../price-master-examples so the three implementations
// must agree):
//   isCall : true = call, false = put
//   S      : spot
//   X      : strike
//   T      : time to the PAYMENT date (years), used for discounting at r
//   r      : risk-free rate (continuously compounded)
//   b      : cost of carry (b = r - q; b = r for non-dividend equity)
//   v      : volatility of the underlying
//
// "Average-rate" (a.k.a. average-price) options pay max(omega*(A - X), 0) where
// A is the average of the underlying over the observation dates and omega = +-1.
//
// GEOMETRIC averages are LOGNORMAL, so the price is EXACT (closed form).
// ARITHMETIC averages are not lognormal; Turnbull-Wakeman / Levy match the first
// two moments of the average to a lognormal -> a fast, accurate approximation.
//
// References:
//   Kemna & Vorst (1990), "A Pricing Method for Options Based on Average Asset
//     Values", J. Banking & Finance.
//   Turnbull & Wakeman (1991), "A Quick Algorithm for Pricing European Average
//     Options", J. Financial & Quantitative Analysis.
//   Levy (1992), "Pricing European Average Rate Currency Options", J. Int. Money
//     & Finance.
//   Haug (2007), "The Complete Guide to Option Pricing Formulas", 2nd ed., ch.4.
// =============================================================================

namespace Sibelius {

    // -------------------------------------------------------------------------
    // Geometric average, CONTINUOUS sampling over [0, T]  (exact, Kemna-Vorst).
    //   adjusted vol   vA = v / sqrt(3)
    //   adjusted carry bA = 1/2 (b - v^2/6)
    // -------------------------------------------------------------------------
    inline double GeometricAsianContinuous(bool isCall, double S, double X,
                                           double T, double r, double b, double v) {
        const double vA = v / std::sqrt(3.0);
        const double bA = 0.5 * (b - v * v / 6.0);
        return BS(isCall, S, X, T, r, bA, vA);
    }

    // -------------------------------------------------------------------------
    // Geometric average, DISCRETE fixings (exact).
    //   times : observation times in years (0 < t_1 <= ... <= t_n = ... <= T).
    //   Tpay  : payment/maturity time used for discounting (usually times.back()).
    // ln G = (1/n) sum ln S(t_i) is normal with
    //   mean  mu   = ln S + (b - v^2/2) * tbar,   tbar = (1/n) sum t_i
    //   var   varG = (v^2/n^2) * sum_i sum_j min(t_i, t_j)
    // -------------------------------------------------------------------------
    inline double GeometricAsianDiscrete(bool isCall, double S, double X,
                                         double Tpay, double r, double b, double v,
                                         const std::vector<double>& times) {
        const int n = int(times.size());
        double sumT = 0.0;
        for (int i = 0; i < n; ++i) sumT += times[i];
        const double tbar = sumT / n;
        double dsum = 0.0;
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                dsum += std::min(times[i], times[j]);
        const double varG = v * v / (double(n) * n) * dsum;
        const double mu = std::log(S) + (b - v * v / 2.0) * tbar;
        const double FG = std::exp(mu + varG / 2.0);
        // Price a lognormal-with-forward-FG payoff: BS with "spot" FG, zero carry,
        // and total variance varG over Tpay (so vA^2 * Tpay = varG).
        const double vA = std::sqrt(varG / Tpay);
        return BS(isCall, FG, X, Tpay, r, 0.0, vA);
    }

    // -------------------------------------------------------------------------
    // Arithmetic average, CONTINUOUS sampling over [0, T]  (Turnbull-Wakeman /
    // Levy two-moment match).  M1, M2 are the first two moments of the
    // continuous arithmetic average A = (1/T) integral_0^T S(t) dt.
    // Falls back to a fine discrete match when |b| is ~0 (the closed M2 below
    // has a removable singularity at b = 0).
    // -------------------------------------------------------------------------
    inline double ArithmeticAsianTurnbullWakemanDiscrete(
        bool isCall, double S, double X, double Tpay, double r, double b, double v,
        const std::vector<double>& times);

    inline double ArithmeticAsianTurnbullWakeman(bool isCall, double S, double X,
                                                 double T, double r, double b, double v) {
        if (std::abs(b) < 1e-6) {
            // Removable singularity at b=0: use a fine equally-spaced discrete match.
            const int n = 252;
            std::vector<double> times(n);
            for (int i = 0; i < n; ++i) times[i] = T * double(i + 1) / n;
            return ArithmeticAsianTurnbullWakemanDiscrete(isCall, S, X, T, r, b, v, times);
        }
        const double M1 = S * (std::exp(b * T) - 1.0) / (b * T);
        const double M2 =
            (2.0 * S * S * std::exp((2.0 * b + v * v) * T)) /
                ((b + v * v) * (2.0 * b + v * v) * T * T) +
            (2.0 * S * S / (b * T * T)) *
                (1.0 / (2.0 * b + v * v) - std::exp(b * T) / (b + v * v));
        const double bA = std::log(M1 / S) / T;
        const double vA = std::sqrt(std::log(M2 / (M1 * M1)) / T);
        return BS(isCall, S, X, T, r, bA, vA);
    }

    // -------------------------------------------------------------------------
    // Arithmetic average, DISCRETE fixings (Turnbull-Wakeman two-moment match).
    //   M1 = (S/n) sum e^{b t_i}
    //   M2 = (S^2/n^2) sum_i sum_j e^{b(t_i+t_j) + v^2 min(t_i,t_j)}
    // -------------------------------------------------------------------------
    inline double ArithmeticAsianTurnbullWakemanDiscrete(
        bool isCall, double S, double X, double Tpay, double r, double b, double v,
        const std::vector<double>& times) {
        const int n = int(times.size());
        double M1 = 0.0;
        for (int i = 0; i < n; ++i) M1 += std::exp(b * times[i]);
        M1 *= S / n;
        double M2 = 0.0;
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                M2 += std::exp(b * (times[i] + times[j]) +
                               v * v * std::min(times[i], times[j]));
        M2 *= S * S / (double(n) * n);
        const double bA = std::log(M1 / S) / Tpay;
        const double vA = std::sqrt(std::log(M2 / (M1 * M1)) / Tpay);
        return BS(isCall, S, X, Tpay, r, bA, vA);
    }

    // -------------------------------------------------------------------------
    // Convenience: build n equally-spaced fixing times t_i = T*i/n, i=1..n,
    // with the last fixing at T (matches the Aria payoff observation schedule).
    // -------------------------------------------------------------------------
    inline std::vector<double> EquallySpacedFixings(int n, double T) {
        std::vector<double> times(n);
        for (int i = 0; i < n; ++i) times[i] = T * double(i + 1) / n;
        return times;
    }

} // namespace Sibelius
