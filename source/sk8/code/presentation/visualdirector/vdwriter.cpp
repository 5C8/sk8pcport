// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::VisualDirector::VDWriter: each simulation frame, gathers what the visual styles need (fun meter, bail,
/// out of bounds, challenge indicators, challenge progress, personal bests) and submits it as replay data.
#include "vdwriter.h"

#include "be/be.h"
#include "be/be_stats.h"
#include "be/be_tricks.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgchallengeobjectivecomplete.h"
#include "generated/eventsys/messages/cmsgoutofboundaryamount.h"
#include "generated/eventsys/messages/cmsgsetsimrate.h"
#include "generated/eventsys/messages/cmsgwinchallenge.h"
#include "main/sk8units.h"
#include "pegasus/cmodeldata.h"
#include "pegasus/triggerinstancedata.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_scoring2.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/phystypes.h"
#include "presentation/presentationtypes.h"
#include "rw/collision/box.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"
#include "sim/sim.h"
#include "util/pointgraph.h"

/// The attribute collection "default" (Attrib::StringToKey("default")).
#define VD_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

namespace Sk8 {
namespace VisualDirector {

const int VDWriter::kMaxTransforms = 16;
const int VDWriter::kMaxSignups = 16;
const int VDWriter::kMaxBoxInfos = 16;

/// Sets up the attributes, the debug graphs of the fun meter and the message handlers.
// 0x82E8A500
#line 51
VDWriter::VDWriter()
: mFunMeterAttribs(VD_COLLECTION_DEFAULT, 0),
  mPersonalBestsAttribs(VD_COLLECTION_DEFAULT, 0),
  mChallengeObjectivesAttribs(VD_COLLECTION_DEFAULT, 0),
  mBailAttribs(VD_COLLECTION_DEFAULT, 0),
  mOutOfBoundaryAmount(-1.0f),
  mTimeSinceChallengeObjective(-1.0f),
  mTimeSinceWinChallenge(-1.0f),
  mFunMeter_Value(250, 140, 150, 100, 3),
  mFunMeter_InputAndSpeed(250, 245, 150, 100, 3),
  mFunMeter_Input(250, 455, 150, 100, 3),
  mFunMeter_Speed(250, 560, 150, 100, 3),
  mFunMeter_Multiplier(250, 350, 150, 100, 3)
{
    mMsgOutOfBoundaryAmountListener = TheSimulation::Get().GetBroadcaster().AddHandler(this, &VDWriter::ReceiveOutOfBoundaryAmountMsg, 0);
    mMsgChallengeObjectiveCompleteListener = TheSimulation::Get().GetBroadcaster().AddHandler(this, &VDWriter::ReceiveChallengeObjectiveCompleteMsg, 0);
    mMsgWinChallengeListener = TheSimulation::Get().GetBroadcaster().AddHandler(this, &VDWriter::ReceiveWinChallengeMsg, 0);
}

/// The members release the message handlers.
// 0x82E858A0
#line 69
VDWriter::~VDWriter()
{
}

/**
  \brief Keeps how far out of the challenge boundary the skater is, for the next frame.
  \param msg  The message.
*/
// 0x82E843E0
#line 76
void VDWriter::ReceiveOutOfBoundaryAmountMsg(const cMsgOutOfBoundaryAmount &msg)
{
    mOutOfBoundaryAmount = msg.GetNormalizedAmount();
}

/**
  \brief Starts the challenge objective visual style.
  \param msg  The message (not used).
*/
// 0x82E843F0
#line 84
void VDWriter::ReceiveChallengeObjectiveCompleteMsg(const cMsgChallengeObjectiveComplete &msg)
{
    mTimeSinceChallengeObjective = 0.0f;
}

/**
  \brief Starts the challenge won visual style.
  \param msg  The message (not used).
*/
// 0x82E84408
#line 92
void VDWriter::ReceiveWinChallengeMsg(const cMsgWinChallenge &msg)
{
    mTimeSinceWinChallenge = 0.0f;
}

/**
  \brief The padding that aligns a data location.
  \param loc        The location (offset in the frame data).
  \param alignment  The alignment.
  \return           The bytes to add to loc.
*/
// 0x82E84420
#line 97
static int _CalcAlignment(int loc, int alignment)
{
    int padding = 0;
    if (loc % alignment > 0)
    {
        padding = alignment - loc % alignment;
    }
    return padding;
}

/**
  \brief Records the bail of the local skater while it wipes out: wipeout time, contact force, head impact
         (with its head impact time, kept for secondsofheadimpactdata seconds after a harder impact) and the
         recovery state.
  \param curlocation   Where the data would go in the frame.
  \param header        The frame header (receives the data location).
  \param baildata      Receives the data.
  \param pLocalSkater  The local skater.
  \return              The bytes written (alignment included), 0 when the skater is not wiping out.
*/
// 0x82E85988
#line 108
int VDWriter::_PrepareBailData(int curlocation, VD_ReplayHeader &header, VD_BailInfo &baildata, const Sk8::Actor *pLocalSkater)
{
    int size = 0;

    const Physics::PhysOut *physOut = pLocalSkater->GetPhysOut();
    const Physics::SkeletonCollisionInfo &collisionInfo = physOut->GetCollision()->GetSkeletonCollisionInfo();

    if (collisionInfo.GetTimeInWipeout() > 0.0f)
    {
        const Physics::PhysOut_Skeleton *skeleton = pLocalSkater->GetPhysOut()->GetSkeleton();





        const float headImpactTime = mBailAttribs.secondsofheadimpactdata();
        baildata.mTimeInWipeout = collisionInfo.GetTimeInWipeout();

        baildata.mNormalizedBailValue = collisionInfo.GetContactForceTotalDuringWipeout();
        baildata.mHeadImpactForce = collisionInfo.GetContactForce(Physics::SKELETON_COLLISION_HEAD);
        baildata.mIsInRecoveryState = skeleton->GetIsWipeoutOver();

        // A harder head impact (re)starts the head impact time.
        if (baildata.mHeadImpactForce > mBailData.mLastHeadImpactForce && mBailData.mTimeInHeadImpact < 0.0f)
        {


            mBailData.mTimeInHeadImpact = 0.0f;
            mBailData.mLastHeadImpactForce = baildata.mHeadImpactForce;

        }
        else if (mBailData.mTimeInHeadImpact >= 0.0f)
        {


            const float timeInHeadImpact = mBailData.mTimeInHeadImpact + kUpdateTime;

            if (timeInHeadImpact > headImpactTime)
            {
                mBailData.Reset();
            }
            else
            {
                mBailData.mTimeInHeadImpact = timeInHeadImpact;
            }
        }


        if (mBailData.mTimeInHeadImpact >= 0.0f)
        {
            baildata.mNormalizedHeadImpactTime = mBailData.mTimeInHeadImpact / headImpactTime;
        }
        else
        {
            baildata.mNormalizedHeadImpactTime = 0.0f;
        }

        if (baildata.mIsInRecoveryState)
        {
            baildata.mTimeInWipeoutRecoveryState = skeleton->GetTimeInWipeoutOver();
        }
        else
        {
            baildata.mTimeInWipeoutRecoveryState = 0.0f;
        }

        const int padding = _CalcAlignment(curlocation, __alignof(VD_BailInfo));

        header.mNonPBDataLocation[kVS_Bail] = static_cast<short>(curlocation + padding);
        size = padding + sizeof(VD_BailInfo);
    }
    else
    {

        mBailData.Reset();
    }

    return size;
}

/**
  \brief Records how far out of the challenge boundary the skater is, when an amount was received.
  \param curlocation  Where the data would go in the frame.
  \param header       The frame header (receives the data location).
  \param oobdata      Receives the data.
  \return             The bytes written (alignment included), 0 when out of bounds is not active.
*/
// 0x82E84460
#line 190
int VDWriter::_PrepareOutOfBoundsData(int curlocation, VD_ReplayHeader &header, VD_OutOfBoundsInfo &oobdata)
{
    int size = 0;

    if (mOutOfBoundaryAmount >= 0.0f)
    {



        oobdata.mNormalizedAmountOutOfBoundsValue = mOutOfBoundaryAmount;
        const int padding = _CalcAlignment(curlocation, __alignof(VD_OutOfBoundsInfo));

        header.mNonPBDataLocation[kVS_OutOfBounds] = static_cast<short>(curlocation + padding);
        size = padding + sizeof(VD_OutOfBoundsInfo);
    }

    return size;
}

/**
  \brief Adds an enabled Thrasher sign-up location.
  \param signups  The sign-ups of the frame.
  \param loc      The location.
*/
// 0x82E8B020
#line 207
void VDWriter::_AddSignUp_Thrasher(eastl::fixed_vector<VDWriter_Signup,16,0,eastl::allocator> &signups, const Sk8::Challenge::cVisualIndicatorManager::cLocationItem &loc)
{
    if (loc.Enabled == true)
    {
        signups.push_back(VDWriter_Signup(kVD_Signup_Type_Trasher, CompressedFromMatrix44Affine(loc.Transform)));
    }
}

/**
  \brief Adds an enabled SBM sign-up location.
  \param signups  The sign-ups of the frame.
  \param loc      The location.
*/
// 0x82E8B0F8
#line 214
void VDWriter::_AddSignUp_SBM(eastl::fixed_vector<VDWriter_Signup,16,0,eastl::allocator> &signups, const Sk8::Challenge::cVisualIndicatorManager::cLocationItem &loc)
{
    if (loc.Enabled == true)
    {
        signups.push_back(VDWriter_Signup(kVD_Signup_Type_SBM, CompressedFromMatrix44Affine(loc.Transform)));
    }
}

/**
  \brief Adds an enabled tutorial (or teleporter) sign-up location.
  \param signups  The sign-ups of the frame.
  \param loc      The location.
*/
// 0x82E8B1D0
#line 221
void VDWriter::_AddSignUp_Tutorial(eastl::fixed_vector<VDWriter_Signup,16,0,eastl::allocator> &signups, const Sk8::Challenge::cVisualIndicatorManager::cLocationItem &loc)
{
    if (loc.Enabled == true)
    {
        signups.push_back(VDWriter_Signup(kVD_Signup_Type_Tutorial, CompressedFromMatrix44Affine(loc.Transform)));
    }
}

/**
  \brief Adds an enabled obstacle location.
  \param obstacles  The obstacles of the frame.
  \param loc        The location.
*/
// 0x82E8AC90
#line 228
void VDWriter::_AddOstacle_Location(eastl::fixed_vector<VDWriter_TransformInfo,16,0,eastl::allocator> &obstacles, const Sk8::Challenge::cVisualIndicatorManager::cLocationItem &loc)
{
    if (loc.Enabled == true)
    {
        obstacles.push_back(VDWriter_TransformInfo(CompressedFromMatrix44Affine(loc.Transform)));
    }
}

/**
  \brief Adds an enabled obstacle trigger volume.
  \param obstacles  The obstacles of the frame.
  \param trigger    The trigger.
*/
// 0x82E8AD48
#line 235
void VDWriter::_AddOstacle_Trigger(eastl::fixed_vector<VDWriter_TransformInfo,16,0,eastl::allocator> &obstacles, const Sk8::Challenge::cVisualIndicatorManager::cTriggerItem &trigger)
{
    if (trigger.Enabled == true)
    {
        obstacles.push_back(VDWriter_TransformInfo(CompressedFromMatrix44Affine(trigger.TriggerData->m_TransformMatrix)));
    }
}

/**
  \brief Fills a race gate from an enabled trigger volume with a box collision volume: its full transform
         and size, finish line and next gate flags and its timer value.
  \param outgate  Receives the gate.
  \param trigger  The trigger.
  \return         Whether the gate was filled.
*/
// 0x82E844C0
#line 243
bool VDWriter::_AddRaceGate(VD_RaceGate &outgate, const Sk8::Challenge::cVisualIndicatorManager::cTriggerItem &trigger)
{
    bool added = false;

    if (trigger.Enabled == true)
    {
        const pegasus::tTriggerInstance *triggerInstance = trigger.TriggerData;
        if (triggerInstance != NULL)
        {
            const pegasus::tCModelData *cmodel = triggerInstance->m_pCModel;
            if (cmodel != NULL)
            {
                const rw::collision::BoxVolume *box = static_cast<const rw::collision::BoxVolume *>(cmodel->m_BoundingVolume.m_pVolume);
                if (box != NULL)
                {
                    const rw::math::vpu::Matrix44Affine fullTransform = rw::math::vpu::Mult(*box->GetRelativeTransform(), triggerInstance->m_TransformMatrix);

                    outgate.SetIsValid(true);
                    outgate.SetIsFinishLine(trigger.IndicatorData == Challenge::eSk8ChallengeIndicators_RaceFinish);
                    outgate.SetIsNextGate(trigger.IndicatorData == Challenge::eSk8ChallengeIndicators_RaceNextGate);
                    outgate.SetGateValue(trigger.TimerValue);


                    outgate.mFullTransform = fullTransform;

                    added = true;





                    box->GetDimensions(outgate.mSize);
                }
            }
        }
    }

    return added;
}

/**
  \brief Fills a spot gate from an enabled trigger volume with a box collision volume: its full transform
         and size, finish line and next gate flags.
  \param outgate  Receives the gate.
  \param trigger  The trigger.
  \return         Whether the gate was filled.
*/
// 0x82E84628
#line 276
bool VDWriter::_AddSpotGate(VD_Gate &outgate, const Sk8::Challenge::cVisualIndicatorManager::cTriggerItem &trigger)
{
    bool added = false;

    if (trigger.Enabled == true)
    {
        const pegasus::tTriggerInstance *triggerInstance = trigger.TriggerData;
        if (triggerInstance != NULL)
        {
            const pegasus::tCModelData *cmodel = triggerInstance->m_pCModel;
            if (cmodel != NULL)
            {
                const rw::collision::BoxVolume *box = static_cast<const rw::collision::BoxVolume *>(cmodel->m_BoundingVolume.m_pVolume);
                if (box != NULL)
                {
                    const rw::math::vpu::Matrix44Affine fullTransform = rw::math::vpu::Mult(*box->GetRelativeTransform(), triggerInstance->m_TransformMatrix);




                    outgate.SetIsValid(true);

                    added = true;


                    outgate.SetIsFinishLine(trigger.IndicatorData == Challenge::eSk8ChallengeIndicators_SpotFinish);
                    outgate.SetIsNextGate(trigger.IndicatorData == Challenge::eSk8ChallengeIndicators_SpotNextGates);
                    outgate.mFullTransform = fullTransform;
                    box->GetDimensions(outgate.mSize);
                }
            }
        }
    }

    return added;
}

/**
  \brief Adds the box of an enabled trigger volume with a box collision volume (challenge boundary or
         follow-me target).
  \param boxes    The boxes of the frame.
  \param trigger  The trigger.
*/
// 0x82E8AE00
#line 309
void VDWriter::_AddBoxInfo(eastl::fixed_vector<VD_BoxInfo,16,0,eastl::allocator> &boxes, const Sk8::Challenge::cVisualIndicatorManager::cTriggerItem &trigger)
{
    if (trigger.Enabled == true)
    {
        const pegasus::tTriggerInstance *triggerInstance = trigger.TriggerData;
        if (triggerInstance != NULL)
        {
            const pegasus::tCModelData *cmodel = triggerInstance->m_pCModel;
            if (cmodel != NULL)
            {
                const rw::collision::BoxVolume *box = static_cast<const rw::collision::BoxVolume *>(cmodel->m_BoundingVolume.m_pVolume);
                if (box != NULL)
                {
                    const rw::math::vpu::Matrix44Affine fullTransform = rw::math::vpu::Mult(*box->GetRelativeTransform(), triggerInstance->m_TransformMatrix);
                    rw::math::vpu::Vector3 size;
                    box->GetDimensions(size);

                    boxes.push_back(VD_BoxInfo(fullTransform, size));
                }
            }
        }
    }
}

/**
  \brief Adds a challenge boundary box.
  \param ChallengeBoundaries  The challenge boundaries of the frame.
  \param trigger  The trigger.
*/
// 0x82E8AF28
#line 333
void VDWriter::_AddChallengeBoundary(eastl::fixed_vector<VD_BoxInfo,16,0,eastl::allocator> &ChallengeBoundaries, const Sk8::Challenge::cVisualIndicatorManager::cTriggerItem &trigger)
{
    _AddBoxInfo(ChallengeBoundaries, trigger);
}

/**
  \brief Adds a follow-me target box.
  \param FollowMeTargets  The follow-me targets of the frame.
  \param trigger  The trigger.
*/
// 0x82E8AF30
#line 337
void VDWriter::_AddFollowMeTarget(eastl::fixed_vector<VD_BoxInfo,16,0,eastl::allocator> &FollowMeTargets, const Sk8::Challenge::cVisualIndicatorManager::cTriggerItem &trigger)
{
    _AddBoxInfo(FollowMeTargets, trigger);
}

#line 342
static cVarFloatRef kMaxDistanceToLocationDataType("VisualDirector", "kMaxDistanceToLocationDataType", "Max Distance To Location Data Type", 500.0f, 0.0f, 20000.0f, NULL);

/**
  \brief Gathers the challenge indicators: sign-ups and obstacles at locations within
         kMaxDistanceToLocationDataType of the skater, and the race gates, spot gates, obstacles, challenge
         boundaries and follow-me targets of the trigger volumes, then lays them out in the frame (16-byte
         aligned).
  \param curlocation          Where the data would go in the frame.
  \param header               The frame header (receives the data locations and record counts).
  \param pLocalSkater         The local skater.
  \param racegatedata         Receives the race gates.
  \param spotgatedata         Receives the spot gates.
  \param ChallengeBoundaries  Receives the challenge boundaries.
  \param FollowMeTargets      Receives the follow-me targets.
  \param signups              Receives the sign-ups.
  \param obstacles            Receives the obstacles.
  \return                     The bytes the records take (alignment included).
*/
// 0x82E8B2A8
#line 350
int VDWriter::_PrepareChallengeVisualIndicators(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, VD_RaceGatesInfo &racegatedata, VD_SpotGatesInfo &spotgatedata, eastl::fixed_vector<VD_BoxInfo,16,0,eastl::allocator> &ChallengeBoundaries, eastl::fixed_vector<VD_BoxInfo,16,0,eastl::allocator> &FollowMeTargets, eastl::fixed_vector<VDWriter_Signup,16,0,eastl::allocator> &signups, eastl::fixed_vector<VDWriter_TransformInfo,16,0,eastl::allocator> &obstacles)
{
    int location = curlocation;

    Challenge::cVisualIndicatorManager &visualIndicatorManager = TheSimulation::Get().GetChallengeSys().GetVisualIndicatorManager();



    const rw::math::vpu::Vector3 CurSkaterPos = pLocalSkater->GetPosition();



    Challenge::cVisualIndicatorManager::tLocationDataType *locations = visualIndicatorManager.GetAllLocationData();

    const rw::math::vpu::VecFloat maxDistance(kMaxDistanceToLocationDataType);
    const rw::math::vpu::VecFloat zero(0.0f);

    const Challenge::cVisualIndicatorManager::tLocationDataType::iterator locationsEnd = locations->end();
    for (Challenge::cVisualIndicatorManager::tLocationDataType::iterator it = locations->begin(); it != locationsEnd; ++it)
    {
        const Challenge::cVisualIndicatorManager::cLocationItem &locationItem = it->second;

        if (locationItem.Enabled == true)
        {
            const rw::math::vpu::Vector3 toLocation = locationItem.Transform.WAxis() - CurSkaterPos;
            if (rw::math::vpu::MagnitudeSquared(toLocation) - maxDistance * maxDistance < zero)
            {
                switch (locationItem.IndicatorData)
                {
                case Challenge::eSk8ChallengeIndicators_Signup_Thrasher:

                    if (signups.size() < signups.capacity())
                    {
                        _AddSignUp_Thrasher(signups, locationItem);
                    }

                    break;



                case Challenge::eSk8ChallengeIndicators_Signup_SBM:

                    if (signups.size() < signups.capacity())
                    {
                        _AddSignUp_SBM(signups, locationItem);
                    }

                    break;


                case Challenge::eSk8ChallengeIndicators_Signup_Tutorial:
                case Challenge::eSk8ChallengeIndicators_Teleporter:

                    if (signups.size() < signups.capacity())
                    {
                        _AddSignUp_Tutorial(signups, locationItem);
                    }

                    break;


                case Challenge::eSk8ChallengeIndicators_Obstacle:

                    if (obstacles.size() < obstacles.capacity())
                    {
                        _AddOstacle_Location(obstacles, locationItem);
                    }

                    break;

                default:
                    break;
                }
            }
        }
    }









    Challenge::cVisualIndicatorManager::tTriggerDataType *triggers = visualIndicatorManager.GetAllTriggerData();


    int numRaceGates = 0;
    int numSpotGates = 0;
    const Challenge::cVisualIndicatorManager::tTriggerDataType::iterator triggersEnd = triggers->end();
    for (Challenge::cVisualIndicatorManager::tTriggerDataType::iterator it = triggers->begin(); it != triggersEnd; ++it)
    {
        const Challenge::cVisualIndicatorManager::cTriggerItem &triggerItem = it->second;

        if (triggerItem.Enabled == true)
        {
            switch (triggerItem.IndicatorData)
            {
            case Challenge::eSk8ChallengeIndicators_Obstacle:

                if (obstacles.size() < obstacles.capacity())
                {
                    _AddOstacle_Trigger(obstacles, triggerItem);
                }

                break;

            case Challenge::eSk8ChallengeIndicators_RaceNextGate:
            case Challenge::eSk8ChallengeIndicators_RaceGates:
            case Challenge::eSk8ChallengeIndicators_RaceFinish:
                if (numRaceGates < VD_RaceGatesInfo::kVD_MaxRaceGates)
                {
                    if (_AddRaceGate(racegatedata.mRaceGates[numRaceGates], triggerItem))
                    {
                        ++numRaceGates;
                    }
                }

                break;

            case Challenge::eSk8ChallengeIndicators_SpotNextGates:
            case Challenge::eSk8ChallengeIndicators_SpotGates:
            case Challenge::eSk8ChallengeIndicators_SpotFinish:
                if (numSpotGates < VD_SpotGatesInfo::kVD_MaxSpotGates)
                {
                    if (_AddSpotGate(spotgatedata.mSpotGates[numSpotGates], triggerItem))
                    {
                        ++numSpotGates;
                    }
                }

                break;

            case Challenge::eSk8ChallengeIndicators_ChallengeBoundary:
                if (ChallengeBoundaries.size() < ChallengeBoundaries.capacity())
                {
                    _AddChallengeBoundary(ChallengeBoundaries, triggerItem);
                }

                break;

            case Challenge::eSk8ChallengeIndicators_FollowMeTarget:
                if (FollowMeTargets.size() < FollowMeTargets.capacity())
                {
                    _AddFollowMeTarget(FollowMeTargets, triggerItem);
                }

                break;

            default:
                break;
            }
        }
    }




    if (numRaceGates != 0)
    {
        const int padding = _CalcAlignment(location, __alignof(VD_RaceGatesInfo));
        location += padding;
        header.mNonPBDataLocation[kVS_RaceGates] = static_cast<short>(location);
        location += sizeof(VD_RaceGatesInfo);
    }



    if (numSpotGates != 0)
    {
        const int padding = _CalcAlignment(location, __alignof(VD_SpotGatesInfo));
        location += padding;
        header.mNonPBDataLocation[kVS_SpotGates] = static_cast<short>(location);
        location += sizeof(VD_SpotGatesInfo);
    }



    header.mNumChallengeBoundaries = static_cast<char>(ChallengeBoundaries.size());
    if (header.mNumChallengeBoundaries > 0)
    {
        const int padding = _CalcAlignment(location, __alignof(VD_BoxInfo));

        header.mNonPBDataLocation[kVS_ChallengeBoundaries] = static_cast<short>(location + padding);
        location += header.mNumChallengeBoundaries * sizeof(VD_BoxInfo) + padding;
    }



    header.mNumFollowMeTargets = static_cast<char>(FollowMeTargets.size());
    if (header.mNumFollowMeTargets > 0)
    {
        const int padding = _CalcAlignment(location, __alignof(VD_BoxInfo));

        header.mNonPBDataLocation[kVS_FollowMeTargets] = static_cast<short>(location + padding);
        location += header.mNumFollowMeTargets * sizeof(VD_BoxInfo) + padding;
    }



    header.mNumSignups = static_cast<char>(signups.size());
    if (header.mNumSignups > 0)
    {
        const int padding = _CalcAlignment(location, __alignof(VDWriter_Signup));

        header.mNonPBDataLocation[kVS_SignUps] = static_cast<short>(location + padding);
        location += header.mNumSignups * sizeof(VDWriter_Signup) + padding;
    }



    header.mNumObstacles = static_cast<char>(obstacles.size());
    if (header.mNumObstacles > 0)
    {
        const int padding = _CalcAlignment(location, __alignof(VDWriter_TransformInfo));

        header.mNonPBDataLocation[kVS_Obstacles] = static_cast<short>(location + padding);
        location += header.mNumObstacles * sizeof(VDWriter_TransformInfo) + padding;
    }

    return location - curlocation;
}

/// Not recorded: no highest sequence score visual style.
// 0x82E84788
#line 563
int VDWriter::_PreparePersonalBest_HighestSequenceScore_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend)
{
    return 0;
}

/// Not recorded: no longest sequence time visual style.
// 0x82E84798
#line 571
int VDWriter::_PreparePersonalBest_LongestSequenceInTime_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend)
{
    return 0;
}

/// Not recorded: no highest line score visual style.
// 0x82E847A8
#line 579
int VDWriter::_PreparePersonalBest_HighestLineScore_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend)
{
    return 0;
}

/// Not recorded: no longest line visual style.
// 0x82E847B8
#line 588
int VDWriter::_PreparePersonalBest_LongestLine_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend)
{
    return 0;
}

/// Not recorded: no longest chase visual style.
// 0x82E847C8
#line 597
int VDWriter::_PreparePersonalBest_LongestChase_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend)
{
    return 0;
}

/**
  \brief Records the longest grind personal best while grinding, once recorded or while its visual style runs.
  \param curlocation    Where the data would go in the frame.
  \param header         The frame header (receives the data location).
  \param pLocalSkater   The local skater.
  \param tricksbackend  The tricks back end (not used).
  \return               The bytes written (alignment included).
*/
// 0x82E86C80
#line 606
int VDWriter::_PreparePersonalBest_LongestGrind_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend)
{
    BE::StatsBackEnd *stats = static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS));





    int size = 0;
    const float grindLength = pLocalSkater->GetPhysOut()->GetScoring2()->GetCurrentGrindLength();
    const bool recorded = stats->HasPersonalBestBeenRecorded(BE::StatsBackEnd::ePersonalBests_Longest_Grind);
    if (grindLength > 0.0f || recorded || mPBData[kVS_PersonalBest_LongestGrind].mTimeInPBRecorded >= 0.0f)
    {
        // The grind uses percentage_basic_required (percentage_grindlength_required is never read), as the binary.
        size = _PreparePersonalBest(header, kVS_PersonalBest_LongestGrind, curlocation, recorded, grindLength, stats->GetPersonalBests(BE::StatsBackEnd::ePersonalBests_Longest_Grind), mPersonalBestsAttribs.percentage_basic_required());
    }
    else
    {

        mPBData[kVS_PersonalBest_LongestGrind].Reset();
    }

    return size;
}

/// Not recorded: no highest launch visual style.
// 0x82E847D8
#line 628
int VDWriter::_PreparePersonalBest_HighestLaunch_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend)
{
    return 0;
}

/// Not recorded: no longest air time visual style.
// 0x82E847E8
#line 637
int VDWriter::_PreparePersonalBest_LongestAirTime_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend)
{
    return 0;
}

/// Not recorded: no biggest drop visual style.
// 0x82E847F8
#line 645
int VDWriter::_PreparePersonalBest_BiggestDrop_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend)
{
    return 0;
}

/**
  \brief Records the longest manual personal best while in a manual, once recorded or while its visual style
         runs.
  \param curlocation    Where the data would go in the frame.
  \param header         The frame header (receives the data location).
  \param pLocalSkater   The local skater.
  \param tricksbackend  The tricks back end (not used).
  \return               The bytes written (alignment included).
*/
// 0x82E86D78
#line 653
int VDWriter::_PreparePersonalBest_LongestManual_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend)
{
    BE::StatsBackEnd *stats = static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS));





    int size = 0;
    const bool recorded = stats->HasPersonalBestBeenRecorded(BE::StatsBackEnd::ePersonalBests_Longest_Manual);
    const float manualLength = pLocalSkater->GetPhysOut()->GetScoring2()->GetManualLength();
    if (manualLength > 0.0f || recorded || mPBData[kVS_PersonalBest_LongestManual].mTimeInPBRecorded >= 0.0f)
    {
        size = _PreparePersonalBest(header, kVS_PersonalBest_LongestManual, curlocation, recorded, manualLength, stats->GetPersonalBests(BE::StatsBackEnd::ePersonalBests_Longest_Manual), mPersonalBestsAttribs.percentage_manuallength_required());
    }
    else
    {

        mPBData[kVS_PersonalBest_LongestManual].Reset();
    }

    return size;
}

/**
  \brief Records the longest powerslide personal best while powersliding, once recorded or while its visual
         style runs.
  \param curlocation    Where the data would go in the frame.
  \param header         The frame header (receives the data location).
  \param pLocalSkater   The local skater.
  \param tricksbackend  The tricks back end (not used).
  \return               The bytes written (alignment included).
*/
// 0x82E86E78
#line 673
int VDWriter::_PreparePersonalBest_LongestPowerSlide_Data(int curlocation, VD_ReplayHeader &header, const Sk8::Actor *pLocalSkater, Sk8::BE::TricksBackEnd *tricksbackend)
{
    BE::StatsBackEnd *stats = static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS));





    int size = 0;
    const bool recorded = stats->HasPersonalBestBeenRecorded(BE::StatsBackEnd::ePersonalBests_Longest_Powerslide);
    const float powerslideLength = pLocalSkater->GetPhysOut()->GetScoring2()->GetPowerslideLength();
    if (powerslideLength > 0.0f || recorded || mPBData[kVS_PersonalBest_LongestPowerSlide].mTimeInPBRecorded >= 0.0f)
    {
        size = _PreparePersonalBest(header, kVS_PersonalBest_LongestPowerSlide, curlocation, recorded, powerslideLength, stats->GetPersonalBests(BE::StatsBackEnd::ePersonalBests_Longest_Powerslide), mPersonalBestsAttribs.percentage_longestpowerslide_required());
    }
    else
    {

        mPBData[kVS_PersonalBest_LongestPowerSlide].Reset();
    }

    return size;
}

/**
  \brief Updates a personal best visual style and records it: running after a new record (time since it was
         recorded), just recorded, broken (time since broken) or getting close (normalized progress from
         percent_required of the best to the best); otherwise it is reset and nothing is recorded.
  \param header            The frame header (receives the data location).
  \param vseffect          The personal best.
  \param curlocation       Where the data would go in the frame.
  \param just_updated      Whether the best was just recorded.
  \param cur_value         The current value.
  \param best_value        The best value.
  \param percent_required  The fraction of the best from which the progress shows.
  \return                  The bytes written (alignment included), 0 when nothing is recorded.
*/
// 0x82E85B78
#line 695
int VDWriter::_PreparePersonalBest(VD_ReplayHeader &header, eVisualStylePersonalBests vseffect, int curlocation, bool just_updated, float cur_value, float best_value, float percent_required)
{
    VD_PersonalBestInfo &pbData = mPBData[vseffect];
    int size = 0;

    bool hasData = false;
    if (pbData.mTimeInPBRecorded >= 0.0f)
    {
        // A new record is showing.

        hasData = true;
        pbData.mTimeInPBRecorded += kUpdateTime;
        pbData.mNormalizedUntilBroken = 1.0f;
        pbData.mRecorded = 1;
    }
    else if (just_updated)
    {
        // Just recorded.







        pbData.mTimeInPBRecorded = 0.0f;
        pbData.mTimeInPBBroken = 0.0f;
        hasData = true;
        pbData.mNormalizedUntilBroken = 1.0f;
        pbData.mRecorded = 1;
    }
    else if (best_value > 0.0f)
    {

        const float ratio = cur_value / best_value;






        if (ratio >= 1.0f)
        {
            // Broken.
            pbData.mTimeInPBRecorded = -1.0f;
            hasData = true;
            pbData.mNormalizedUntilBroken = 1.0f;
            pbData.mRecorded = 0;
            pbData.mTimeInPBBroken += kUpdateTime;
        }
        else if (ratio > percent_required)
        {
            const float requiredValue = best_value * percent_required;




            pbData.mTimeInPBBroken = 0.0f;

            pbData.mTimeInPBRecorded = -1.0f;
            hasData = true;
            pbData.mRecorded = 0;
            pbData.mNormalizedUntilBroken = (cur_value - requiredValue) / (best_value - requiredValue);
        }
        else
        {
            pbData.Reset();
        }
    }
    else
    {
        pbData.Reset();
    }

    if (hasData)
    {
        const int padding = _CalcAlignment(curlocation, __alignof(VD_PersonalBestInfo));

        header.mPBDataLocation[vseffect] = static_cast<short>(curlocation + padding);
        size = padding + sizeof(VD_PersonalBestInfo);
    }

    return size;
}

/**
  \brief Records the larger of the challenge objective and challenge won visual style values while either
         runs (each for the length of its graph after its message).
  \param curlocation    Where the data would go in the frame.
  \param header         The frame header (receives the data location).
  \param challengedata  Receives the data.
  \return               The bytes written (alignment included), 0 when neither runs.
*/
// 0x82E84808
#line 781
int VDWriter::_PrepareChallengeData(int curlocation, VD_ReplayHeader &header, VD_ChallengeInfo &challengedata)
{
    int size = 0;




    float objectiveValue = -1.0f;
    if (mTimeSinceChallengeObjective >= 0.0f)
    {
        const PointNegGraphData16 &objectiveGraph = mChallengeObjectivesAttribs.objective_complete_over_time();
        objectiveValue = objectiveGraph.Evaluate(mTimeSinceChallengeObjective);
        mTimeSinceChallengeObjective += kUpdateTime;
        if (mTimeSinceChallengeObjective > objectiveGraph.max_x)
        {
            mTimeSinceChallengeObjective = -1.0f;
        }
    }

    float wonValue = -1.0f;
    if (mTimeSinceWinChallenge >= 0.0f)
    {
        const PointNegGraphData16 &wonGraph = mChallengeObjectivesAttribs.challenge_won_over_time();
        wonValue = wonGraph.Evaluate(mTimeSinceWinChallenge);

        mTimeSinceWinChallenge += kUpdateTime;

        if (mTimeSinceWinChallenge > wonGraph.max_x)
        {

            mTimeSinceWinChallenge = -1.0f;
        }
    }

    const float value = rw::math::Max(objectiveValue, wonValue);
    if (value >= 0.0f)
    {



        challengedata.mNormalizedChallengeValue = value;
        const int padding = _CalcAlignment(curlocation, __alignof(VD_ChallengeInfo));
        header.mNonPBDataLocation[kVS_Challenge] = static_cast<short>(curlocation + padding);
        size = padding + sizeof(VD_ChallengeInfo);
    }

    return size;
}

/**
  \brief Writes the frame's visual director data: the header, then each visual style's record that is
         active (bail, out of bounds, gates, boundaries, follow-me targets, sign-ups, obstacles, challenge,
         personal bests outside tutorials), and updates the personal best slow motion.
  \param provider  The data provider of the frame.
  \param sim       The simulation.
*/
// 0x82E8BA88
#line 833
void VDWriter::WriteData(DataSystem::DataProvider *provider, const Sk8::Simulation &sim)
{
    VD_ReplayHeader Out_Header;
    VD_BailInfo Out_BailInfo;
    VD_OutOfBoundsInfo Out_OutOfBoundsInfo;
    VD_RaceGatesInfo Out_RaceGatesInfo;
    VD_SpotGatesInfo Out_SpotGatesInfo;
    tBoxInfos Out_ChallengeBoundaries;
    tBoxInfos Out_FollowMeTargets;
    tSignups Out_Signups;
    tTransforms Out_Obstacles;
    VD_ChallengeInfo Out_ChallengeInfo;




    const Sk8::Actor *pLocalSkater = sim.GetSkaterManager().GetLocal();
    SK8_ONLINE(pLocalSkater = Sk8Online::CameraSkater(pLocalSkater);)   // online: while watching a player, the own skater stands in



    Out_Header.mSimTick = sim.GetGameTick();
    Out_Header.mFunMeter._value = 0.0f;
    Out_Header.mHighSpeed._value = 0.0f;

    if (pLocalSkater != NULL)
    {
        Out_Header.mHighSpeed._value = rw::math::vpu::Magnitude(pLocalSkater->GetVelocity());
        Out_Header.mFunMeter._value = CalcFunMeter(pLocalSkater, Out_Header.mHighSpeed._value);

        int location = sizeof(VD_ReplayHeader);
        location += _PrepareBailData(location, Out_Header, Out_BailInfo, pLocalSkater);
        location += _PrepareOutOfBoundsData(location, Out_Header, Out_OutOfBoundsInfo);
        location += _PrepareChallengeVisualIndicators(location, Out_Header, pLocalSkater, Out_RaceGatesInfo, Out_SpotGatesInfo, Out_ChallengeBoundaries, Out_FollowMeTargets, Out_Signups, Out_Obstacles);
        location += _PrepareChallengeData(location, Out_Header, Out_ChallengeInfo);

        if (BE::MissionBackEndManager::GetActiveMissionType() != Challenge::eChallengeTypes_Tutorial)
        {
            BE::TricksBackEnd *tricksBackEnd = static_cast<BE::TricksBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS));
            if (tricksBackEnd != NULL)
            {
                location += _PreparePersonalBest_HighestSequenceScore_Data(location, Out_Header, pLocalSkater, tricksBackEnd);
                location += _PreparePersonalBest_LongestSequenceInTime_Data(location, Out_Header, pLocalSkater, tricksBackEnd);
                location += _PreparePersonalBest_HighestLineScore_Data(location, Out_Header, pLocalSkater, tricksBackEnd);
                location += _PreparePersonalBest_LongestLine_Data(location, Out_Header, pLocalSkater, tricksBackEnd);
                location += _PreparePersonalBest_LongestChase_Data(location, Out_Header, pLocalSkater, tricksBackEnd);
                location += _PreparePersonalBest_LongestGrind_Data(location, Out_Header, pLocalSkater, tricksBackEnd);
                location += _PreparePersonalBest_HighestLaunch_Data(location, Out_Header, pLocalSkater, tricksBackEnd);
                location += _PreparePersonalBest_LongestAirTime_Data(location, Out_Header, pLocalSkater, tricksBackEnd);
                location += _PreparePersonalBest_BiggestDrop_Data(location, Out_Header, pLocalSkater, tricksBackEnd);
                location += _PreparePersonalBest_LongestManual_Data(location, Out_Header, pLocalSkater, tricksBackEnd);
                location += _PreparePersonalBest_LongestPowerSlide_Data(location, Out_Header, pLocalSkater, tricksBackEnd);
            }
        }
    }
    SK8_ONLINE(Sk8Online::SubmitVisuals(&Out_Header, &Out_BailInfo, &Out_OutOfBoundsInfo);)   // online: a watched player's look




    _UpdatePBs_And_Slow_Motion();







    provider->SubmitData(&Out_Header, sizeof(VD_ReplayHeader), __alignof(VD_ReplayHeader));



    if (Out_Header.mNonPBDataLocation[kVS_Bail] > 0)
    {
        provider->SubmitData(&Out_BailInfo, sizeof(VD_BailInfo), __alignof(VD_BailInfo));
    }
    if (Out_Header.mNonPBDataLocation[kVS_OutOfBounds] > 0)
    {

        provider->SubmitData(&Out_OutOfBoundsInfo, sizeof(VD_OutOfBoundsInfo), __alignof(VD_OutOfBoundsInfo));
    }
    if (Out_Header.mNonPBDataLocation[kVS_RaceGates] > 0)
    {
        provider->SubmitData(&Out_RaceGatesInfo, sizeof(VD_RaceGatesInfo), __alignof(VD_RaceGatesInfo));
    }
    if (Out_Header.mNonPBDataLocation[kVS_SpotGates] > 0)
    {

        provider->SubmitData(&Out_SpotGatesInfo, sizeof(VD_SpotGatesInfo), __alignof(VD_SpotGatesInfo));

    }
    if (Out_Header.mNonPBDataLocation[kVS_ChallengeBoundaries] > 0)
    {
        provider->SubmitData(Out_ChallengeBoundaries.data(), Out_ChallengeBoundaries.size() * sizeof(VD_BoxInfo), __alignof(VD_BoxInfo));
    }
    if (Out_Header.mNonPBDataLocation[kVS_FollowMeTargets] > 0)
    {
        provider->SubmitData(Out_FollowMeTargets.data(), Out_FollowMeTargets.size() * sizeof(VD_BoxInfo), __alignof(VD_BoxInfo));

    }
    if (Out_Header.mNonPBDataLocation[kVS_SignUps] > 0)
    {
        provider->SubmitData(Out_Signups.data(), Out_Signups.size() * sizeof(VDWriter_Signup), __alignof(VDWriter_Signup));
    }
    if (Out_Header.mNonPBDataLocation[kVS_Obstacles] > 0)
    {

        provider->SubmitData(Out_Obstacles.data(), Out_Obstacles.size() * sizeof(VDWriter_TransformInfo), __alignof(VDWriter_TransformInfo));
    }
    if (Out_Header.mNonPBDataLocation[kVS_Challenge] > 0)
    {
        provider->SubmitData(&Out_ChallengeInfo, sizeof(VD_ChallengeInfo), __alignof(VD_ChallengeInfo));
    }




    for (int pb = kVS_First_PB; pb < kVS_Num_PB; ++pb)
    {
        if (Out_Header.mPBDataLocation[pb] > 0)
        {
            provider->SubmitData(&mPBData[pb], sizeof(VD_PersonalBestInfo), __alignof(VD_PersonalBestInfo));
        }
    }



    // Out of bounds lasts one frame unless the amount is sent again.
    mOutOfBoundaryAmount = -1.0f;
}

#line 963
static cVarBoolRef kbDrawFunMeter("Systems_FunMeter", "kbDrawFunMeter", "Draw Fun Meter", false, NULL);

/**
  \brief Updates the fun meter: an input meter that rises while the player gives input and falls while there
         is none, combined with the speed (capped by speed_and_input_to_max_fun) and the momentum multiplier,
         each smoothed; the value is the larger of the two. Draws the debug graphs when kbDrawFunMeter is set.
  \param pLocalSkater  The local skater.
  \param speed         The skater's speed.
  \return              The fun meter value.
*/
// 0x82E85DD0
#line 971
float VDWriter::CalcFunMeter(const Sk8::Actor *pLocalSkater, float speed)
{
    XCORE_ASSERT_MSG(pLocalSkater != NULL, "Can't call CalcFunMeter without a Skater!\n");










    // Per-frame steps of the input meter: one level of fun per Seconds_For_Input_To_Go_Down/Up.
    const float inputDownStep = ((1.0f / kfUpdateHz) / mFunMeterAttribs.Seconds_For_Input_To_Go_Down()) * (1.0f / mFunMeterAttribs.Num_Levels_Of_Fun());
    const float inputUpStep = ((1.0f / kfUpdateHz) / mFunMeterAttribs.Seconds_For_Input_To_Go_Up()) * (1.0f / mFunMeterAttribs.Num_Levels_Of_Fun());

    float inputMeter;
    if (GetPhysOutVar(pLocalSkater->GetPhysOut(), Animation, IsNoInput))

    {

        inputMeter = mFunMeterData.mInputMeter - inputDownStep;
    }
    else
    {
        inputMeter = mFunMeterData.mInputMeter + inputUpStep;
    }


    mFunMeterData.mInputMeter = rw::math::Clamp(inputMeter, 0.0f, 1.0f);
    mFunMeter_Input.Update(mFunMeterData.mInputMeter);





    const float speedValue = mFunMeterAttribs.speed_to_fun().Evaluate(speed);
    const float maxFun = mFunMeterAttribs.speed_and_input_to_max_fun().Evaluate(speed);
    const float inputAndSpeed = rw::math::Min(rw::math::Max(mFunMeterData.mInputMeter, speedValue), maxFun);
    const float smoothedInputAndSpeed = inputAndSpeed * (1.0f - mFunMeterAttribs.InputAndSpeed_Smoothness()) + mFunMeterAttribs.InputAndSpeed_Smoothness() * mFunMeterData.mLastInputSpeedValue;
    mFunMeter_Speed.Update(speedValue);
    mFunMeter_InputAndSpeed.Update(smoothedInputAndSpeed);

    const float multiplierValue = mFunMeterAttribs.multiplier_to_fun().Evaluate(GetPhysOutVar(pLocalSkater->GetPhysOut(), Scoring2, MomentumMeterMultiplier));
    const float smoothedMultiplier = (1.0f - mFunMeterAttribs.Multiplier_Smoothness()) * multiplierValue + mFunMeterData.mLastMultiplierValue * mFunMeterAttribs.Multiplier_Smoothness();
    mFunMeter_Multiplier.Update(multiplierValue);

    mFunMeterData.mLastMultiplierValue = smoothedMultiplier;
    mFunMeterData.mLastInputSpeedValue = smoothedInputAndSpeed;
    const float funMeter = rw::math::Max(smoothedInputAndSpeed, smoothedMultiplier);
    mFunMeter_Value.Update(funMeter);


























    if (kbDrawFunMeter)
    {
        Debug::DebugOverlayScope scope(this, Debug::DebugOverlayScope::ET_Default);

        mFunMeter_Value.Draw();
        mFunMeter_InputAndSpeed.Draw();
        mFunMeter_Input.Draw();
        mFunMeter_Speed.Draw();
        mFunMeter_Multiplier.Draw();
    }


    return funMeter;
}

/**
  \brief Ages the personal best visual styles (a new record shows for the length of slow_down_after_new_pb)
         and, while a record is showing or a best was just broken, slows the simulation down: the smallest
         slow down of all (the graph's value for a new record, slow_down_percent_on_broken_record for a broken
         best) sets the sim rate for one tick.
*/
// 0x82E894E0
#line 1064
void VDWriter::_UpdatePBs_And_Slow_Motion()
{






    const float brokenRecordSlowDown = mPersonalBestsAttribs.slow_down_percent_on_broken_record();
    float slowDown = -1.0f;




    const PointNegGraphData16 &newRecordGraph = mPersonalBestsAttribs.slow_down_after_new_pb();
    const float newRecordTime = newRecordGraph.max_x;
    for (int pb = kVS_First_PB; pb < kVS_Num_PB; ++pb)
    {
        VD_PersonalBestInfo &pbData = mPBData[pb];
        if (pbData.mTimeInPBRecorded > newRecordTime)
        {
            pbData.Reset();
        }
        else
        {
            float pbSlowDown = 0.0f;
            if (pbData.mRecorded == 1)
            {
                pbSlowDown = newRecordGraph.Evaluate(pbData.mTimeInPBRecorded);
                if (pbSlowDown <= 0.0f)
                {
                    pbSlowDown = 0.01f;
                }
            }
            else if (pbData.mNormalizedUntilBroken == 1.0f)
            {
                pbSlowDown = brokenRecordSlowDown;
            }

            if (pbSlowDown > 0.0f)
            {
                if (slowDown > 0.0f)
                {
                    slowDown = rw::math::Min(slowDown, pbSlowDown);
                }
                else
                {
                    slowDown = pbSlowDown;
                }
            }
        }
    }

    if (slowDown > 0.0f)
    {
        cMsgSetSimRate msg(kUpdateTime / slowDown, 1);
        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }
}

} // namespace VisualDirector
} // namespace Sk8
