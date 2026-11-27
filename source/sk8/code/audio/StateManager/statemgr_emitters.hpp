// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATEMGR_Emitter: the audio state manager of the world sound emitters.

#ifndef AUDIO_STATEMANAGER_STATEMGR_EMITTERS_HPP
#define AUDIO_STATEMANAGER_STATEMGR_EMITTERS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "statemgr_base.hpp"

namespace Sk8 {
namespace Audio {

class CSTATE_Base;

/// Audio state manager of the world sound emitters (main map state 6): hands out a free CSTATE_Emitter
/// for each emitter that starts.
class CSTATEMGR_Emitter : public CSTATEMGR_Base
{
protected:
    static CSTATEMGR_Base::StateInfo s_StateInfo;

public:
    virtual CSTATEMGR_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateManName() const;

    // 0x828C13F0
    static CSTATEMGR_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATEMGR_Emitter::s_StateInfo;
    }

    static CSTATEMGR_Base *CreateStateMan(unsigned int allocator);

    CSTATEMGR_Emitter();

    virtual ~CSTATEMGR_Emitter();

    virtual void EnterGamePlay();

    virtual CSTATE_Base *GetFreeState(void *ObjectPtr);
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATEMANAGER_STATEMGR_EMITTERS_HPP
