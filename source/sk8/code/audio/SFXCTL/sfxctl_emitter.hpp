// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The 3D position controller of world emitter sounds.

#ifndef AUDIO_SFXCTL_SFXCTL_EMITTER_HPP
#define AUDIO_SFXCTL_SFXCTL_EMITTER_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxctl_3dobjpos.hpp"

namespace Sk8 {
namespace Audio {

/// 3D position controller that places a world sound emitter in 3D.
class SFXCTL_3DEmitterPos : public SFXCTL_3DObjPos
{
protected:
    static SndBase::TypeInfo s_TypeInfo;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1590
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXCTL_3DEmitterPos::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    // 0x82924A38
    SFXCTL_3DEmitterPos()
    {
    }

    // 0x82924A88
    virtual ~SFXCTL_3DEmitterPos()
    {
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXCTL_SFXCTL_EMITTER_HPP
