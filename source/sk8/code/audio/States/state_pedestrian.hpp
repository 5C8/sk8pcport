// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The audio state of a pedestrian: its speech and foley state (PedAudioState).

#ifndef AUDIO_STATES_STATE_PEDESTRIAN_HPP
#define AUDIO_STATES_STATE_PEDESTRIAN_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "audio/StateManager/statemgr_pedestrian.hpp"
#include "util/globalattributecollection.h"
#include "scaffold/util/singletonholder.h"

namespace Sk8 {
namespace Audio {

/// Audio state of a pedestrian: identity, speech and character type, shoe and clothing types, motion
/// and what its sounds may play (PedAudioState).
class CSTATE_Pedestrian : public CSTATE_Base
{
protected:
    static CSTATE_Base::StateInfo s_StateInfo;
private:
    PedAudioState mState;

public:
    virtual CSTATE_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateName() const;

    // 0x828C13B0
    static CSTATE_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATE_Pedestrian::s_StateInfo;
    }

    static CSTATE_Base *CreateState(unsigned int allocator);

    CSTATE_Pedestrian();

    virtual ~CSTATE_Pedestrian();

    virtual void UpdateParams(float t);

    virtual void Attach(void *pAttachment);

    virtual bool Detach();

    void SetSpeed(float speed)
    {
        mState.speed = speed;
    }

    void SetDistance(float dist)
    {
        mState.distance = dist;
    }

    void SetAudioState(ePedestrianAudioState state)
    {
        mState.state = state;
    }

    void SetLeftFootTouching(bool val)
    {
        mState.isLeftFootTouching = val;
    }

    void SetRightFootTouching(bool val)
    {
        mState.isRightFootTouching = val;
    }

    void SetIsJogging(bool val)
    {
        mState.isJog = val;
    }

    void SetAllowedToPlaySFX(bool val)
    {
        mState.playSfx = val;
    }

    void SetAllowedToPlaySpeech(bool val)
    {
        mState.playSpeech = val;
    }

    void SetWasInCollisionWithPlayer(bool val)
    {
        mState.wasPlayerCollision = val;
    }

    float GetDistance()
    {
        return mState.distance;
    }

    /// Speech distance class of the pedestrian: far beyond aud_pedestrian Speech_Distance, else near.
    // 0x8292B938
    SPCHLWType_Distance GetSEDDistance()
    {
        const Sk8::GlobalAttributeCollection &globalAttributes = SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> >::Get();

        if (mState.distance > globalAttributes.aud_pedestrian_default->Speech_Distance())
            return kSPCHLW_Distance_Far;
        return kSPCHLW_Distance_Near;
    }

    unsigned int GetPedestrianID()
    {
        return mState.pedestrianID;
    }

    SPCHLWType_CharType_Context GetPedestrianType()
    {
        return mState.type;
    }

    SPCHLWType_Pro_ID_ GetPedestrianMarqueeType()
    {
        return mState.proID;
    }

    ePedestrianAudioState GetAudioState()
    {
        return mState.state;
    }

    SPCHLWType_Char_ID_Context GetSpeechId()
    {
        return mState.charSpchId;
    }

    ePedestrianShoeType GetShoeType()
    {
        return mState.shoetype;
    }

    ePedestrianClothType GetClothingType()
    {
        return mState.clothtype;
    }

    float GetPedestrianSpeed()
    {
        return mState.speed;
    }

    bool GetAllowedToPlaySFX()
    {
        return mState.playSfx;
    }

    bool GetAllowedToPlaySpeech()
    {
        return mState.playSpeech;
    }

    bool GetIsLeftFootTouching()
    {
        return mState.isLeftFootTouching;
    }

    bool GetIsRightFootTouching()
    {
        return mState.isRightFootTouching;
    }

    bool GetIsJogging()
    {
        return mState.isJog;
    }

    bool GetWasInCollisionWithPlayer()
    {
        return mState.wasPlayerCollision;
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATES_STATE_PEDESTRIAN_HPP
