// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#pragma once
#include "Sibelius.h"
#include "BlackScholes.h"

namespace Sibelius {
    // notations [p227]
    // Sstar: underlying asset pricr in foreign currency
    // X: delivery price in domestic currency
    // r: Domestic interest rate
    // q: yield of the underlying asset
    // E: spot exchange rate specified in units of the domestic currency per unit of the foreign currency
    // Estar: spot exchange rate specified in units of the foreign currency per unit of the domestic currency
    // sigmaStar: volatility of the underlying asset
    // sigmaE: volatility of the domestic exchange rate
    // sigmaEstar: volatility of the foreign exchange rate
    // rhoESstar: correlation between asset and domestic exchange rate
    // rhoEstarSSstar: correlation between asset and foreign exchange rate 

    // Foreign equity option struck in domestic currency
    // c($/share) = max(E($/yen) S*(yen/share) - X ($/share), 0)
    // p($/share) = max(X($/share) - E($/yen), 0)
    inline double CurrencyTranslatedOptionValueInDomesticCurrency(bool isCall, double X, double q, double r, double E, double Sstar, double T, double sigmaSstar, double sigmaE, double rhoESstar) {
        double sigmaESstar = std::sqrt(sigmaE*sigmaE + sigmaSstar*sigmaSstar + 2.0 * rhoESstar *sigmaE *sigmaSstar);
        double d1 = (std::log(E * Sstar / X) + (r - q + sigmaESstar * sigmaESstar / 2.0)*T ) / (sigmaESstar * std::sqrt(T));
        double d2 = d1 - sigmaESstar * std::sqrt(T);
        if (isCall) {
            double c = E*Sstar * std::exp(-q*T) * phi(d1) - X * std::exp(-r*T)*phi(d2);
            return c;
        } else {
            double p = X *std::exp(-r*T) * phi(-d2) - E*Sstar*std::exp(-q*T)*phi(-d1);
            return p;
        }
    }

    // i.e. JPY in the text p.227
    inline double CurrencyTranslatedOptionValueInForeignCurrency(bool isCall, double X, double q, double r, double Estar, double Sstar, double T, double sigmaSstar, double sigmaEstar, double rhoEstarSstar) {
        double sigmaEstarSstar = std::sqrt(sigmaEstar * sigmaEstar + sigmaSstar * sigmaSstar - 2.0 * rhoEstarSstar * sigmaEstar * sigmaSstar);
        double d1 = (std::log(Sstar / (Estar * X)) + (r - q - sigmaEstarSstar * sigmaEstarSstar / 2.0) * T) / ( sigmaEstarSstar * std::sqrt(T));
        double d2 = d1 - sigmaEstarSstar * std::sqrt(T);
        if (isCall) {
            double c = Sstar * std::exp( - q*T) * phi(d1) - Estar * X * std::exp( -r * T)*phi(d2);
            return c;
        } else {
            double p = Estar * X * std::exp(-r*T) * phi(-d2) - Sstar * std::exp(-q*T) * phi(-d1);
            return p;
        }
    }

    // fixed exchange rate foreign equity option (quanto) p.228
    // c($/share) = E_P($/yen) max(S*_(yen/share) - X*_(yen/share), 0)
    // p($/share) = E_P($/yen) max(X*_(yen/share) - S*_(yen/share), 0)
    // notations
    // Sstar = underlying asset price in foreign currency
    // X* = delivery price in foreign currency
    // r = domestic interest rate
    // rf = foreign interest rate
    // q = eq yield 
    // Ep = predetermined exchange rate specified in nuints of domestic currency per unit of foreign currency
    // Estar = spot exchange rate specified in units of foreign currency per unit of domestic currency
    // sigmaStar = volatility of the underlying asset
    // sigmaE = volatility of the domestic exchange rate
    // ? rho of Nikkei <-> $/yen
    // below is quoted in domestic currency
    inline double Quanto(bool isCall, double Ep, double S, double X, 
        double T, double r, double rf, double q,
        double vS, double vE, double rho 
    ) {
        double d1 = (std::log(S/X) + (rf - q - rho * vS * vE + vS*vS / 2.0)*T) / (vS*std::sqrt(T));
        double d2 = d1 - vS * std::sqrt(T);

        if (isCall) {
            return Ep * (S * std::exp((rf -r -q - rho * vS * vE) * T) * phi(d1)
                        - X * std::exp(-r * T) * phi(d2));
        } else {
            return Ep * (
                    X * std::exp(-r * T) * phi(-d2)
                    - S * std::exp((rf -r -q -rho * vS * vE) * T) * phi(-d1)
                );
        }
    }
}
