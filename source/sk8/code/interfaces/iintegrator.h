// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::IIntegrator: interface of the numerical integrators.

#ifndef INTERFACES_IINTEGRATOR_H
#define INTERFACES_IINTEGRATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/memory.h"
#include "interfaces/idifferentialequation.h"

namespace Sk8 {

class IDifferentialEquation;

/// Interface of an integrator of a system of differential equations (IDifferentialEquation): Init binds the
/// initial values and the equation, Step advances the values by a time step, GetValue reads one value.
/// RK4Integrator implements it.
class IIntegrator
{
public:
    virtual ~IIntegrator();

    virtual void Init(float *values, const unsigned int numParams, IDifferentialEquation *diffEq, xcore::MemCategoryID memCategory) = 0;

    virtual float GetValue(const unsigned int index) const = 0;

    virtual void Step(const float dT) = 0;
};

} // namespace Sk8

#endif // INTERFACES_IINTEGRATOR_H
