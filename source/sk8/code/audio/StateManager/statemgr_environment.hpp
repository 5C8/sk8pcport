// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATEMGR_Environment: the audio state manager of the world environment.

#ifndef AUDIO_STATEMANAGER_STATEMGR_ENVIRONMENT_HPP
#define AUDIO_STATEMANAGER_STATEMGR_ENVIRONMENT_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "statemgr_base.hpp"

namespace Sk8 {
namespace Audio {

/// Audio state manager of the world environment (main map state 2): owns the CSTATE_Environment.
class CSTATEMGR_Environment : public CSTATEMGR_Base
{
protected:
    static CSTATEMGR_Base::StateInfo s_StateInfo;

public:
    virtual CSTATEMGR_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateManName() const;

    // 0x828C1400
    static CSTATEMGR_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATEMGR_Environment::s_StateInfo;
    }

    static CSTATEMGR_Base *CreateStateMan(unsigned int allocator);

    CSTATEMGR_Environment();

    virtual ~CSTATEMGR_Environment();

    virtual void EnterGamePlay();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATEMANAGER_STATEMGR_ENVIRONMENT_HPP
