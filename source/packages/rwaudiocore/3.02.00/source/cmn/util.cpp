// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Util: conversions of linear gains to decibels and of linear pitches to cents.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj)
/// along EAAudioCore's util.cpp (a later version of the same code; this one has no asserts). The Skate 2 PDB file
/// list names source\cmn\util.cpp, and the ALPHA emission order of the bulk unit (timermanager.cpp < util.cpp <
/// veccsismutex.cpp) fits.

#include <math.h>
#include "rw/audio/core/system.h"
#include "rw/audio/core/util.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Converts a linear gain to decibels.
  \param gain  The linear gain.
  \return      20 log10(gain); DECIBEL_MIN for a gain at or below 0.
*/
// 0x831487D8
float Util::GainLinearToDb(float gain)
{
    // We have defined a magic decibel value to indicate true silence.
    if (gain <= LINEARGAIN_MIN)
    {
        return DECIBEL_MIN;
    }

    return 20.0f * log10f(gain);
}

/**
  \brief Converts a linear pitch ratio to cents (1/1200 octave) from unity pitch.
  \param pitch  The linear pitch.
  \return       1200 log2(pitch), as PITCHLINEARTOCENTSCONST * log10(pitch); CENTS_MIN for a pitch at or below
                LINEARPITCH_MIN.
*/
// 0x83148830
float Util::PitchLinearToCents(float pitch)
{
    // We have defined a magic cents value to indicate 0 pitch.
    if (pitch <= LINEARPITCH_MIN)
    {
        return CENTS_MIN;
    }

    // cents = 1200 * log(pitch) / log(2)
    return PITCHLINEARTOCENTSCONST * log10f(pitch);
}

} // namespace core
} // namespace audio
} // namespace rw
