// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::CSTATE_Emitter: the audio state of a world sound emitter, and tEmitterInfo, the
/// emitter description it is attached with.

#ifndef AUDIO_STATES_STATE_EMITTER_HPP
#define AUDIO_STATES_STATE_EMITTER_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "state_base.hpp"
#include "audio/music/musictasks.h"

namespace Sk8 {
namespace Audio {

/// A sound emitter placed in the world: its AEMS sound, how its volume and azimuth are driven,
/// when it expires and where it is. The emitter system allocates one per emitter ("tEmitterInfo")
/// and attaches it to a CSTATE_Emitter.
struct tEmitterInfo
{
    int aemsID;
    eVolState volState;
    float vol;
    eAzimState azimState;
    int azimuth;
    bool expire;
    float timeout;
    rw::math::vpu::Vector3 position;

    /// Resets to the defaults: no sound, random volume state at full volume, external azimuth,
    /// expiring after 10 seconds, at the origin.
    // 0x828CCF10
    void Init()
    {
        aemsID = 0;
        volState = eVolState_Random;
        vol = 1.0f;
        azimState = eAzimState_External;
        azimuth = 0;
        expire = true;
        timeout = 10.0f;
        position = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    }

    // 0x828BB848
    void Release()
    {
        delete this;
    }
};

/// The audio state of a world sound emitter: the tEmitterInfo it was attached with.
class CSTATE_Emitter : public CSTATE_Base
{
protected:
    static CSTATE_Base::StateInfo s_StateInfo;
private:
    tEmitterInfo *mpEmitterInfo;

public:
    virtual CSTATE_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateName() const;

    // 0x828BB850
    static CSTATE_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATE_Emitter::s_StateInfo;
    }

    static CSTATE_Base *CreateState(unsigned int allocator);

    CSTATE_Emitter();

    virtual ~CSTATE_Emitter();

    virtual void Attach(void *pAttachment);

    virtual bool Detach();

    // 0x828BB860
    tEmitterInfo *GetEmitterInfo()
    {
        return mpEmitterInfo;
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATES_STATE_EMITTER_HPP
