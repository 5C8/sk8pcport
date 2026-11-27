// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATEMGR_Main: the audio state manager of the game as a whole.

#ifndef AUDIO_STATEMANAGER_STATEMGR_MAIN_HPP
#define AUDIO_STATEMANAGER_STATEMGR_MAIN_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "statemgr_base.hpp"
#include "audio/StateManager/statemgr_environment.hpp"
namespace Sk8 {
namespace Audio {

/// Audio state manager of the game as a whole (main map state 0): owns the CSTATE_Main.
class CSTATEMGR_Main : public CSTATEMGR_Base
{
protected:
    static CSTATEMGR_Base::StateInfo s_StateInfo;

public:
    virtual CSTATEMGR_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateManName() const;

    // 0x828C1410
    static CSTATEMGR_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATEMGR_Main::s_StateInfo;
    }

    static CSTATEMGR_Base *CreateStateMan(unsigned int allocator);

    CSTATEMGR_Main();

    virtual ~CSTATEMGR_Main();

    virtual void Initialize(eMAINMAPSTATES m_eStateType);
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATEMANAGER_STATEMGR_MAIN_HPP
