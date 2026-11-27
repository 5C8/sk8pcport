// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The 3D position controller of crowd sounds.

#ifndef AUDIO_SFXCTL_SFXCTL_CROWD_HPP
#define AUDIO_SFXCTL_SFXCTL_CROWD_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxctl_3dobjpos.hpp"

namespace Sk8 {
namespace Audio {

/// 3D position controller that places a crowd sound in 3D.
class SFXCTL_3DCrowdPos : public SFXCTL_3DObjPos
{
protected:
    static SndBase::TypeInfo s_TypeInfo;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828B9818
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXCTL_3DCrowdPos::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    // 0x82922B18
    SFXCTL_3DCrowdPos()
    {
    }

    // 0x82922B68
    virtual ~SFXCTL_3DCrowdPos()
    {
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXCTL_SFXCTL_CROWD_HPP
