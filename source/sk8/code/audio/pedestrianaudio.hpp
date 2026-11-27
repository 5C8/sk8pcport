// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pedestrian speech helpers: conversions between speech event (SED) context flags and indices.

#ifndef AUDIO_PEDESTRIANAUDIO_HPP
#define AUDIO_PEDESTRIANAUDIO_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "audio/music/musictasks.h"   // SPCHType_LW_EventID
#include "rw/math/vpu/scalar.h"
#include "sndutils.h"

#include <math.h>
#include "livingworld/entity/pedestrian/pedestriancollisioninfo.h"
namespace Sk8 {
namespace Audio {
namespace Utils {

int ConvertSpeechEventToIndex(SPCHType_LW_EventID eventid);

// The SED contexts are bit flags: context index i is the enumerator 1 << i.

// 0x828B8630
inline int ConvertIndexToSedEnum(int index)
{
    return 1 << index;
}

// 0x828B8640
inline SPCHLWType_CharType_Context ConvertEnumToSed(int type)
{
    return static_cast<SPCHLWType_CharType_Context>(1 << type);
}

// 0x828B8650
inline SPCHLWType_Char_ID_Context ConvertIndexToCharIDContext(int index)
{
    return static_cast<SPCHLWType_Char_ID_Context>(1 << index);
}

/**
  \brief Converts a SED context flag back to its index (the inverse of ConvertIndexToSedEnum).
  \param type  Context flag (a power of two).
  \param max   Highest valid index.
  \return      floor(log2(type)), clamped to 0..max.
*/
// 0x829226C8
inline int ConvertSEDToIndex(int type, int max)
{
    // The logarithms and their quotient are rw::math::vpu VecFloats (the division is a vector reciprocal
    // times the dividend); floor takes the float value.
    return IntClamp((int)floor(rw::math::vpu::Log((float)type) / rw::math::vpu::Log(2.0f)), 0, max);
}

} // namespace Utils
} // namespace Audio
} // namespace Sk8

#endif // AUDIO_PEDESTRIANAUDIO_HPP
