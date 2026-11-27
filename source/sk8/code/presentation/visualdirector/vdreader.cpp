// (c) Electronic Arts. All Rights Reserved.
/// \file
/// VDReaderData and VDReader: decode the visual director data of a recorded frame for presentation.
#include "vdreader.h"

#include "anim/shared/quatcompress.h"
#include "be/be_game.h"
#include "be/be_profile.h"
#include "presentation/presentationtypes.h"
#include "rw/math/vpu/detail/matrix44_operation_inline.h"
#include "singletons/theprintchannelmanager.h"

namespace Sk8 {
namespace VisualDirector {

/// Default-constructs every record (gates invalid, personal bests unrecorded), then clears the rest.
// 0x82E86F78
#line 19
VDReaderData::VDReaderData()
{
    Reset();
}

/// Clears the frame's data: no bail, out of bounds, gates, records, challenge or personal bests.
// 0x82E84A18
#line 27
void VDReaderData::Reset()
{
    fFunMeter = 0.0f;
    fFunMeterForRender = 0.0f;
    bBail = false;
    bIsBailForRender = false;
    fBailTime = 0.0f;
    fBailSeverity = 0.0f;
    fHeadImpactForce = 0.0f;
    fNormalizedTimeInHeadImpact = 0.0f;
    fTimeInRecoveryState = 0.0f;
    bInRecoveryState = false;
    bOutOfBounds = false;
    fOutOfBoundsAmount = 0.0f;
    bRaceGates = false;
    bSpotGates = false;
    mNumChallengeBoundaries = 0;
    mNumFollowMeTargets = 0;
    mNumSignUps = 0;
    mNumObstacles = 0;
    bChallengeInfo = false;
#line 56
    for (int pb = 0; pb < kVS_Num_PB; ++pb)
    {
        bPersonalBest[pb] = false;
        sPersonalBestInfo[pb].Reset();
    }
}

static cVarFloatRef kDefaultFunMeterSettingWhenOff("Systems_FunMeter", "kDefaultFunMeterSettingWhenOff", "Fun Meter when Off", 0.5f, 0.0f, 1.0f, NULL);

typedef SingletonHolder<PrintChannelMan, DynamicMemorySingletonTypeTraits<PrintChannelMan> > ThePrintChannelMan;

/**
  \brief Decodes a recorded frame: the VD_ReplayHeader at the start of the frame data gives the fun meter and
         the offset of each visual style's record (0 or less: not recorded this frame). Sign-up and obstacle
         transforms are recorded compressed (CompressedFromMatrix44Affine) and expanded to matrices here.
  \param data     The restored frame data.
  \param percent  Interpolation position within the frame (not used).
  \param outData  Receives the decoded data.
*/
// 0x82E871A0
#line 71
void VDReader::ReadData(const DataSystem::IRestoreable::RestoreData &data, float percent, VDReaderData &outData)
{
    const char *const frameData = static_cast<const char *>(data.mRestoreDataContainer[0].pdata);
    const VD_ReplayHeader *const header = reinterpret_cast<const VD_ReplayHeader *>(frameData);

    // The fun meter
    outData.fFunMeterForRender = outData.fFunMeter = header->mFunMeter._value;

    // Bail
    const short bailLocation = header->mNonPBDataLocation[kVS_Bail];

    outData.bBail = bailLocation > 0;
    outData.bIsBailForRender = outData.bBail;
    if (outData.bBail)
    {
        const VD_BailInfo *bailInfo = reinterpret_cast<const VD_BailInfo *>(frameData + bailLocation);

        outData.fBailTime = bailInfo->mTimeInWipeout;
        outData.fBailSeverity = bailInfo->mNormalizedBailValue;
        outData.fHeadImpactForce = bailInfo->mHeadImpactForce;
        outData.fNormalizedTimeInHeadImpact = bailInfo->mNormalizedHeadImpactTime;
        outData.bInRecoveryState = bailInfo->mIsInRecoveryState;
        outData.fTimeInRecoveryState = bailInfo->mTimeInWipeoutRecoveryState;
    }

    // In free skate with the fun meter switched off in the profile options, the meter shows a fixed value and
    // the bail look is not rendered.

    switch (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode)
    {
    case BE::CommonBackEnd::GM_NoProfileFreeSkate:
    case BE::CommonBackEnd::GM_ProfileFreeSkate:
    case BE::CommonBackEnd::GM_OnlineFreeSkate:
        {


            BE::ProfileBackEnd *profile = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
            if (profile != NULL)
            {
                if (!profile->GetFunMeter())
                {
                    // The fun meter option is off.

                    outData.fFunMeterForRender = kDefaultFunMeterSettingWhenOff;
                    outData.bIsBailForRender = false;
                }
            }
        }
        break;

    default:
        break;
    }



    // Out of bounds
    const short outOfBoundsLocation = header->mNonPBDataLocation[kVS_OutOfBounds];
    outData.bOutOfBounds = outOfBoundsLocation > 0;
    if (outData.bOutOfBounds)
    {
        const VD_OutOfBoundsInfo *outOfBoundsInfo = reinterpret_cast<const VD_OutOfBoundsInfo *>(frameData + outOfBoundsLocation);

        outData.fOutOfBoundsAmount = outOfBoundsInfo->mNormalizedAmountOutOfBoundsValue;
    }


    // Race gates
    const short raceGatesLocation = header->mNonPBDataLocation[kVS_RaceGates];
    outData.bRaceGates = raceGatesLocation > 0;
    if (outData.bRaceGates)
    {


        rw::core::stdc::MemCopy(&outData.sRaceGates, frameData + raceGatesLocation, sizeof(VD_RaceGatesInfo));
    }


    // Spot gates
    const short spotGatesLocation = header->mNonPBDataLocation[kVS_SpotGates];
    outData.bSpotGates = spotGatesLocation > 0;
    if (outData.bSpotGates)
    {


        rw::core::stdc::MemCopy(&outData.sSpotGates, frameData + spotGatesLocation, sizeof(VD_SpotGatesInfo));
    }

    // Challenge boundaries: the count is kept as recorded, at most kVDReaderData_Max_ChallengeBoundaries are copied.
    outData.mNumChallengeBoundaries = header->mNumChallengeBoundaries;
    if (outData.mNumChallengeBoundaries != 0)
    {
        const int numToCopy = rw::math::Min(outData.mNumChallengeBoundaries, static_cast<int>(VDReaderData::kVDReaderData_Max_ChallengeBoundaries));
        rw::core::stdc::MemCopy(outData.sVDReader_ChallengeBoundaries, frameData + header->mNonPBDataLocation[kVS_ChallengeBoundaries], sizeof(VD_BoxInfo) * numToCopy);
    }

    outData.mNumFollowMeTargets = header->mNumFollowMeTargets;
    if (outData.mNumFollowMeTargets != 0)
    {
        const int numToCopy = rw::math::Min(outData.mNumFollowMeTargets, static_cast<int>(VDReaderData::kVDReaderData_Max_FollowMeTargets));
        rw::core::stdc::MemCopy(outData.sVDReader_FollowMeTargets, frameData + header->mNonPBDataLocation[kVS_FollowMeTargets], sizeof(VD_BoxInfo) * numToCopy);
    }
    // Sign-ups: compressed transform and type
    outData.mNumSignUps = header->mNumSignups;
    if (outData.mNumSignUps > 0)
    {
        const int numToCopy = rw::math::Min(outData.mNumSignUps, static_cast<int>(VDReaderData::kVDReaderData_Max_Signups));

        const VDWriter_Signup *signups = reinterpret_cast<const VDWriter_Signup *>(frameData + header->mNonPBDataLocation[kVS_SignUps]);
        for (int i = 0; i < numToCopy; ++i)
        {


            outData.sVDReader_Signups[i].mTransform = rw::math::vpu::Matrix44FromQuatPos(QuatPosFromCompressed(signups[i].mTransform));


            outData.sVDReader_Signups[i].mSignupType = signups[i].GetSignupType();
        }
    }
    // Obstacles: compressed transform
    outData.mNumObstacles = header->mNumObstacles;
    if (outData.mNumObstacles > 0)
    {
        const int numToCopy = rw::math::Min(outData.mNumObstacles, static_cast<int>(VDReaderData::kVDReaderData_Max_Obstacles));

        const VDWriter_TransformInfo *obstacles = reinterpret_cast<const VDWriter_TransformInfo *>(frameData + header->mNonPBDataLocation[kVS_Obstacles]);
        for (int i = 0; i < numToCopy; ++i)
        {


            outData.sVDReader_Obstacles[i].mTransform = rw::math::vpu::Matrix44FromQuatPos(QuatPosFromCompressed(obstacles[i].mTransform));
        }
    }



    // Challenge progress
    const short challengeLocation = header->mNonPBDataLocation[kVS_Challenge];
    outData.bChallengeInfo = challengeLocation > 0;
    if (outData.bChallengeInfo)
    {


        rw::core::stdc::MemCopy(&outData.sChallengeInfo, frameData + challengeLocation, sizeof(VD_ChallengeInfo));
    }


    // Personal bests
    for (int pb = kVS_First_PB; pb < kVS_Num_PB; ++pb)
    {
        const short pbLocation = header->mPBDataLocation[pb];
        outData.bPersonalBest[pb] = pbLocation > 0;

        if (outData.bPersonalBest[pb])
        {


            rw::core::stdc::MemCopy(&outData.sPersonalBestInfo[pb], frameData + pbLocation, sizeof(VD_PersonalBestInfo));
        }
    }


    // Debug output of the frame's data

    if (ThePrintChannelMan::Get().IsChannelEnabled("VisualDirector"))
    {
        XCORE_PRINT("VisualDirector", "*****************************************\n");
        XCORE_PRINT("VisualDirector", "* Visual Director Info for frame %d\n", header->mSimTick);
        XCORE_PRINT("VisualDirector", "*\tHeader Data:\n");
        XCORE_PRINT("VisualDirector", "*\t\tFun Meter = %0.3f\n", header->mFunMeter._value);
        XCORE_PRINT("VisualDirector", "*\t\tSpeed = %0.3f m/s\n", header->mHighSpeed._value);


        if (outData.bBail)
        {
            XCORE_PRINT("VisualDirector", "*\tBail Data:\n");


            XCORE_PRINT("VisualDirector", "*\t\tTime In %0.3fs\n", outData.fBailTime);
            XCORE_PRINT("VisualDirector", "*\t\tNormalized Bail amount %0.3f/1.0f\n", outData.fBailSeverity);
            XCORE_PRINT("VisualDirector", "*\t\tHead Impact Force = %0.3f\n", outData.fHeadImpactForce);
            XCORE_PRINT("VisualDirector", "*\t\tNormalized Time In Head Impact = %0.3f\n", outData.fNormalizedTimeInHeadImpact);
            XCORE_PRINT("VisualDirector", "*\t\tIn Recovery %d\n", outData.bInRecoveryState);
            XCORE_PRINT("VisualDirector", "*\t\tTime In Recovery %0.3f\n", outData.fTimeInRecoveryState);
        }



        if (outData.bOutOfBounds)
        {
            XCORE_PRINT("VisualDirector", "*\tOut Of Bounds Data:\n");

            XCORE_PRINT("VisualDirector", "*\t\tNormalized Out Of Bounds amount %0.3f/1.0f\n", outData.fOutOfBoundsAmount);
        }



        if (outData.bRaceGates)
        {
            XCORE_PRINT("VisualDirector", "*\tRace Gates Data:\n");


            for (int i = 0; i < VD_RaceGatesInfo::kVD_MaxRaceGates; ++i)
            {
                const VD_RaceGate &gate = outData.sRaceGates.mRaceGates[i];

                if (gate.IsValid())
                {
                    XCORE_PRINT("VisualDirector", "*\t\tValid Gate = %d\n", i);
                    XCORE_PRINT("VisualDirector", "*\t\t\tIs Finish Line = %d\n", gate.IsFinishLine());
                    XCORE_PRINT("VisualDirector", "*\t\t\tIs Next Gate = %d\n", gate.IsNextGate());
                    XCORE_PRINT("VisualDirector", "*\t\t\tValue = %d\n", gate.GetGateValue());

                    const rw::math::vpu::Matrix44Affine &mat = gate.mFullTransform;

                    XCORE_PRINT("VisualDirector", "*\t\t\tTransform Mat = (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.XAxis().GetX()), static_cast<float>(mat.XAxis().GetY()), static_cast<float>(mat.XAxis().GetZ()));
                    XCORE_PRINT("VisualDirector", "*\t\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.YAxis().GetX()), static_cast<float>(mat.YAxis().GetY()), static_cast<float>(mat.YAxis().GetZ()));
                    XCORE_PRINT("VisualDirector", "*\t\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.ZAxis().GetX()), static_cast<float>(mat.ZAxis().GetY()), static_cast<float>(mat.ZAxis().GetZ()));
                    XCORE_PRINT("VisualDirector", "*\t\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.WAxis().GetX()), static_cast<float>(mat.WAxis().GetY()), static_cast<float>(mat.WAxis().GetZ()));

                    const rw::math::vpu::Vector3 &size = gate.mSize;

                    XCORE_PRINT("VisualDirector", "*\t\t\tSize = (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(size.GetX()), static_cast<float>(size.GetY()), static_cast<float>(size.GetZ()));
                }
                else
                {
                    XCORE_PRINT("VisualDirector", "*\t\tInvalid Gate = %d\n", i);
                }
            }
        }

        if (outData.bSpotGates)
        {


            XCORE_PRINT("VisualDirector", "*\tSpot Gates Data:\n");


            for (int i = 0; i < VD_SpotGatesInfo::kVD_MaxSpotGates; ++i)
            {
                const VD_Gate &gate = outData.sSpotGates.mSpotGates[i];

                if (gate.IsValid())
                {
                    XCORE_PRINT("VisualDirector", "*\t\tValid Gate = %d\n", i);
                    XCORE_PRINT("VisualDirector", "*\t\t\tIs Finish Line = %d\n", gate.IsFinishLine());
                    XCORE_PRINT("VisualDirector", "*\t\t\tIs Next Gate = %d\n", gate.IsNextGate());

                    const rw::math::vpu::Matrix44Affine &mat = gate.mFullTransform;

                    XCORE_PRINT("VisualDirector", "*\t\t\tTransform Mat = (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.XAxis().GetX()), static_cast<float>(mat.XAxis().GetY()), static_cast<float>(mat.XAxis().GetZ()));
                    XCORE_PRINT("VisualDirector", "*\t\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.YAxis().GetX()), static_cast<float>(mat.YAxis().GetY()), static_cast<float>(mat.YAxis().GetZ()));
                    XCORE_PRINT("VisualDirector", "*\t\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.ZAxis().GetX()), static_cast<float>(mat.ZAxis().GetY()), static_cast<float>(mat.ZAxis().GetZ()));
                    XCORE_PRINT("VisualDirector", "*\t\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.WAxis().GetX()), static_cast<float>(mat.WAxis().GetY()), static_cast<float>(mat.WAxis().GetZ()));

                    const rw::math::vpu::Vector3 &size = gate.mSize;

                    XCORE_PRINT("VisualDirector", "*\t\t\tSize = (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(size.GetX()), static_cast<float>(size.GetY()), static_cast<float>(size.GetZ()));
                }
                else
                {
                    XCORE_PRINT("VisualDirector", "*\t\tInvalid Gate = %d\n", i);
                }
            }
        }

        if (outData.mNumChallengeBoundaries > 0)
        {



            XCORE_PRINT("VisualDirector", "*\tChallenge Boundary Data:\n");
            for (int i = 0; i < outData.mNumChallengeBoundaries; ++i)
            {
                const VD_BoxInfo &box = outData.sVDReader_ChallengeBoundaries[i];
                const rw::math::vpu::Matrix44Affine &mat = box.mFullTransform;
                const rw::math::vpu::Vector3 &size = box.mSize;


                XCORE_PRINT("VisualDirector", "*\tChallenge Boundary #%d\n", i);
                XCORE_PRINT("VisualDirector", "*\t\tTransform Mat = (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.XAxis().GetX()), static_cast<float>(mat.XAxis().GetY()), static_cast<float>(mat.XAxis().GetZ()));
                XCORE_PRINT("VisualDirector", "*\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.YAxis().GetX()), static_cast<float>(mat.YAxis().GetY()), static_cast<float>(mat.YAxis().GetZ()));
                XCORE_PRINT("VisualDirector", "*\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.ZAxis().GetX()), static_cast<float>(mat.ZAxis().GetY()), static_cast<float>(mat.ZAxis().GetZ()));
                XCORE_PRINT("VisualDirector", "*\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.WAxis().GetX()), static_cast<float>(mat.WAxis().GetY()), static_cast<float>(mat.WAxis().GetZ()));

                XCORE_PRINT("VisualDirector", "*\t\t\tSize = (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(size.GetX()), static_cast<float>(size.GetY()), static_cast<float>(size.GetZ()));
            }
        }



        if (outData.mNumFollowMeTargets > 0)
        {
            XCORE_PRINT("VisualDirector", "*\tFollow Me Targets Data:\n");
            for (int i = 0; i < outData.mNumFollowMeTargets; ++i)
            {
                const VD_BoxInfo &box = outData.sVDReader_FollowMeTargets[i];
                const rw::math::vpu::Matrix44Affine &mat = box.mFullTransform;
                const rw::math::vpu::Vector3 &size = box.mSize;
                XCORE_PRINT("VisualDirector", "*\tFollow Me Target #%d\n", i);
                XCORE_PRINT("VisualDirector", "*\t\tTransform Mat = (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.XAxis().GetX()), static_cast<float>(mat.XAxis().GetY()), static_cast<float>(mat.XAxis().GetZ()));
                XCORE_PRINT("VisualDirector", "*\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.YAxis().GetX()), static_cast<float>(mat.YAxis().GetY()), static_cast<float>(mat.YAxis().GetZ()));
                XCORE_PRINT("VisualDirector", "*\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.ZAxis().GetX()), static_cast<float>(mat.ZAxis().GetY()), static_cast<float>(mat.ZAxis().GetZ()));
                XCORE_PRINT("VisualDirector", "*\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.WAxis().GetX()), static_cast<float>(mat.WAxis().GetY()), static_cast<float>(mat.WAxis().GetZ()));



                XCORE_PRINT("VisualDirector", "*\t\t\tSize = (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(size.GetX()), static_cast<float>(size.GetY()), static_cast<float>(size.GetZ()));
            }
        }




        if (outData.mNumSignUps > 0)
        {
            XCORE_PRINT("VisualDirector", "*\tSign Up Data:\n");
            for (int i = 0; i < outData.mNumSignUps; ++i)
            {
                const VDReader_Signup &signup = outData.sVDReader_Signups[i];
                const rw::math::vpu::Matrix44 &mat = signup.mTransform;

                XCORE_PRINT("VisualDirector", "*\tSign Up #%d (type %d)\n", i, signup.mSignupType);
                XCORE_PRINT("VisualDirector", "*\t\tTransform Mat = (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.XAxis().GetX()), static_cast<float>(mat.XAxis().GetY()), static_cast<float>(mat.XAxis().GetZ()));
                XCORE_PRINT("VisualDirector", "*\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.YAxis().GetX()), static_cast<float>(mat.YAxis().GetY()), static_cast<float>(mat.YAxis().GetZ()));
                XCORE_PRINT("VisualDirector", "*\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.ZAxis().GetX()), static_cast<float>(mat.ZAxis().GetY()), static_cast<float>(mat.ZAxis().GetZ()));
                XCORE_PRINT("VisualDirector", "*\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.WAxis().GetX()), static_cast<float>(mat.WAxis().GetY()), static_cast<float>(mat.WAxis().GetZ()));
            }
        }




        if (outData.mNumObstacles > 0)
        {
            XCORE_PRINT("VisualDirector", "*\tObstacle Data:\n");
            for (int i = 0; i < outData.mNumObstacles; ++i)
            {
                const rw::math::vpu::Matrix44 &mat = outData.sVDReader_Obstacles[i].mTransform;


                XCORE_PRINT("VisualDirector", "*\tObstacle #%d\n", i);
                XCORE_PRINT("VisualDirector", "*\t\tTransform Mat = (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.XAxis().GetX()), static_cast<float>(mat.XAxis().GetY()), static_cast<float>(mat.XAxis().GetZ()));
                XCORE_PRINT("VisualDirector", "*\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.YAxis().GetX()), static_cast<float>(mat.YAxis().GetY()), static_cast<float>(mat.YAxis().GetZ()));
                XCORE_PRINT("VisualDirector", "*\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.ZAxis().GetX()), static_cast<float>(mat.ZAxis().GetY()), static_cast<float>(mat.ZAxis().GetZ()));
                XCORE_PRINT("VisualDirector", "*\t\t                (%0.3f, %0.3f, %0.3f)\n", static_cast<float>(mat.WAxis().GetX()), static_cast<float>(mat.WAxis().GetY()), static_cast<float>(mat.WAxis().GetZ()));
            }
        }





        for (int pb = kVS_First_PB; pb < kVS_Num_PB; ++pb)
        {
            if (outData.bPersonalBest[pb])
            {
                const VD_PersonalBestInfo &pbInfo = outData.sPersonalBestInfo[pb];
                XCORE_PRINT("VisualDirector", "*\t\tPersonal Best (%d) Normalized Until Broken : %0.3f Recorded : %d Time Broken : %0.4f Time Recorded : %0.4f\n", pb, pbInfo.mNormalizedUntilBroken, pbInfo.mRecorded, pbInfo.mTimeInPBBroken, pbInfo.mTimeInPBRecorded);
            }
        }



        if (outData.bChallengeInfo)
        {

            XCORE_PRINT("VisualDirector", "*\t\tChallenge Data : %0.3f\n", outData.sChallengeInfo.mNormalizedChallengeValue);
        }

        XCORE_PRINT("VisualDirector", "*****************************************\n");
    }
}

} // namespace VisualDirector
} // namespace Sk8
