// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATEMGR_Crowd: the audio state manager of the challenge crowds. It attaches crowd
/// states to the crowd pods near the skater when a challenge starts, plays the crowd reactions to
/// the skaters' scores and has console variables to tune and trigger the crowd sounds.

#include "statemgr_crowd.hpp"

#include <string.h>

#include "audio/audiosystem.h"
#include "audio/SFXObj/sfxobj_crowd.hpp"
#include "audio/States/state_crowd.hpp"
#include "coreallocator/icoreallocator.h"
#include "generated/attribsys/classes/challenges.h"
#include "presentation/presentation.h"
#include "rw/audio/core/system.h"
#include "rw/math/random.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/memory.h"
#include "xcore/impl/print.h"

// The functions sit on their PDB lines (#line before each signature) so the asserts and the prints
// report the original lines.

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;

#line 11
static cVarEnumRef kCrowdSize("Audio_Crowds", "kCrowdSize", " Crowd Size", 0, "A Few, A Bunch, A Dozen, A Lot, A Rena", NULL);
static cVarBoolRef kCrowdsLoad("Audio_Crowds", "kCrowdsLoad", " Load Crowd Banks", false, NULL);
static cVarBoolRef kCrowdsReset("Audio_Crowds", "kCrowdsReset", " Reset Crowds", false, NULL);
static cVarBoolRef kCrowdsEnable("Audio_Crowds", "kCrowdsEnable", " Play Crowd", false, NULL);
static cVarIntRef kCrowdIntensity("Audio_Crowds", "kCrowdIntensity", "Crowd Intensity", 0, 0, 100, NULL);
static cVarIntRef kCrowdType("Audio_Crowds", "kCrowdType", "Crowd Focus", 0, 0, 1, NULL);
static cVarIntRef kCrowdDistance("Audio_Crowds", "kCrowdDistance", "Crowd Distance", 100, 0, 100, NULL);
static cVarIntRef kCrowdAmbienceVolume("Audio_Crowds", "kCrowdAmbienceVolume", "Volume - Ambient Murmur", 100, 0, 100, NULL);
static cVarIntRef kCrowdApplauseVolume("Audio_Crowds", "kCrowdApplauseVolume", "Volume - Applause", 100, 0, 100, NULL);
static cVarIntRef kCrowdVolume("Audio_Crowds", "kCrowdVolume", "Volume - All", 60, 0, 100, NULL);
static cVarIntRef kCrowdOhhVolume("Audio_Crowds", "kCrowdOhhVolume", "Volume - Ohhs", 100, 0, 100, NULL);
static cVarIntRef kCrowdCheerVolume("Audio_Crowds", "kCrowdCheerVolume", "Volume - Cheers", 100, 0, 100, NULL);
static cVarIntRef kCrowdNegativeReaxVolume("Audio_Crowds", "kCrowdNegativeReaxVolume", "Volume - Neg Reax", 100, 0, 100, NULL);
static cVarIntRef kCrowdWetVolume("Audio_Crowds", "kCrowdWetVolume", "FX - Wet Level", 0, 0, 100, NULL);
static cVarIntRef kCrowdDryVolume("Audio_Crowds", "kCrowdDryVolume", "FX - Dry Level", 100, 0, 100, NULL);
static cVarIntRef kCrowdLowPass("Audio_Crowds", "kCrowdLowPass", "FX - Low Pass", 100, 0, 100, NULL);
static cVarIntRef kCrowdHighPass("Audio_Crowds", "kCrowdHighPass", "FX - High Pass", 0, 0, 100, NULL);
static cVarIntRef kCrowdOhh("Audio_Crowds", "kCrowdOhh", "Trigger Ohh", 0, 0, 1, NULL);
static cVarIntRef kCrowdCheer("Audio_Crowds", "kCrowdCheer", "Trigger Cheer", 0, 0, 1, NULL);
static cVarIntRef kCrowdNegativeReax("Audio_Crowds", "kCrowdNegativeReax", "Trigger Neg Reax", 0, 0, 1, NULL);

enum
{
    kNumCrowdStates = 5,                ///< size of the crowd state pool (= most crowd pods playing)
    kCrowdStateSFXFlags = 1 << 0,       ///< SFX objects of a crowd state: SFXObj_Crowd
    kNumSmallCrowdCounters = 6,         ///< GetSmallCrowdCounter cycles 0..5
    kNumLargeCrowdCounters = 8,         ///< GetLargeCrowdCounter cycles 0..7
    kDefaultMaxCheerScore = 1000,       ///< maximum_cheer_score when the attributes have none
    kCrowdVolumeScale = 327,            ///< console percentage to a 0..32700 Csis volume
    kCrowdFilterScale = 240,            ///< console percentage to a 0..24000 Hz filter cutoff
    kCrowdIntensityScale = 10           ///< console percentage to a 0..1000 intensity
};

#line 37
CSTATEMGR_Base::StateInfo CSTATEMGR_Crowd::s_StateInfo = { 7, "CSTATEMGR_Crowd", CSTATEMGR_Crowd::CreateStateMan };

// 0x829583B0
#line 36
CSTATEMGR_Base::StateInfo *CSTATEMGR_Crowd::GetStateInfo() const
{
    return &CSTATEMGR_Crowd::s_StateInfo;
}

// 0x829583C0
#line 36
const char *CSTATEMGR_Crowd::GetStateManName() const
{
    return CSTATEMGR_Crowd::s_StateInfo.stateManName;
}

/**
  \brief Creates the crowd state manager.
  \param allocator  Zero: from the audio memory category; non-zero: from the default allocator.
  \return           The new manager, or NULL when out of memory.
*/
// 0x8295B7B8
#line 36
CSTATEMGR_Base *CSTATEMGR_Crowd::CreateStateMan(unsigned int allocator)
{
    if (allocator == 0)
    {
        CSTATEMGR_Crowd *stateManager = new (kMemCategory_Audio, "CSTATEMGR_Crowd", EA::Allocator::MEM_PERM) CSTATEMGR_Crowd;
        if (stateManager != NULL)
            return stateManager;
    }
    else
    {
        const char *name = s_StateInfo.stateManName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(CSTATEMGR_Crowd), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) CSTATEMGR_Crowd;
    }

    return NULL;
}

// 0x829583D8
#line 45
CSTATEMGR_Crowd::CSTATEMGR_Crowd()
    : mCrowdType(eNoCrowd),
      mChallengeKey(0),
      mStartCrowds(false),
      mStopCrowds(false),
      mLargeCounter(0),
      mSmallCounter(0)
{
}

// 0x82958488
#line 50
CSTATEMGR_Crowd::~CSTATEMGR_Crowd()
{
}

/**
  \brief Debug: applies the Audio_Crowds console variables that changed since the last call to the
         first crowd pod (size, loading, playing, volumes, filters) and plays the triggered sounds.
*/
// 0x8295FE50
#line 54
void CSTATEMGR_Crowd::CheckConfigVars()
{
    static bool sCrowdsLoad = false;
    static bool sCrowdsEnable = false;
    static int sCrowdIntensity = -1;
    static int sCrowdVolume = -1;
    static int sCrowdWetVolume = -1;
    static int sCrowdDryVolume = -1;
    static int sCrowdLowPass = -1;
    static int sCrowdHighPass = -1;
    static int sCrowdOhhVolume = -1;
    static int sCrowdCheerVolume = -1;
    static int sCrowdAmbienceVolume = -1;
    static int sCrowdApplauseVolume = -1;
    static int sCrowdNegativeReaxVolume = -1;
    static int sDistance = -1;
    static int sCrowdNegativeReax = 0;
    static int sCrowdOhh = 0;
    static int sCrowdCheer = 0;

    eCrowdType crowdType = eSmallCrowd;
    int maxCheerScore = kDefaultMaxCheerScore;

    CSTATE_Crowd *crowdState;
    SFXObj_Crowd *crowdObj = GetCrowdPod(0, crowdState);
    if (crowdObj == NULL)
        return;

    // Crowd size: "A Few, A Bunch, A Dozen, A Lot, A Rena".
    switch (kCrowdSize)
    {
        case 0:
            crowdType = eSmallCrowd;
            crowdObj->venueSize = 1;
            crowdObj->crowd_group_size = 0;
            break;
        case 1:
            crowdType = eSmallCrowd;
            crowdObj->crowd_group_size = 1;
            crowdObj->venueSize = 1;
            break;
        case 2:
            crowdObj->venueSize = 1;
            crowdType = eSmallCrowd;
            crowdObj->crowd_group_size = 2;
            break;
        case 3:
            crowdType = eLargeCrowd;
            crowdObj->venueSize = 1;
            crowdObj->crowd_group_size = 0;
            break;
        case 4:
            crowdType = eArenaCrowd;
            crowdObj->venueSize = 7;
            crowdObj->crowd_group_size = 0;
            break;
        default:
            break;
    }

    CSTATE_Crowd *podState = crowdObj->GetCrowdState();
    if (podState != NULL)
        podState->SetCrowdType(crowdType);

    const bool crowdsLoad = kCrowdsLoad;
    if (sCrowdsLoad != crowdsLoad)
    {
        sCrowdsLoad = crowdsLoad;
        if (crowdsLoad)
            AudioSystemSingleton::Get().LoadCrowdsData(crowdType);
        else
            AudioSystemSingleton::Get().LoadVehiclesData(false);

        if (!sCrowdsLoad)
            kCrowdsEnable.Set(false);
    }

    const bool crowdsEnable = kCrowdsEnable;
    if (sCrowdsEnable != crowdsEnable)
    {
        sCrowdsEnable = crowdsEnable;
        if (crowdsEnable)
            StartCrowds(crowdType, 0);
        else
            StopCrowds();
    }

    if (sCrowdIntensity != kCrowdIntensity)
    {
        sCrowdIntensity = kCrowdIntensity;
        crowdObj->intensity = kCrowdIntensityScale * sCrowdIntensity;
    }

    if (sCrowdVolume != kCrowdVolume)
    {
        sCrowdVolume = kCrowdVolume;
        crowdObj->common_parms_Volume = kCrowdVolumeScale * sCrowdVolume;
    }

    if (sCrowdWetVolume != kCrowdWetVolume)
    {
        sCrowdWetVolume = kCrowdWetVolume;
        crowdObj->common_parms_WetVolume = kCrowdVolumeScale * sCrowdWetVolume;
    }

    if (sCrowdDryVolume != kCrowdDryVolume)
    {
        sCrowdDryVolume = kCrowdDryVolume;
        crowdObj->common_parms_DryVolume = kCrowdVolumeScale * sCrowdDryVolume;
    }

    if (sCrowdLowPass != kCrowdLowPass)
    {
        sCrowdLowPass = kCrowdLowPass;
        crowdObj->common_parms_Lopass = kCrowdFilterScale * sCrowdLowPass;
    }

    if (sCrowdHighPass != kCrowdHighPass)
    {
        sCrowdHighPass = kCrowdHighPass;
        crowdObj->common_parms_Hipass = kCrowdFilterScale * sCrowdHighPass;
    }

    if (sCrowdOhhVolume != kCrowdOhhVolume)
    {
        sCrowdOhhVolume = kCrowdOhhVolume;
        crowdObj->pC_ohh_volume = kCrowdVolumeScale * sCrowdOhhVolume;
    }

    if (sCrowdCheerVolume != kCrowdCheerVolume)
    {
        sCrowdCheerVolume = kCrowdCheerVolume;
        crowdObj->pC_cheer_volume = kCrowdVolumeScale * sCrowdCheerVolume;
    }

    if (sCrowdAmbienceVolume != kCrowdAmbienceVolume)
    {
        sCrowdAmbienceVolume = kCrowdAmbienceVolume;
        crowdObj->crowd_ambience_volume = kCrowdVolumeScale * sCrowdAmbienceVolume;
    }

    if (sCrowdApplauseVolume != kCrowdApplauseVolume)
    {
        sCrowdApplauseVolume = kCrowdApplauseVolume;
        crowdObj->applause_Volume = kCrowdVolumeScale * sCrowdApplauseVolume;
    }

    if (sCrowdNegativeReaxVolume != kCrowdNegativeReaxVolume)
    {
        sCrowdNegativeReaxVolume = kCrowdNegativeReaxVolume;
        crowdObj->neg_reax_volume = kCrowdVolumeScale * sCrowdNegativeReaxVolume;
    }

    if (sDistance != kCrowdDistance)
    {
        sDistance = kCrowdDistance;
        crowdObj->distance = sDistance;
    }

    // The trigger variables are reset to 0 once handled; their statics are never updated, so a
    // trigger fires while the variable differs from 0 (and the sound gets the static's 0).
    if (sCrowdNegativeReax != kCrowdNegativeReax)
    {
        kCrowdNegativeReax.Set(0);
        crowdObj->PlayNegativeReax(sCrowdNegativeReax);
    }

    if (sCrowdOhh != kCrowdOhh)
    {
        kCrowdOhh.Set(0);
        if (!mAttribCrowds.maximum_cheer_score(maxCheerScore))
            maxCheerScore = kDefaultMaxCheerScore;
        crowdObj->PlayOhh(sCrowdOhh, rw::math::Random() % maxCheerScore);
    }

    if (sCrowdCheer != kCrowdCheer)
    {
        kCrowdCheer.Set(0);
        const int cheerScore = mAttribCrowds.maximum_cheer_score(maxCheerScore) ? maxCheerScore : kDefaultMaxCheerScore;
        crowdObj->PlayCheer(kCrowdIntensity * cheerScore / 100, 1, 1);
    }
}

/**
  \brief Starts gameplay: creates the pool of crowd states.
*/
// 0x8295B928
#line 251
void CSTATEMGR_Crowd::EnterGamePlay()
{
    for (int i = 0; i < kNumCrowdStates; ++i)
    {
        CSTATE_Base *state = CreateState(0);
        state->Setup(kCrowdStateSFXFlags);
    }

    bIsInitialized = true;
}

/**
  \brief Attaches a free crowd state to a crowd pod of the current challenge.
  \param podPosition    Position of the pod.
  \param numSpectators  Number of spectators of the pod.
  \param challengeKey   Collection key of the challenge (class challenges).
  \return               The attached state, or NULL when all are in use.
*/
// 0x8295DCC8
#line 263
CSTATE_Crowd *CSTATEMGR_Crowd::AttachCrowdPod(rw::math::vpu::Vector3 podPosition, int numSpectators, unsigned __int64 challengeKey)
{
    CSTATE_Crowd *crowdState = static_cast<CSTATE_Crowd *>(GetFreeState(NULL));
    if (crowdState != NULL)
    {
        crowdState->SetPosition(podPosition);
        crowdState->SetCrowdSize(numSpectators);
        crowdState->SetCrowdType(mCrowdType);
        crowdState->SetChallengeKey(challengeKey);
        crowdState->Attach(NULL);
        return crowdState;
    }

    return NULL;
}

// 0x829584E8
#line 282
void CSTATEMGR_Crowd::DetachCrowdPod(CSTATE_Crowd *crowdState)
{
    crowdState->Detach();
}

/**
  \brief The crowd sound object of crowd pod (state) index.
  \param index       Index of the state in the state list.
  \param crowdState  Out: the state after it (where the walk stopped).
  \return            The pod's SFXObj_Crowd, or NULL when there are not that many states.
*/
// 0x8295B9B0
#line 288
SFXObj_Crowd *CSTATEMGR_Crowd::GetCrowdPod(int index, CSTATE_Crowd *&crowdState)
{
    SFXObj_Crowd *crowdObj = NULL;
    for (crowdState = static_cast<CSTATE_Crowd *>(m_pHeadStateObj); crowdState != NULL && index-- >= 0; crowdState = static_cast<CSTATE_Crowd *>(crowdState->m_pNextState))
        crowdObj = static_cast<SFXObj_Crowd *>(crowdState->GetHeadSFXOBJ());

    return crowdObj;
}

/**
  \brief Plays the crowd reaction to a skater's score on the crowd pods nearest to the skater.
  \param skaterID       The skater.
  \param score          The score (scaled to maximum_cheer_score, reduced by npc_handicap for a
                        remote skater; below minimum_cheer_threshold nothing plays).
  \param wipedOutScore  The score lost by a wipe-out.
  \param local          Whether the skater is the local one.
*/
// 0x8295DDA0
#line 306
void CSTATEMGR_Crowd::PlayCrowdSound(int skaterID, int score, int wipedOutScore, bool local)
{
    if (mChallengeKey == 0)
        return;

    int scaledScore = score;
    int maxCheerScore = 0;
    int minCheerThreshold = 0;

    if (score > 0)
    {
        float npcHandicap = 1.0f;
        if (mAttribCrowds.maximum_cheer_score(maxCheerScore))
            scaledScore = 1000 * score / maxCheerScore;

        if (mAttribCrowds.npc_handicap(npcHandicap) && !local)
        {
            scaledScore = (int)(scaledScore * npcHandicap);
#line 325
            XCORE_PRINT("AudioCrowds", "[CROWDS]  REDUCED by NPC handicap to %d\n", scaledScore);
        }

        if (mAttribCrowds.minimum_cheer_threshold(minCheerThreshold) && minCheerThreshold > scaledScore)
        {
#line 332
            XCORE_PRINT("AudioCrowds", "[CROWDS]  REJECTED below minimum cheer threshold of %d\n", minCheerThreshold);
            return;
        }
    }

    InitCrowdCounters();

    AudioPresentation::SkaterData skaterdata(Presentation::Get()->GetAudioPresentation().GetSkater(skaterID));

    CrowdPodInfo podInfo[kNumCrowdStates];
    const unsigned int numPods = AudioSystemSingleton::Get().GetNearestCrowdPodInfo(skaterdata.skaterPos, podInfo, kNumCrowdStates);
    if (numPods == 0)
        podInfo[0].podPos = skaterdata.skaterPos;

    SFXObj_Crowd *availCrowdObj[kNumCrowdStates];
    memset(availCrowdObj, 0, sizeof(availCrowdObj));
    const int numAvail = GetAvailableCrowdPods(availCrowdObj, kNumCrowdStates);

    // At least one pod plays (at the skater when there is no pod near).
    unsigned int numToPlay = numAvail;
    if (numToPlay > numPods)
        numToPlay = numPods;
    if (numToPlay == 0)
        numToPlay = 1;

    for (unsigned int podIndex = 0; podIndex < numToPlay; ++podIndex)
    {
        SFXObj_Crowd *crowdObj = availCrowdObj[podIndex];
        if (crowdObj != NULL && crowdObj->GetCrowdState() != NULL)
        {
            CSTATE_Crowd *crowdState = crowdObj->GetCrowdState();
            crowdState->SetPosition(podInfo[podIndex].podPos);
            if (numPods != 0)
                crowdState->SetCrowdSize(podInfo[podIndex].numSpectators);

            // At most two reports a second (the binary prints the first pod's position).
            static double sLastPrintTime = 0.0;
            const double now = rw::audio::core::System::GetInstance()->GetTime();
            if (sLastPrintTime + 0.5 < now)
            {
                sLastPrintTime = now;
#line 378
                XCORE_PRINT("AudioCrowds", "[CROWDMGR] %.2f:  PlayCrowdSound crowd numPodsSelected=%d, podId=%d, podPos=%.2f,%.2f,%.2f\n", (float)now, numPods, podIndex, (float)podInfo[0].podPos.GetX(), (float)podInfo[0].podPos.GetY(), (float)podInfo[0].podPos.GetZ());
            }

            crowdObj->SetPodID(podIndex);
            crowdObj->PlayCrowdSound(skaterID, score, wipedOutScore, scaledScore);
        }
    }
}

/**
  \brief Collects the crowd sound objects of the states, in list order.
  \param crowdObjs     Out: the objects.
  \param maxCrowdObjs  Size of crowdObjs.
  \return              Number of objects stored.
*/
// 0x8295BA00
#line 389
int CSTATEMGR_Crowd::GetAvailableCrowdPods(SFXObj_Crowd **crowdObjs, int maxCrowdObjs)
{
    int numCrowdObjs = 0;
    CSTATE_Base *state = m_pHeadStateObj;
    while (state != NULL && numCrowdObjs < maxCrowdObjs)
    {
        // Binary bug, kept: a state without a sound object is not stepped over (endless loop).
        SFXObj_Crowd *crowdObj = static_cast<SFXObj_Crowd *>(state->GetHeadSFXOBJ());
        if (crowdObj != NULL)
        {
            crowdObjs[numCrowdObjs++] = crowdObj;
            state = state->m_pNextState;
        }
    }

    return numCrowdObjs;
}

/**
  \brief Retries a pending StartCrowds / StopCrowds, then updates the states.
  \param t  Frame time step.
*/
// 0x829604B0
#line 414
void CSTATEMGR_Crowd::UpdateParams(float t)
{
    if (mStartCrowds)
        StartCrowds(mCrowdType, mChallengeKey);

    if (mStopCrowds)
        StopCrowds();

    CSTATEMGR_Base::UpdateParams(t);
}

/**
  \brief The first crowd state not attached to a pod.
  \param ObjectPtr  Not used.
*/
// 0x82958508
#line 430
CSTATE_Base *CSTATEMGR_Crowd::GetFreeState(void *ObjectPtr)
{
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        if (!state->IsAttached())
            return state;
    }

    return NULL;
}

// 0x82960538
#line 438
void CSTATEMGR_Crowd::ExitGamePlay()
{
    ForceStopCrowds();
    CSTATEMGR_Base::ExitGamePlay();
}

/**
  \brief Starts the crowds of a challenge: reads the crowd tuning from the challenge attributes and,
         once the crowd banks are loaded, attaches the crowd states to the pod nearest to the local
         skater (all of them, or one for an arena crowd). Retried each update until the banks are
         loaded.
  \param crowdType     The kind of crowd.
  \param challengeKey  Collection key of the challenge (class challenges).
*/
// 0x8295E2D8
#line 446
void CSTATEMGR_Crowd::StartCrowds(eCrowdType crowdType, unsigned __int64 challengeKey)
{
    mCrowdType = crowdType;
    mChallengeKey = challengeKey;

    Attrib::Gen::challenges challengeAttrib;
    challengeAttrib.Change(mChallengeKey);

    Attrib::RefSpec crowdRefSpec;
    if (challengeAttrib.CrowdTuning(crowdRefSpec))
        mAttribCrowds.Change(crowdRefSpec.GetCollectionKey());

    if (AudioSystemSingleton::Get().GetCrowdsLoadStatus() >= eModuleStatus_Loaded)
    {
        const AudioPresentation::SkaterData *skaterdata = Presentation::Get()->GetAudioPresentation().GetLocalSkater();
#line 476
        XCORE_ASSERT(skaterdata);

        CrowdPodInfo podInfo;
        AudioSystemSingleton::Get().GetNearestCrowdPodInfo(skaterdata->skaterPos, &podInfo, 1);

        // An arena crowd is one pod: started once.
        if (mCrowdType != eArenaCrowd || !m_pHeadStateObj->IsAttached())
        {
            for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
            {
                AttachCrowdPod(podInfo.podPos, podInfo.numSpectators, mChallengeKey);
                if (mCrowdType == eArenaCrowd)
                    break;
            }
        }

        mStartCrowds = false;
    }
    else
    {
        mStartCrowds = true;
    }
}

/**
  \brief Stops the crowd pods that have gone quiet and detaches their states.
  \return  True when all pods are stopped (the challenge is cleared and the vehicle banks reloaded);
           otherwise UpdateParams retries.
*/
// 0x8295E5B0
#line 516
bool CSTATEMGR_Crowd::StopCrowds()
{
    bool allStopped = true;
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        SFXObj_Crowd *crowdObj = static_cast<SFXObj_Crowd *>(state->GetHeadSFXOBJ());
        if (state->IsAttached() && crowdObj != NULL)
        {
            if (crowdObj->IsQuiet())
            {
                crowdObj->StopCrowd();
                state->Detach();
            }
            else
            {
                allStopped = false;
            }
        }
    }

    mStopCrowds = !allStopped;
    if (allStopped)
    {
        mChallengeKey = 0;
        AudioSystemSingleton::Get().LoadVehiclesData(false);
    }

    return allStopped;
}

/**
  \brief Stops every crowd pod at once, detaches the states and unloads the crowd banks.
*/
// 0x8295E6F0
#line 561
void CSTATEMGR_Crowd::ForceStopCrowds()
{
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        SFXObj_Crowd *crowdObj = static_cast<SFXObj_Crowd *>(state->GetHeadSFXOBJ());
        if (state->IsAttached() && crowdObj != NULL)
        {
            crowdObj->StopCrowd();
            state->Detach();
        }
    }

    mChallengeKey = 0;
    AudioSystemSingleton::Get().UnloadCrowdData();
}

/**
  \brief Starts the small and large crowd counters at random values.
*/
// 0x82958540
#line 589
void CSTATEMGR_Crowd::InitCrowdCounters()
{
    mSmallCounter = rw::math::Random() % kNumSmallCrowdCounters;
    mLargeCounter = rw::math::Random() % kNumLargeCrowdCounters;
}

/**
  \brief Returns the small crowd counter and advances it (0..5, wrapping).
*/
// 0x829585B8
#line 595
int CSTATEMGR_Crowd::GetSmallCrowdCounter()
{
    const int counter = mSmallCounter;
    if (++mSmallCounter >= kNumSmallCrowdCounters)
        mSmallCounter = 0;
    return counter;
}

/**
  \brief Returns the large crowd counter and advances it (0..7, wrapping).
*/
// 0x829585E8
#line 604
int CSTATEMGR_Crowd::GetLargeCrowdCounter()
{
    const int counter = mLargeCounter;
    if (++mLargeCounter >= kNumLargeCrowdCounters)
        mLargeCounter = 0;
    return counter;
}

} // namespace Audio
} // namespace Sk8
