// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::EdgeDetector: rising and falling edge detection of a boolean signal.

#ifndef UTIL_EDGEDETECTOR_H
#define UTIL_EDGEDETECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/skater/tests/testscenario.h"
namespace Sk8 {

/// Remembers a boolean signal and its previous value: UpdateSignal shifts the signal in, and the rising or
/// falling edge is the change between the previous and the current value.
class EdgeDetector
{
    bool mSignal;
    bool mPreviousSignal;

public:
    EdgeDetector();

    void Reset(bool signal);

    void UpdateSignal(bool signal);

    bool GetSignal() const;

    bool GetPreviousSignal() const;

    bool GetRisingEdge() const;

    bool GetFallingEdge() const;
};

} // namespace Sk8

#endif // UTIL_EDGEDETECTOR_H
