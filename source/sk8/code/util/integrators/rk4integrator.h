// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::RK4Integrator: fourth order Runge-Kutta integrator.

#ifndef UTIL_INTEGRATORS_RK4INTEGRATOR_H
#define UTIL_INTEGRATORS_RK4INTEGRATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "interfaces/iintegrator.h"

namespace Sk8 {

class IDifferentialEquation;

/// IIntegrator that steps the values of an IDifferentialEquation with the classic fourth order Runge-Kutta method
/// (slope buffers mK1 to mK4, scratch values mTempValues).
class RK4Integrator : public IIntegrator
{
    IDifferentialEquation *mDiffEq;
    unsigned int mNumParams;
    float *mValues;
    float *mTempValues;
    float *mK1;
    float *mK2;
    float *mK3;
    float *mK4;

public:
    RK4Integrator();

    virtual ~RK4Integrator();

    virtual void Init(float *values, const unsigned int numParams, IDifferentialEquation *diffEq, xcore::MemCategoryID memCategory);

    virtual float GetValue(const unsigned int index) const;

    virtual void Step(const float dT);
};

} // namespace Sk8

#endif // UTIL_INTEGRATORS_RK4INTEGRATOR_H
