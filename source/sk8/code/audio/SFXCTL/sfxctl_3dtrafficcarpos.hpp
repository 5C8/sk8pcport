// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The 3D position controller of traffic car sounds.

#ifndef AUDIO_SFXCTL_SFXCTL_3DTRAFFICCARPOS_HPP
#define AUDIO_SFXCTL_SFXCTL_3DTRAFFICCARPOS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxctl_3dobjpos.hpp"

namespace Sk8 {
namespace Audio {

/// 3D position controller that places a sound at a traffic car.
class SFXCTL_3DTrafficCarPos : public SFXCTL_3DObjPos
{
protected:
    static SndBase::TypeInfo s_TypeInfo;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C15E0
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXCTL_3DTrafficCarPos::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    // 0x82923580
    SFXCTL_3DTrafficCarPos()
    {
    }

    // 0x829235D0
    virtual ~SFXCTL_3DTrafficCarPos()
    {
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXCTL_SFXCTL_3DTRAFFICCARPOS_HPP
