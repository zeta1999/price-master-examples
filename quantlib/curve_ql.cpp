// SPDX-License-Identifier: Apache-2.0
//
// curve_ql — European option prices and discount factors under a NON-FLAT
// term structure, computed with QuantLib and printed as JSON.
//
// This is the external absolute reference for term-structure ("yield curve")
// pricing: the formulettes analytics are Haug-style (r, b) and flat-rate ONLY,
// so they cannot anchor a curve. QuantLib can.
//
// Conventions are pinned explicitly so that a disagreement with a consuming
// implementation is a REAL disagreement and not a day-count artefact:
//   * Day count Actual/365 Fixed with a NullCalendar, and every knot/expiry is
//     given in WHOLE DAYS, so QuantLib's timeFromReference() equals days/365
//     exactly and there is no day-count mismatch to explain away.
//   * The curve is QuantLib `DiscountCurve` = InterpolatedDiscountCurve<LogLinear>,
//     i.e. log-linear in the discount factor <=> piecewise-constant instantaneous
//     forward. A consumer interpolating linearly on ZERO RATES instead will
//     disagree away from the knots; that is a modelling difference, not a bug.
//   * A (reference date, DF = 1) knot is prepended, so the first segment is a
//     constant forward out of the origin. With extrapolation enabled the last
//     forward is held flat past the final knot.
//
// Usage:
//   curve_ql --s0 100 --k 105 --v 0.2 --expiry-days 547 \
//            --knot-days 182,365,730 --knot-zeros 0.01,0.02,0.035 \
//            --div-knot-days 365 --div-knot-zeros 0.015 \
//            --query-days 0,36,182,273,365,547,730,1825
//
// Zero rates are continuously compounded (Actual/365 Fixed), matching ours.

#include <ql/quantlib.hpp>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace QuantLib;

static std::vector<double> parse_list(const std::string& s) {
    std::vector<double> out;
    std::string cur;
    for (char c : s) {
        if (c == ',') {
            if (!cur.empty()) out.push_back(atof(cur.c_str()));
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) out.push_back(atof(cur.c_str()));
    return out;
}

// Build a log-linear-in-DF curve from (day offset, continuously-compounded
// zero) knots. DF_i = exp(-z_i * days_i/365), matching `Curve::from_zeros`.
static ext::shared_ptr<YieldTermStructure> build_curve(
    const Date& ref,
    const std::vector<double>& days,
    const std::vector<double>& zeros,
    const DayCounter& dc) {
    std::vector<Date> dates{ref};
    std::vector<DiscountFactor> dfs{1.0};
    for (Size i = 0; i < days.size(); ++i) {
        Date d = ref + static_cast<BigInteger>(days[i]) * Days;
        double t = days[i] / 365.0;
        dates.push_back(d);
        dfs.push_back(std::exp(-zeros[i] * t));
    }
    auto c = ext::make_shared<InterpolatedDiscountCurve<LogLinear>>(dates, dfs, dc);
    c->enableExtrapolation();
    return c;
}

int main(int argc, char** argv) {
    double s0 = 100.0, k = 105.0, v = 0.2, expiry_days = 547;
    std::string knot_days = "182,365,730", knot_zeros = "0.01,0.02,0.035";
    std::string div_days = "365", div_zeros = "0.015";
    std::string query_days = "0,36,182,273,365,547,730,1825";

    for (int i = 1; i < argc - 1; ++i) {
        std::string a = argv[i];
        const char* val = argv[i + 1];
        if      (a == "--s0")             { s0 = atof(val); ++i; }
        else if (a == "--k")              { k = atof(val); ++i; }
        else if (a == "--v")              { v = atof(val); ++i; }
        else if (a == "--expiry-days")    { expiry_days = atof(val); ++i; }
        else if (a == "--knot-days")      { knot_days = val; ++i; }
        else if (a == "--knot-zeros")     { knot_zeros = val; ++i; }
        else if (a == "--div-knot-days")  { div_days = val; ++i; }
        else if (a == "--div-knot-zeros") { div_zeros = val; ++i; }
        else if (a == "--query-days")     { query_days = val; ++i; }
    }

    DayCounter dc = Actual365Fixed();
    Calendar cal = NullCalendar();
    Date ref(15, June, 2026);
    Settings::instance().evaluationDate() = ref;

    auto disc = build_curve(ref, parse_list(knot_days), parse_list(knot_zeros), dc);
    auto divc = build_curve(ref, parse_list(div_days), parse_list(div_zeros), dc);

    Handle<YieldTermStructure> discH(disc), divH(divc);
    Handle<Quote> spotH(ext::make_shared<SimpleQuote>(s0));
    Handle<BlackVolTermStructure> volH(
        ext::make_shared<BlackConstantVol>(ref, cal, v, dc));

    auto process = ext::make_shared<BlackScholesMertonProcess>(spotH, divH, discH, volH);
    auto engine = ext::make_shared<AnalyticEuropeanEngine>(process);

    Date expiry = ref + static_cast<BigInteger>(expiry_days) * Days;
    auto exercise = ext::make_shared<EuropeanExercise>(expiry);

    EuropeanOption call(ext::make_shared<PlainVanillaPayoff>(Option::Call, k), exercise);
    EuropeanOption put(ext::make_shared<PlainVanillaPayoff>(Option::Put, k), exercise);
    call.setPricingEngine(engine);
    put.setPricingEngine(engine);

    double T = expiry_days / 365.0;

    printf("{\n");
    printf("  \"s0\": %.17g,\n", s0);
    printf("  \"strike\": %.17g,\n", k);
    printf("  \"sigma\": %.17g,\n", v);
    printf("  \"expiry_days\": %.17g,\n", expiry_days);
    printf("  \"expiry\": %.17g,\n", T);
    printf("  \"call\": %.17g,\n", call.NPV());
    printf("  \"put\": %.17g,\n", put.NPV());
    // The forward QuantLib actually used, so a mismatch can be localised to the
    // curve layer vs the option layer.
    printf("  \"forward\": %.17g,\n", s0 * divc->discount(T) / disc->discount(T));
    printf("  \"df_expiry\": %.17g,\n", disc->discount(T));

    auto qd = parse_list(query_days);
    printf("  \"query_days\": [");
    for (Size i = 0; i < qd.size(); ++i) printf("%s%.17g", i ? ", " : "", qd[i]);
    printf("],\n");
    printf("  \"query_ts\": [");
    for (Size i = 0; i < qd.size(); ++i) printf("%s%.17g", i ? ", " : "", qd[i] / 365.0);
    printf("],\n");
    printf("  \"df\": [");
    for (Size i = 0; i < qd.size(); ++i)
        printf("%s%.17g", i ? ", " : "", disc->discount(qd[i] / 365.0));
    printf("],\n");
    // -log(DF) is our `integral(t)`; emit it directly so the comparison does not
    // have to invert an exponential on the Python side.
    printf("  \"minus_log_df\": [");
    for (Size i = 0; i < qd.size(); ++i)
        printf("%s%.17g", i ? ", " : "", -std::log(disc->discount(qd[i] / 365.0)));
    printf("]\n");
    printf("}\n");
    return 0;
}
