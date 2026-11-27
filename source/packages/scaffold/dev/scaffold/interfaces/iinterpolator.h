// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Math::IInterpolator, the interface of the scalar interpolators (cubic, decelerate, linear, S-curve).

#ifndef SCAFFOLD_INTERFACES_IINTERPOLATOR_H
#define SCAFFOLD_INTERFACES_IINTERPOLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Math {

/// A scalar interpolation curve: blends two values by an amount in [0, 1].
class IInterpolator
{
public:
    virtual float Interpolate(const float paramIn1, const float paramIn2, const float amount) = 0;

    // 0x82965DB0
    virtual ~IInterpolator()
    {
    }
};

} // namespace Math

#endif // SCAFFOLD_INTERFACES_IINTERPOLATOR_H
