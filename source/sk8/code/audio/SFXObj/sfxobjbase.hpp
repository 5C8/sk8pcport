// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SFXObjBase: base class of the game's sound-effect objects (SFXObj_*), with the dynamic mixer lookups they share.

#ifndef AUDIO_SFXOBJ_SFXOBJBASE_HPP
#define AUDIO_SFXOBJ_SFXOBJBASE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "audio/sndbase.hpp"

namespace Sk8 {
namespace Audio {

/// Base of the sound-effect objects (ambience, board, contacts, crowd, ...): a SndBase whose azimuth, pitch and
/// volume lookups read the corresponding output of a dynamic mixer (DMix) preset.
class SFXObjBase : public SndBase
{
public:
    SFXObjBase();

    virtual ~SFXObjBase();

protected:
    // 0x8290DCE0
    virtual int GetAzimuthFromMixer(int enumval)
    {
        return SndBase::GetDMixOutput(enumval, Nicotine::DMixIO::DMX_AZIM);
    }

    // 0x8290DCF0
    virtual int GetPitchFromMixer(int enumval)
    {
        return SndBase::GetDMixOutput(enumval, Nicotine::DMixIO::DMX_PITCH);
    }

    // 0x8290DD00
    virtual int GetVolumeFromMixer(int enumval)
    {
        return SndBase::GetDMixOutput(enumval, Nicotine::DMixIO::DMX_VOL);
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJBASE_HPP
