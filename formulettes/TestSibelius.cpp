// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#include "TestSibelius.h"
//#include "TestJsonAPI.h"
//#include "TestVolToolsAPI.h"
#include "TestBlackScholes.h"
//#include "TestParsing.h"
#include "TestSpline.h"
//#include "TestCalendar.h"
//#include "TestChaiScript.h"
//#include "TestMatrix.h"
//#include "TestPDE1D.h"
//#include "TestLocalVol.h"
//#include "TestVolToolsUtils.h"
//#include "TestBridge.h"
#include "TestQuantoAnalytics.h"
#include "TestBasketAnalytics.h"
//#include "TestMC.h"

#include "Enum.h"
//#include "VolToolsAPI.h"
//#include "Config.h"
//#include "Calendar.h"

// #include "Linq.h"
// #include "Ubik.h" <= later
#include <stdio.h>
//#include <lbfgs.h>
//#include <cppad/cppad.hpp>
//#include <optim.hpp>
// Only when the build actually enabled OpenMP: the `#pragma omp` in
// TestSibelius.h degrade to serial without it, but omp_set_*() are real symbols
// that need libgomp, so referencing them unconditionally breaks the link on a
// non-OpenMP build (e.g. plain g++ on Linux, which is what ci.sh uses).
#ifdef _OPENMP
#include <omp.h>
#endif

namespace {
    struct init {
        inline init() {
//            TestJsonAPI::link();
//            TestVolToolsAPI::link();
////            VolToolsAPI::link();
        }
    } _init;
}


namespace {
    struct tape_size { size_t n_var; size_t n_op; };

    template <class Vector> void fun(
        const Vector& x, Vector& y, tape_size& before, tape_size& after
    )
    {   typedef typename Vector::value_type scalar;

        // phantom variable with index 0 and independent variables
        // begin operator, independent variable operators and end operator
        before.n_var = 1 + x.size(); before.n_op  = 2 + x.size();
        after.n_var  = 1 + x.size(); after.n_op   = 2 + x.size();

        // operators that are identical, and that will be made part of the
        // cumulative summation. Make sure do not replace second variable
        // using the first and then remove the first as part of the
        // cumulative summation.
        scalar first  = x[0] + x[1];
        scalar second = x[0] + x[1];
        before.n_var += 2; before.n_op  += 2;
        after.n_var  += 0; after.n_op   += 0;

        // test that subtractions are also included in cumulative summations
        scalar third = x[1] - 2.0;
        before.n_var += 1; before.n_op  += 1;
        after.n_var  += 0; after.n_op   += 0;

        // the finial summation is converted to a cumulative summation
        // the other is removed.
        scalar csum = first + second + third;
        before.n_var += 2; before.n_op  += 2;
        after.n_var  += 1; after.n_op   += 1;

        // results for this operation sequence
        y[0] = csum;
        before.n_var += 0; before.n_op  += 0;
        after.n_var  += 0; after.n_op   += 0;
    }
}

#if 0
bool cumulative_sum(void)
{   bool ok = true;
    using CppAD::AD;
    using CppAD::NearEqual;
    double eps10 = 10.0 * std::numeric_limits<double>::epsilon();

    // domain space vector
    size_t n  = 2;
    CPPAD_TESTVECTOR(AD<double>) ax(n);
    ax[0] = 0.5;
    ax[1] = 1.5;

    // declare independent variables and start tape recording
    CppAD::Independent(ax);

    // range space vector
    size_t m = 1;
    CPPAD_TESTVECTOR(AD<double>) ay(m);
    tape_size before, after;
    fun(ax, ay, before, after);

    // create f: x -> y and stop tape recording
    CppAD::ADFun<double> f(ax, ay);
    ok &= f.size_var() == before.n_var;
    ok &= f.size_op()  == before.n_op;

    // Optimize the operation sequence
    f.optimize();
    ok &= f.size_var() == after.n_var;
    ok &= f.size_op()  == after.n_op;

    // Check result for a zero order calculation for a different x,
    CPPAD_TESTVECTOR(double) x(n), y(m), check(m);
    x[0] = 0.75;
    x[1] = 2.25;
    y    = f.Forward(0, x);
    fun(x, check, before, after);
    ok  &= CppAD::NearEqual(y[0], check[0], eps10, eps10);

    return ok;
}

SIBELIUS_API0(std::function<uint8_t()>, "", anInt8) {
    return std::any(uint8_t(1));
}

SIBELIUS_API1(std::function< Sibelius::TypeSystem::A( Sibelius::TypeSystem::A )>, "(numeric A)", aT, a) {
    return a;
}

#endif

SIBELIUSTEST(Test01) {
    Sibelius::Log("Test01");
    //Toutates::Error("boo");
}

SIBELIUSTEST(Test02) {

}

SIBELIUSTEST(Test03) {
#if 0    
    SibeliusAssert(cumulative_sum());
#endif
}

#if 0
namespace {
class objective_function
{
protected:
    lbfgsfloatval_t *m_x;

public:
    objective_function() : m_x(NULL)
    {
    }

    virtual ~objective_function()
    {
        if (m_x != NULL) {
            lbfgs_free(m_x);
            m_x = NULL;
        }
    }

    int run(int N)
    {
        lbfgsfloatval_t fx;
        lbfgsfloatval_t *m_x = lbfgs_malloc(N);

        if (m_x == NULL) {
            printf("ERROR: Failed to allocate a memory block for variables.\n");
            return 1;
        }

        /* Initialize the variables. */
        for (int i = 0;i < N;i += 2) {
            m_x[i] = -1.2;
            m_x[i+1] = 1.0;
        }

        /*
            Start the L-BFGS optimization; this will invoke the callback functions
            evaluate() and progress() when necessary.
         */
        int ret = lbfgs(N, m_x, &fx, _evaluate, _progress, this, NULL);

        /* Report the result. */
        printf("L-BFGS optimization terminated with status code = %d\n", ret);
        printf("  fx = %f, x[0] = %f, x[1] = %f\n", fx, m_x[0], m_x[1]);
        
        lbfgs_free(m_x);
        return ret;
    }

protected:
    static lbfgsfloatval_t _evaluate(
        void *instance,
        const lbfgsfloatval_t *x,
        lbfgsfloatval_t *g,
        const int n,
        const lbfgsfloatval_t step
        )
    {
        return reinterpret_cast<objective_function*>(instance)->evaluate(x, g, n, step);
    }

    lbfgsfloatval_t evaluate(
        const lbfgsfloatval_t *x,
        lbfgsfloatval_t *g,
        const int n,
        const lbfgsfloatval_t step
        )
    {
        lbfgsfloatval_t fx = 0.0;

        for (int i = 0;i < n;i += 2) {
            lbfgsfloatval_t t1 = 1.0 - x[i];
            lbfgsfloatval_t t2 = 10.0 * (x[i+1] - x[i] * x[i]);
            g[i+1] = 20.0 * t2;
            g[i] = -2.0 * (x[i] * g[i+1] + t1);
            fx += t1 * t1 + t2 * t2;
        }
        return fx;
    }

    static int _progress(
        void *instance,
        const lbfgsfloatval_t *x,
        const lbfgsfloatval_t *g,
        const lbfgsfloatval_t fx,
        const lbfgsfloatval_t xnorm,
        const lbfgsfloatval_t gnorm,
        const lbfgsfloatval_t step,
        int n,
        int k,
        int ls
        )
    {
        return reinterpret_cast<objective_function*>(instance)->progress(x, g, fx, xnorm, gnorm, step, n, k, ls);
    }

    int progress(
        const lbfgsfloatval_t *x,
        const lbfgsfloatval_t *g,
        const lbfgsfloatval_t fx,
        const lbfgsfloatval_t xnorm,
        const lbfgsfloatval_t gnorm,
        const lbfgsfloatval_t step,
        int n,
        int k,
        int ls
        )
    {
        printf("Iteration %d:\n", k);
        printf("  fx = %f, x[0] = %f, x[1] = %f\n", fx, x[0], x[1]);
        printf("  xnorm = %f, gnorm = %f, step = %f\n", xnorm, gnorm, step);
        printf("\n");
        return 0;
    }
};

}

#define N   100
SIBELIUSTEST(Test04) {
    objective_function obj;
    auto status = obj.run(N);
    Sibelius::Log("lbfgs status", status);
    SibeliusAssert(status == 0);
}

namespace {
    double ackley_fn(const arma::vec& vals_inp, arma::vec* grad_out, void* opt_data)
    {
        const double x = vals_inp(0);
        const double y = vals_inp(1);
        const double pi = arma::datum::pi;

        double obj_val = -20*std::exp( -0.2*std::sqrt(0.5*(x*x + y*y)) ) - std::exp( 0.5*(std::cos(2*pi*x) + std::cos(2*pi*y)) ) + 22.718282L;
        return obj_val;
    }
}

SIBELIUSTEST(Test05) {
    arma::vec x = arma::ones(2,1) + 1.0; // (2,2)
    bool success = optim::de(x,ackley_fn,nullptr);
    SibeliusAssert(success);
}

SIBELIUSTEST(TestLinqAny) {
    Sibelius::Log("TestLinqAny");
    std::vector<int> src = {1,2,3};
    auto rng = Linq::From(src);
    SibeliusAssert(rng.Any());
    SibeliusAssert(rng.Any([](int a){ return a ==1;  }));
    SibeliusAssert(!rng.Any([](int a){ return a == 0;  }));
}

SIBELIUSTEST(TestLinqAverage) {
    Sibelius::Log("TestLinqAverage");
    std::vector<int> src = {1,2,3};
    auto rng = Linq::From(src);
    double a = rng.Average<double>();
    Sibelius::Log("a", a);
    SibeliusAssert((std::to_string(a) == "2.000000"));
}

SIBELIUSTEST(TestLinqConcat) {
    Sibelius::Log("TestLinqConcat");
    int src1[] = { 1, 2, 3, 4, 5 };
	int src2[] = { 6, 7, 8, 9 };

	std::vector<int> ans = { 1, 2, 3, 4, 5, 6, 7, 8, 9 };

	auto rng1 = Linq::From(src1);
	auto rng2 = Linq::From(src2);
    auto dst = rng1.Concat(rng2);
    auto dstfinal = dst.ToVector();

    SibeliusAssert(dstfinal.size() == ans.size());
    for(unsigned i=0; i<ans.size(); ++i) {
        SibeliusAssert(ans[i] == dstfinal[i]);
    }
}
// https://github.com/utilForever/CppLinq/blob/master/Sources/ContainsTest.cpp etc.
SIBELIUSTEST(TestLinqContains) {
    Sibelius::Log("TestLinqContains");
    std::vector<int> src = { 1, 2, 3 };

	auto rng = Linq::From(src);

	SibeliusAssert(rng.Contains(1));
	SibeliusAssert(rng.Contains(2));
	SibeliusAssert(rng.Contains(3));

	SibeliusAssert(!rng.Contains(0));
    SibeliusAssert(!rng.Contains(4));
}
#endif

namespace {
    struct Foobar {
        int a;
        double b;
    };
}

/* SIBELIUSTEST(TestUbiq) {
    Sibelius::Log("TestUbiq");
    auto x = Ubiq::fields_count<Foobar>();
    Sibelius::Log("ubiq", x);
    SibeliusAssert(x == 2);
    auto f = Foobar{1,3.14};
    auto xx = Ubiq::tie_as_tuple(f);
    double e2 = Ubiq::get<1>(xx);
    Sibelius::Log("ubiq", e2);
    SibeliusAssert((std::to_string(e2) == "3.140000"));
} */

namespace {
    SIBELIUS_ENUM(Toto, ta, tb, tc);
    SIBELIUS_ENUM_INSTANTIATE(Toto);
}

SIBELIUSTEST(TestEnum01) {
    SibeliusAssert(std::string(TotoToString(Toto::tb)) == "tb");
    SibeliusAssert(StringToToto("tc") == Toto::tc);
}

int main(int argc, char *argv[]) {
   // Sibelius::InitCalendar();
   // Sibelius::ReadConfig();
#ifdef _OPENMP
    omp_set_dynamic(1);
    omp_set_nested(1);
#endif
	/* argc = 2;
	char* argv2[] = { "", "TestVolToolsAPI04" };
	argv = argv2; */

    if (argc == 2) {
        if (!Sibelius::TestRepo::RunTests(argv[1])) {
            Sibelius::Log("Failure");
            return -1;
        } else {
            Sibelius::Log("[final] Test Success");
        }
    } else {
        if (!Sibelius::TestRepo::RunTests("")) {
            Sibelius::Log("Failure");
            return -1;
        } else {
            Sibelius::Log("[final] Test Success");
        }        
    }
    Sibelius::Log("all done");
    return 0;
}