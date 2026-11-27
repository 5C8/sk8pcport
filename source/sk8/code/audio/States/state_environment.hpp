// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATE_Environment: the audio state of the world environment.

#ifndef AUDIO_STATES_STATE_ENVIRONMENT_HPP
#define AUDIO_STATES_STATE_ENVIRONMENT_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "state_base.hpp"

namespace Sk8 {
namespace Audio {

/// Audio state of the world environment (main map state 2): the ambience SFX object; adds nothing
/// to CSTATE_Base.
class CSTATE_Environment : public CSTATE_Base
{
protected:
    static CSTATE_Base::StateInfo s_StateInfo;

public:
    virtual CSTATE_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateName() const;

    // 0x828C1390
    static CSTATE_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATE_Environment::s_StateInfo;
    }

    static CSTATE_Base *CreateState(unsigned int allocator);

    CSTATE_Environment();

    virtual ~CSTATE_Environment();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATES_STATE_ENVIRONMENT_HPP
