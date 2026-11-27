// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Input::tRumbleInfo: one controller rumble setting (motor strengths and decay).

#ifndef SK8EXTERN_INPUT_RUMBLEINFO_H
#define SK8EXTERN_INPUT_RUMBLEINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/scalar.h"

namespace Sk8 {
namespace Input {

/// A rumble setting for the controller's two vibration motors (high and low frequency strength)
/// and how fast the vibration decays; the attribute type of the Attrib::Gen::rumble events.
struct tRumbleInfo
{
    float HighFreq;
    float LowFreq;
    float Decay;

    // 0x82A3A8C8
    tRumbleInfo(float high, float low, float decay)
    : HighFreq(high),
          LowFreq(low),
          Decay(decay)
    {
    }

    // 0x82A3A8E0
    void Set(float high, float low, float decay)
    {
        HighFreq = high;
        LowFreq = low;
        Decay = decay;
    }

    void Reset();

    /**
      \brief Whether both motor strengths are within SMALL_FLOAT of rhs (the decay is not compared).
      \param rhs  The strength to compare with.
      \return     True when HighFreq and LowFreq are both similar to rhs.
    */
    // 0x82A436C0
    bool operator==(const float rhs)
    {
        return rw::math::vpu::IsSimilar(HighFreq, rhs) && rw::math::vpu::IsSimilar(LowFreq, rhs);
    }

    bool operator==(const tRumbleInfo);

    // 0x82A437D8
    bool operator!=(const float rhs)
    {
        return !(*this == rhs);
    }

    bool operator!=(const tRumbleInfo);
};

} // namespace Input
} // namespace Sk8

#endif // SK8EXTERN_INPUT_RUMBLEINFO_H
