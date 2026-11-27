// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATEMGR_Collision: the audio state manager of the collision sounds.

#ifndef AUDIO_STATEMANAGER_STATEMGR_COLLISION_HPP
#define AUDIO_STATEMANAGER_STATEMGR_COLLISION_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "statemgr_base.hpp"
#include "audio/SFXObj/sfxobj_playerspeech.hpp"
namespace Sk8 {
namespace Audio {

class CSTATE_Base;

/// Audio state manager of the collision sounds (main map state 3): hands out a free CSTATE_Collision
/// for each new collision.
class CSTATEMGR_Collision : public CSTATEMGR_Base
{
protected:
    static CSTATEMGR_Base::StateInfo s_StateInfo;

public:
    virtual CSTATEMGR_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateManName() const;

    // 0x828C13E0
    static CSTATEMGR_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATEMGR_Collision::s_StateInfo;
    }

    static CSTATEMGR_Base *CreateStateMan(unsigned int allocator);

    CSTATEMGR_Collision();

    virtual ~CSTATEMGR_Collision();

    virtual void EnterGamePlay();

    virtual CSTATE_Base *GetFreeState(void *ObjectPtr);
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATEMANAGER_STATEMGR_COLLISION_HPP
