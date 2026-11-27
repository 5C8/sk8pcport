// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::IDifferentialEquation: interface of a system of differential equations.

#ifndef INTERFACES_IDIFFERENTIALEQUATION_H
#define INTERFACES_IDIFFERENTIALEQUATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "camera/controllers/game/grinddetector.h"
namespace Sk8 {

/// Interface of a system of differential equations for the IIntegrator: Calculate fills in the derivatives
/// of the current values.
class IDifferentialEquation
{
public:
    virtual ~IDifferentialEquation();

    virtual void Calculate(const float *values, float *derivatives, const unsigned int count) = 0;
};

} // namespace Sk8

#endif // INTERFACES_IDIFFERENTIALEQUATION_H
