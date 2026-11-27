// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The audio state of a collision: tick and the collision info its sound plays from.

#ifndef AUDIO_STATES_STATE_COLLISION_HPP
#define AUDIO_STATES_STATE_COLLISION_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "state_base.hpp"

namespace Sk8 {
namespace Audio {

// Defined in audio/music/musictasks.h, whose include chain is far heavier than this header:
// declared ahead (MSVC forward-declared enums) for tCollisionInfo.
enum eAudioMaterialTypes : int;
enum eCollisionLevel : int;

struct tCollisionInfo;

/// Audio state of a collision sound: the tick it happened on and the materials, severities, position
/// and volumes of the collision (tCollisionInfo).
class CSTATE_Collision : public CSTATE_Base
{
protected:
    static CSTATE_Base::StateInfo s_StateInfo;
private:
    unsigned int mTick;
    tCollisionInfo *mpCollisionInfo;

public:
    virtual CSTATE_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateName() const;

    // 0x828BF458
    static CSTATE_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATE_Collision::s_StateInfo;
    }

    static CSTATE_Base *CreateState(unsigned int allocator);

    CSTATE_Collision();

    virtual ~CSTATE_Collision();

    virtual void UpdateParams(float t);

    virtual void Attach(void *pAttachment);

    virtual bool Detach();

    // 0x829572F0
    unsigned int GetTick()
    {
        return mTick;
    }

    // 0x8291AD78
    tCollisionInfo *GetCollisionInfo()
    {
        return mpCollisionInfo;
    }
};

/// One collision for the audio: the two materials and severities, where it happened and the two volumes.
struct tCollisionInfo
{
    eAudioMaterialTypes material1;
    eAudioMaterialTypes material2;
    eCollisionLevel severity1;
    eCollisionLevel severity2;
    rw::math::vpu::Vector3 position;
    int volume1;
    int volume2;

    // 0x828BF450
    void Release()
    {
        delete this;
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATES_STATE_COLLISION_HPP
