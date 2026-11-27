// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::VisualDirector::VDWriter: gathers the simulation state the visual styles need and writes it to the replay data.

#ifndef PRESENTATION_VISUALDIRECTOR_VDWRITER_H
#define PRESENTATION_VISUALDIRECTOR_VDWRITER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vddata.h"
#include "challenge/visualindicatormanager.h"
#include "EASTL/array.h"
#include "EASTL/fixed_vector.h"
#include "eventsys/runtime/hermes.h"
#include "generated/attribsys/classes/visualtreatments_bail.h"
#include "generated/attribsys/classes/visualtreatments_challengeobjectives.h"
#include "generated/attribsys/classes/visualtreatments_funmeter.h"
#include "generated/attribsys/classes/visualtreatments_personalbests.h"
#include "util/debuggraphsignal.h"

namespace DataSystem {

class DataProvider;

} // namespace DataSystem

namespace Sk8 {

class Actor;
namespace BE {

class TricksBackEnd;

} // namespace BE

class Simulation;

} // namespace Sk8

class cMsgChallengeObjectiveComplete;
class cMsgOutOfBoundaryAmount;
class cMsgWinChallenge;

namespace Sk8 {
namespace VisualDirector {

/// Simulation side of the visual director: each frame it collects fun meter, bail, out of bounds, challenge
/// indicator (gates, boundaries, sign-ups, obstacles) and personal best data into the replay stream.
class VDWriter
{
    typedef eastl::fixed_vector<VDWriter_TransformInfo,16,0,eastl::allocator> tTransforms;
    typedef eastl::fixed_vector<VDWriter_Signup,16,0,eastl::allocator> tSignups;
    typedef eastl::fixed_vector<VD_BoxInfo,16,0,eastl::allocator> tBoxInfos;
public:
    /// Fun meter state carried between frames.
    struct FunMeter
    {
        float mLastMultiplierValue;
        float mLastInputSpeedValue;
        float mInputMeter;

        // 0x82E842E0
        FunMeter()
        : mLastMultiplierValue(0.0f),
          mLastInputSpeedValue(0.0f),
          mInputMeter(0.0f)
        {
        }
    };

    /// Head impact state of the current bail.
    struct BailData
    {
        float mTimeInHeadImpact;
        float mLastHeadImpactForce;

        // 0x82E85718
        BailData()
        : mTimeInHeadImpact(-1.0f),
          mLastHeadImpactForce(0.0f)
        {
        }

        // 0x82E84300
        void Reset()
        {
            mTimeInHeadImpact = -1.0f;
            mLastHeadImpactForce = 0.0f;
        }
    };

private:
    static const int kMaxTransforms;
    static const int kMaxSignups;
    static const int kMaxBoxInfos;
    Attrib::Gen::visualtreatments_funmeter mFunMeterAttribs;
    Attrib::Gen::visualtreatments_personalbests mPersonalBestsAttribs;
    Attrib::Gen::visualtreatments_challengeobjectives mChallengeObjectivesAttribs;
    Attrib::Gen::visualtreatments_bail mBailAttribs;
    eastl::array<VD_PersonalBestInfo,11> mPBData;
    VDWriter::FunMeter mFunMeterData;
    VDWriter::BailData mBailData;
    float mOutOfBoundaryAmount;
    Hermes::SmartHandle mMsgOutOfBoundaryAmountListener;
    float mTimeSinceChallengeObjective;
    Hermes::SmartHandle mMsgChallengeObjectiveCompleteListener;
    float mTimeSinceWinChallenge;
    Hermes::SmartHandle mMsgWinChallengeListener;
    Sk8::util::DebugGraphSignal mFunMeter_Value;
    Sk8::util::DebugGraphSignal mFunMeter_InputAndSpeed;
    Sk8::util::DebugGraphSignal mFunMeter_Input;
    Sk8::util::DebugGraphSignal mFunMeter_Speed;
    Sk8::util::DebugGraphSignal mFunMeter_Multiplier;

public:
    VDWriter();

    ~VDWriter();

    void WriteData(DataSystem::DataProvider *provider, const Sk8::Simulation &sim);

private:
    int _PrepareBailData(int curlocation, VD_ReplayHeader &header, VD_BailInfo &baildata, const Sk8::Actor *pLocalSkater);

    int _PrepareOutOfBoundsData(int curlocation, VD_ReplayHeader &header, VD_OutOfBoundsInfo &oobdata);

    void _AddSignUp_Thrasher(eastl::fixed_vector<VDWriter_Signup,16,0,eastl::allocator> &signups, const Sk8::Challenge::cVisualIndicatorManager::cLocationItem &loc);

    void _AddSignUp_SBM(eastl::fixed_vector<VDWriter_Signup,16,0,eastl::allocator> &signups, const Sk8::Challenge::cVisualIndicatorManager::cLocationItem &loc);

    void _AddSignUp_Tutorial(eastl::fixed_vector<VDWriter_Signup,16,0,eastl::allocator> &signups, const Sk8::Challenge::cVisualIndicatorManager::cLocationItem &loc);

    void _AddOstacle_Location(eastl::fixed_vector<VDWriter_TransformInfo,16,0,eastl::allocator> &obstacles, const Sk8::Challenge::cVisualIndicatorManager::cLocationItem &loc);

    void _AddOstacle_Trigger(eastl::fixed_vector<VDWriter_TransformInfo,16,0,eastl::allocator> &obstacles, const Sk8::Challenge::cVisualIndicatorManager::cTriggerItem &trigger);

    bool _AddRaceGate(VD_RaceGate &outgate, const Sk8::Challenge::cVisualIndicatorManager::cTriggerItem &trigger);

    bool _AddSpotGate(VD_Gate &outgate, const Sk8::Challenge::cVisualIndicatorManager::cTriggerItem &trigger);

    void _AddChallengeBoundary(eastl::fixed_vector<VD_BoxInfo,16,0,eastl::allocator> &boxes, const Sk8::Challenge::cVisualIndicatorManager::cTriggerItem &trigger);

    void _AddFollowMeTarget(eastl::fixed_vector<VD_BoxInfo,16,0,eastl::allocator> &boxes, const Sk8::Challenge::cVisualIndicatorManager::cTriggerItem &trigger);

    void _AddBoxInfo(eastl::fixed_vector<VD_BoxInfo,16,0,eastl::allocator> &boxes, const Sk8::Challenge::cVisualIndicatorManager::cTriggerItem &trigger);

    int _PrepareChallengeVisualIndicators(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, VD_RaceGatesInfo &racegatedata, VD_SpotGatesInfo &spotgatedata, eastl::fixed_vector<VD_BoxInfo,16,0,eastl::allocator> &ChallengeBoundaries, eastl::fixed_vector<VD_BoxInfo,16,0,eastl::allocator> &FollowMeTargets, eastl::fixed_vector<VDWriter_Signup,16,0,eastl::allocator> &signups, eastl::fixed_vector<VDWriter_TransformInfo,16,0,eastl::allocator> &obstacles);

    int _PreparePersonalBest_HighestSequenceScore_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend);

    int _PreparePersonalBest_LongestSequenceInTime_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend);

    int _PreparePersonalBest_HighestLineScore_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend);

    int _PreparePersonalBest_LongestLine_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend);

    int _PreparePersonalBest_LongestChase_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend);

    int _PreparePersonalBest_LongestGrind_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend);

    int _PreparePersonalBest_HighestLaunch_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend);

    int _PreparePersonalBest_LongestAirTime_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend);

    int _PreparePersonalBest_BiggestDrop_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend);

    int _PreparePersonalBest_LongestManual_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend);

    int _PreparePersonalBest_LongestPowerSlide_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend);

    int _PreparePersonalBest(VD_ReplayHeader &header, eVisualStylePersonalBests vseffect, int curlocation, bool just_updated, float cur_value, float best_value, float percent_required);

    int _PrepareChallengeData(int curlocation, VD_ReplayHeader &header, VD_ChallengeInfo &challengedata);

    void _UpdatePBs_And_Slow_Motion();

    float CalcFunMeter(const Sk8::Actor *pLocalSkater, float speed);

    void ReceiveOutOfBoundaryAmountMsg(const cMsgOutOfBoundaryAmount &msg);

    void ReceiveChallengeObjectiveCompleteMsg(const cMsgChallengeObjectiveComplete &msg);

    void ReceiveWinChallengeMsg(const cMsgWinChallenge &msg);
};

} // namespace VisualDirector
} // namespace Sk8

#endif // PRESENTATION_VISUALDIRECTOR_VDWRITER_H
