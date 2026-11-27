// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The 3D position controller of collision sounds.

#ifndef AUDIO_SFXCTL_SFXCTL_COLLISION_HPP
#define AUDIO_SFXCTL_SFXCTL_COLLISION_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxctl_3dobjpos.hpp"

namespace Sk8 {
namespace Audio {

/// 3D position controller that places a collision sound in 3D.
class SFXCTL_3DColPos : public SFXCTL_3DObjPos
{
protected:
    static SndBase::TypeInfo s_TypeInfo;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1500
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXCTL_3DColPos::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    // 0x82924568
    SFXCTL_3DColPos()
    {
    }

    // 0x829245B8
    virtual ~SFXCTL_3DColPos()
    {
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXCTL_SFXCTL_COLLISION_HPP
