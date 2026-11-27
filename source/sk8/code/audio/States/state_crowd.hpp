// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The audio state of a crowd: its type, size, position and the challenge whose crowd tuning it uses.

#ifndef AUDIO_STATES_STATE_CROWD_HPP
#define AUDIO_STATES_STATE_CROWD_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "state_base.hpp"
#include "generated/attribsys/classes/challenges.h"

namespace Sk8 {
namespace Audio {

class SFXObj_Crowd;

/// Audio state of a crowd watching a challenge: crowd type and size, world position and the challenge
/// attributes the crowd tuning key comes from; SFXObj_Crowd plays it.
class CSTATE_Crowd : public CSTATE_Base
{
protected:
    static CSTATE_Base::StateInfo s_StateInfo;
private:
    eCrowdType mCrowdType;
    int mCrowdSize;
    rw::math::vpu::Vector3 mPosition;
    Attrib::Gen::challenges mChallengeAttrib;
    unsigned __int64 mCrowdKey;

public:
    virtual CSTATE_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateName() const;

    // 0x828B9808
    static CSTATE_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATE_Crowd::s_StateInfo;
    }

    static CSTATE_Base *CreateState(unsigned int allocator);

    CSTATE_Crowd();

    virtual ~CSTATE_Crowd();

    virtual void UpdateParams(float t);

    virtual void Attach(void *pAttachment);

    virtual bool Detach();

    // 0x829576C8
    void SetCrowdType(eCrowdType crowdType)
    {
        mCrowdType = crowdType;
    }

    // 0x829090D8
    eCrowdType GetCrowdType()
    {
        return mCrowdType;
    }

    // 0x829576D8
    void SetCrowdSize(int numSpectators)
    {
        mCrowdSize = numSpectators;
    }

    void SetChallengeKey(unsigned __int64);

    unsigned __int64 GetCrowdTuningKey();

    // 0x829090E8
    int GetCrowdSize()
    {
        return mCrowdSize;
    }

    // 0x829090F8
    void SetPosition(rw::math::vpu::Vector3 pos)
    {
        mPosition = pos;
    }

    // 0x82909110
    rw::math::vpu::Vector3 *GetPositionPtr()
    {
        return &mPosition;
    }

    SFXObj_Crowd *GetCrowdSFXObj();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATES_STATE_CROWD_HPP
