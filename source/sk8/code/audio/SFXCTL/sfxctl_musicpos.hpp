// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The 3D position controller of positional music.

#ifndef AUDIO_SFXCTL_SFXCTL_MUSICPOS_HPP
#define AUDIO_SFXCTL_SFXCTL_MUSICPOS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxctl_3dobjpos.hpp"

namespace Sk8 {
namespace Audio {

/// 3D position controller that places a music source in 3D.
class SFXCTL_MusicPos : public SFXCTL_3DObjPos
{
protected:
    static SndBase::TypeInfo s_TypeInfo;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1640
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXCTL_MusicPos::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    // 0x829247D0
    SFXCTL_MusicPos()
    {
    }

    // 0x82924820
    virtual ~SFXCTL_MusicPos()
    {
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXCTL_SFXCTL_MUSICPOS_HPP
