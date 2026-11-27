// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::CSTATEMGR_Crowd: the state manager of the crowd sounds (crowd pods cheering the skaters).

#ifndef AUDIO_STATEMANAGER_STATEMGR_CROWD_HPP
#define AUDIO_STATEMANAGER_STATEMGR_CROWD_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "statemgr_base.hpp"
#include "generated/attribsys/classes/aud_crowds.h"
#include "audio/SFXObj/sfxobj_crowd.hpp"
namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Crowd;
class SFXObj_Crowd;

/// State manager of the crowds: starts and stops the crowd pods of a challenge (aud_crowds
/// attributes), attaches crowd states to them and plays crowd reactions to the skaters' scores.
class CSTATEMGR_Crowd : public CSTATEMGR_Base
{
protected:
    static CSTATEMGR_Base::StateInfo s_StateInfo;
private:
    Attrib::Gen::aud_crowds mAttribCrowds;
    eCrowdType mCrowdType;
    unsigned __int64 mChallengeKey;
    bool mStartCrowds;
    bool mStopCrowds;
    int mLargeCounter;
    int mSmallCounter;

public:
    virtual CSTATEMGR_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateManName() const;

    // 0x828B9838
    static CSTATEMGR_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATEMGR_Crowd::s_StateInfo;
    }

    static CSTATEMGR_Base *CreateStateMan(unsigned int allocator);

    CSTATEMGR_Crowd();

    virtual ~CSTATEMGR_Crowd();

    virtual void EnterGamePlay();

    virtual void UpdateParams(float t);

    virtual void ExitGamePlay();

    virtual CSTATE_Base *GetFreeState(void *ObjectPtr);

    void PlayCrowdSound(int skaterID, int score, int wipedOutScore, bool local);

    void StartCrowds(eCrowdType crowdType, unsigned __int64 challengeKey);

    bool StopCrowds();

    void InitCrowdCounters();

    int GetSmallCrowdCounter();

    int GetLargeCrowdCounter();

private:
    void CheckConfigVars();

    SFXObj_Crowd *GetCrowdPod(int index, CSTATE_Crowd *&crowdState);

    int GetAvailableCrowdPods(SFXObj_Crowd **crowdObjs, int maxCrowdObjs);

    CSTATE_Crowd *AttachCrowdPod(rw::math::vpu::Vector3 podPosition, int numSpectators, unsigned __int64);

    void DetachCrowdPod(CSTATE_Crowd *crowdState);

    void ForceStopCrowds();
};

/// A crowd pod: its position and number of spectators.
struct CrowdPodInfo
{
    rw::math::vpu::Vector3 podPos;
    int numSpectators;

    // 0x828CCCB8
    CrowdPodInfo(rw::math::vpu::Vector3 pos, int num)
    : podPos(pos),
      numSpectators(num)
    {
    }

    /// No pod: at the origin, no spectators.
    // 0x828CCC70
    CrowdPodInfo()
    : podPos(0.0f, 0.0f, 0.0f),
      numSpectators(0)
    {
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATEMANAGER_STATEMGR_CROWD_HPP
