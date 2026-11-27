// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXCTL: base class of the sound-effect controllers.

#ifndef AUDIO_SFXCTL_SFXCTL_HPP
#define AUDIO_SFXCTL_SFXCTL_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "audio/sndbase.hpp"

namespace Sk8 {
namespace Audio {

/// Base of the sound-effect controllers (3D object position, player, pedestrian and traffic car
/// physics): a SndBase with its own run-time type info (s_TypeInfo, no create function).
class SFXCTL : public SndBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    static SndBase::TypeInfo *GetStaticTypeInfo();

    SFXCTL();

    virtual ~SFXCTL();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXCTL_SFXCTL_HPP
