// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATE_Main: the audio state of the game as a whole.

#ifndef AUDIO_STATES_STATE_MAIN_HPP
#define AUDIO_STATES_STATE_MAIN_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "state_base.hpp"

namespace Sk8 {
namespace Audio {

/// Audio state of the game as a whole (main map state 0): the global SFX objects (announcer, music,
/// master, camera man, reverb, NIS, pause, speech); adds nothing to CSTATE_Base.
class CSTATE_Main : public CSTATE_Base
{
protected:
    static CSTATE_Base::StateInfo s_StateInfo;

public:
    virtual CSTATE_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateName() const;

    // 0x828C13A0
    static CSTATE_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATE_Main::s_StateInfo;
    }

    static CSTATE_Base *CreateState(unsigned int allocator);

    CSTATE_Main();

    virtual ~CSTATE_Main();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATES_STATE_MAIN_HPP
