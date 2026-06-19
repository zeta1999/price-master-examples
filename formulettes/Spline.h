// SPDX-License-Identifier: Apache-2.0
// Copyright (c) Sibelius authors. Licensed under the Apache License, Version 2.0.
#pragma once
#include "Sibelius.h"

namespace Sibelius {
    inline void spline(float	x[], float	y[], int	n, float	yp1, float	ypn, float	y2[]){
        int	i,k;
        float	p,qn,sig,un,*u;

        std::vector<float> u_(n-1);
        u = &u_[0];

        if(yp1 > 0.99e30)
            y2[0] = u[0] = 0.0;
        else{
            y2[0] = -0.5;
            u[0] = (3.0/(x[1]-x[0]))*((y[1]-y[0])/(x[1]-x[0])-yp1);
        }
        for(i = 1; i < n-1; i++){
            sig = (x[i] - x[i-1])/(x[i+1] - x[i-1]);
            p = sig*y2[i-1] + 2.0;
            y2[i] = (sig - 1.0)/p;
            u[i] = (y[i+1] - y[i])/(x[i+1] - x[i]) - (y[i] - y[i-1])/(x[i] - x[i-1]);
            u[i] = (6.0*u[i]/(x[i+1] - x[i-1]) - sig*u[i-1])/p;
        }
        if(ypn > 0.99e30)
            qn = un = 0.0;
        else{
            qn = 0.5;
            un = (3.0/(x[n-1] - x[n-2]))*(ypn - (y[n-1] - y[n-2])/(x[n-1] - x[n-2]));
        }
        y2[n-1] = (un - qn*u[n-2])/(qn*y2[n-2] + 1.0);
        for(k = n-2; k >= 0; k--){
            y2[k] = y2[k]*y2[k+1] + u[k];
        }

        // free(u);
    } 

    inline void splint(float	xa[], float	ya[], float	y2a[], int	n, float	x, float	*y){
        int		klo,khi,k;
        float		h,b,a;
        //static 
        int	pklo=0,pkhi=1;

        /*
        Based on the assumption that sequential calls to this function are made
        with closely-spaced, steadily-increasing values of x, I first try using
        the same values of klo and khi as were used in the previous invocation.
        If that interval is no longer correct, I do a binary search for the
        correct interval.
        */
        if(xa[pklo] <= x && xa[pkhi] > x){
            klo = pklo;
            khi = pkhi;
        }
        else{
            klo = 0;
            khi = n - 1;
            while(khi - klo > 1){
            k = (khi + klo) >> 1;
            if(xa[k] > x) khi = k;
            else          klo = k;
            }
            pklo = klo;
            pkhi = khi;
        }

        h = xa[khi] - xa[klo];
        if(h == 0){
        //    fprintf(stderr,"-E- %s line %d: Bad xa input to function splint()\n",
        //            __FILE__,__LINE__);
        //    exit(EXIT_FAILURE);
            Sibelius::Error("bad xa input to function splint()");
        }
        a = (xa[khi] - x)/h;
        b = (x - xa[klo])/h;
        *y = a*ya[klo] + b*ya[khi] +
            ((a*a*a - a)*y2a[klo] + (b*b*b - b)*y2a[khi])*(h*h)/6.0;
    }
}