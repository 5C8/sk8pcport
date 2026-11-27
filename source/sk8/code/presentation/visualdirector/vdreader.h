// (c) Electronic Arts. All Rights Reserved.

/// \file
/// VDReaderData, the visual director's per-frame data, and VDReader, which reads it from replay data.

#ifndef PRESENTATION_VISUALDIRECTOR_VDREADER_H
#define PRESENTATION_VISUALDIRECTOR_VDREADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "presentation/visualdirector/vddata.h"
#include "EASTL/list.h"
#include "rw/core/resource/resourcetarget.h"
#include "xcore/containers/xcontainer_common.h"
#include "attribsys/runtime/attribsys.h"
#include "be/be_unlockables.h"
#include "render/jpeg.h"
#include "render/lighting/lightman.h"
#include "render/renderreflecttypes.h"
#include "rw/math/vpu/matrix44.h"
#include "xcore/containers/xhash_map.h"
#include "dataman/irestoreable.h"

namespace Sk8 {
namespace VisualDirector {

/// Visual director reader data: a transform matrix.
struct VDReader_Transform
{
    rw::math::vpu::Matrix44 mTransform;
};

/// Visual director reader data for a signup: the transform and the signup type (eVD_Signup_Type).
struct VDReader_Signup : public VDReader_Transform
{
    eVD_Signup_Type mSignupType;
};

} // namespace VisualDirector
} // namespace Sk8

namespace Sk8 {
namespace VisualDirector {

/// What the visual director presents for a frame: fun meter, bail and recovery state, out of bounds, race
/// and spot gates, challenge boundaries, follow-me targets, sign-ups, obstacles, challenge and personal
/// best info (read live, or from a replay by VDReader).
struct VDReaderData
{
    enum eVDReaderData_ChallengeBoundaries
    {
        kVDReaderData_Max_ChallengeBoundaries = 16,
    };

    enum eVDReaderData_FollowMeTargets
    {
        kVDReaderData_Max_FollowMeTargets = 16,
    };

    enum eVDReaderData_Signups
    {
        kVDReaderData_Max_Signups = 16,
    };

    enum eVDReaderData_Obstacles
    {
        kVDReaderData_Max_Obstacles = 16,
    };

    float fFunMeter;
    float fFunMeterForRender;
    bool bBail;
    bool bIsBailForRender;
    float fBailTime;
    float fBailSeverity;
    float fHeadImpactForce;
    float fNormalizedTimeInHeadImpact;
    float fTimeInRecoveryState;
    bool bInRecoveryState;
    bool bOutOfBounds;
    float fOutOfBoundsAmount;
    bool bRaceGates;
    VD_RaceGatesInfo sRaceGates;
    bool bSpotGates;
    VD_SpotGatesInfo sSpotGates;
    int mNumChallengeBoundaries;
    VD_BoxInfo sVDReader_ChallengeBoundaries[kVDReaderData_Max_ChallengeBoundaries];
    int mNumFollowMeTargets;
    VD_BoxInfo sVDReader_FollowMeTargets[kVDReaderData_Max_FollowMeTargets];
    int mNumSignUps;
    VDReader_Signup sVDReader_Signups[kVDReaderData_Max_Signups];
    int mNumObstacles;
    VDReader_Transform sVDReader_Obstacles[kVDReaderData_Max_Obstacles];
    bool bChallengeInfo;
    VD_ChallengeInfo sChallengeInfo;
    bool bPersonalBest[11];
    VD_PersonalBestInfo sPersonalBestInfo[11];

    VDReaderData();

    // 0x82EE1A80
    float GetFunMeterValueForRender() const
    {
        return fFunMeterForRender;
    }

    // 0x82EE1A90
    bool GetIsBailForRender() const
    {
        return bIsBailForRender;
    }

    void Reset();
};

/// Reads the visual director's data (VDReaderData) from a restored replay frame.
class VDReader
{
public:
    // 0x82E83FD8
    VDReader()
    {
    }

    void ReadData(const DataSystem::IRestoreable::RestoreData &data, float percent, VDReaderData &outData);
};

} // namespace VisualDirector
} // namespace Sk8

#endif // PRESENTATION_VISUALDIRECTOR_VDREADER_H
