// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::RibbonPresentation: creates the pools of ribbon markers, gives them their models when the
/// ribbon assets load and places them each frame from the visual director's data.
///
/// Built in the gamepresentation_lib unit after skaterpresentity.cpp, whose CLOTH_MAX_FRAME_DELTA
/// Update uses (the binary has one copy of it for the whole unit), so this file compiles only in the
/// unit.
#include "ribbonpresentation.h"

#include "ribbonpresentity.h"
#include "ribbontypes.h"
#include "assets/gameassetmanager.h"
#include "physics/phystypes.h"
#include "presentation/interfaces/itimecontroller.h"
#include "presentation/presentation.h"
#include "presentation/visualdirector/vdpresentationstate.h"
#include "presentation/visualdirector/vdreader.h"
#include <string.h>

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;

// The visual treatments (render_visualtreatments collections) of the ribbon types.
static const unsigned __int64 key_challengeboundary = 0x48D2DE00F2E25257ull;
static const unsigned __int64 key_followtheleader = 0xEDCF7CE0A0D42E51ull;
static const unsigned __int64 key_obstacleofinterest = 0x2D1ADA86EF187C96ull;
static const unsigned __int64 key_pointofinterest = 0xAB8E69C6F272D89Eull;
static const unsigned __int64 key_racegate = 0xC9393D61F46E77BDull;
static const unsigned __int64 key_spotgate = 0xD2B66556D4D87327ull;

// Never read: Update tests the frame step against CLOTH_MAX_FRAME_DELTA (same value), as the binary.
static const float RIBBON_MAX_FRAME_DELTA = 15.0f;

namespace Sk8 {

/// Creates the ribbon pools (see Init).
// 0x82E366D8
#line 35
RibbonPresentation::RibbonPresentation()
{
    Init();
}

/// The ribbons must have been purged first; the pools are only emptied here.
// 0x82E05710
#line 41
RibbonPresentation::~RibbonPresentation()
{
    XCORE_ASSERT_MSG(mRaceGateInstances.empty(), "Call Purge() before deleting... ");
    mRaceGateInstances.clear();
    XCORE_ASSERT_MSG(mSpotGateInstances.empty(), "Call Purge() before deleting... ");
    mSpotGateInstances.clear();
    XCORE_ASSERT_MSG(mSignUpInstances.empty(), "Call Purge() before deleting... ");
    mSignUpInstances.clear();
    XCORE_ASSERT_MSG(mObstacleInstances.empty(), "Call Purge() before deleting... ");
    mObstacleInstances.clear();
    XCORE_ASSERT_MSG(mChallengeBoundaryInstances.empty(), "Call Purge() before deleting... ");
    mChallengeBoundaryInstances.clear();
    XCORE_ASSERT_MSG(mFollowTheLeaderInstances.empty(), "Call Purge() before deleting... ");
    mFollowTheLeaderInstances.clear();
}

/// Purges and frees every ribbon and empties the pools.
// 0x82E00698
#line 56
void RibbonPresentation::Purge()
{
    tObstacleVector::iterator itObstacle = mObstacleInstances.begin();
    const tObstacleVector::iterator itObstacleEnd = mObstacleInstances.end();
    for (; itObstacle != itObstacleEnd; ++itObstacle)
    {
        (*itObstacle)->Purge();
        delete *itObstacle;
    }

    mObstacleInstances.clear();
    for (tSignUpVector::iterator it = mSignUpInstances.begin(), itEnd = mSignUpInstances.end(); it != itEnd; ++it)
    {

        (*it)->Purge();
        delete *it;
    }

    mSignUpInstances.clear();
    for (tRaceGateVector::iterator it = mRaceGateInstances.begin(), itEnd = mRaceGateInstances.end(); it != itEnd; ++it)
    {

        (*it)->Purge();
        delete *it;
    }

    mRaceGateInstances.clear();
    for (tSpotGateVector::iterator it = mSpotGateInstances.begin(), itEnd = mSpotGateInstances.end(); it != itEnd; ++it)
    {

        (*it)->Purge();
        delete *it;
    }

    mSpotGateInstances.clear();
    for (tFollowTheLeaderVector::iterator it = mFollowTheLeaderInstances.begin(), itEnd = mFollowTheLeaderInstances.end(); it != itEnd; ++it)
    {

        (*it)->Purge();
        delete *it;
    }

    mFollowTheLeaderInstances.clear();
    for (tChallengeBoundaryVector::iterator it = mChallengeBoundaryInstances.begin(), itEnd = mChallengeBoundaryInstances.end(); it != itEnd; ++it)
    {

        (*it)->Purge();
        delete *it;
    }
    mChallengeBoundaryInstances.clear();
}

/// Removes every ribbon's entities (the ribbons themselves stay in their pools).
// 0x82E00B60
#line 107
void RibbonPresentation::Flush()
{
    RmvSpotGateModelInstance();
    RmvSpotGatePostModelInstance();
    RmvRaceGateModelInstance();
    RmvRaceGatePostModelInstance();
    RmvChallengeBoundaryModelInstance();
    RmvChallengeBoundaryPostModelInstance();
    RmvFollowTheLeaderModelInstance();
    RmvFollowTheLeaderPostModelInstance();
    RmvSignUpModelInstance();
    RmvObstacleModelInstance();
}

/**
  \brief Adds the ribbons to the scene view, shows every ribbon type, sets the ribbon asset names and
         fills the pools: 4 race gates, 16 follow-the-leader boxes, 16 challenge boundaries, 4 spot
         gates, 16 obstacle arrows and 16 signup markers, each with its visual treatment.
*/
// 0x82E321F8
#line 121
void RibbonPresentation::Init()
{
    AddRenderView(&Render::RenderMan::Get()->GetRenderView(Render::eSceneView));
    mRaceGateInstances.clear();
    mSpotGateInstances.clear();
    mSignUpInstances.clear();
    mObstacleInstances.clear();
    mFollowTheLeaderInstances.clear();
    mChallengeBoundaryInstances.clear();
    SetRenderTypes(kRenderType_All);
    mRaceGateAssetId = assman::cAssetID("rg000");
    mSignUpAssetId = assman::cAssetID("poi00");
    mObstacleAssetId = assman::cAssetID("oi000");
    mSpotGateAssetId = assman::cAssetID("sg000");
    mPostAssetId[kPostType_RaceGate] = assman::cAssetID("post0");
    mPostAssetId[kPostType_SpotGate] = assman::cAssetID("post1");
    mPostAssetId[kPostType_ChallengeBoundary] = assman::cAssetID("post2");
    mPostAssetId[kPostType_FollowTheLeader] = assman::cAssetID("post3");
    mChallengeBoundaryAssetId = assman::cAssetID("cb000");
    mFollowTheLeaderAssetId = assman::cAssetID("ftld0");

    // The frame of the last update starts out of reach, so the first update does not animate.
    mPrevFrame = -CLOTH_MAX_FRAME_DELTA;
    mPrevDelta = 0.0f;

    for (unsigned char i = 0; i < VisualDirector::VD_RaceGatesInfo::kVD_MaxRaceGates; ++i)
    {
        cRibbonRaceGate *pNewGate = new (kMemCategory_Render, "RaceGate", EA::Allocator::MEM_PERM) cRibbonRaceGate(key_racegate);
        mRaceGateInstances.push_back(pNewGate);
    }

    for (unsigned char i = 0; i < VisualDirector::VDReaderData::kVDReaderData_Max_FollowMeTargets; ++i)
    {
        cRibbon4PostBox *pNewGate = new (kMemCategory_Render, "Follow The Leader", EA::Allocator::MEM_PERM) cRibbon4PostBox(key_followtheleader);
        mFollowTheLeaderInstances.push_back(pNewGate);
    }

    for (unsigned char i = 0; i < VisualDirector::VDReaderData::kVDReaderData_Max_ChallengeBoundaries; ++i)
    {
        cRibbon4PostBox *pNewGate = new (kMemCategory_Render, "Challenge Boundary", EA::Allocator::MEM_PERM) cRibbon4PostBox(key_challengeboundary);
        mChallengeBoundaryInstances.push_back(pNewGate);
    }


    for (unsigned char i = 0; i < VisualDirector::VD_SpotGatesInfo::kVD_MaxSpotGates; ++i)
    {
        cRibbonSpotGate *pNewGate = new (kMemCategory_Render, "SpotGate", EA::Allocator::MEM_PERM) cRibbonSpotGate(key_spotgate);
        mSpotGateInstances.push_back(pNewGate);
    }

    // The obstacle arrows are named "SignUp" in the allocator too, as in the binary.
    for (unsigned char i = 0; i < VisualDirector::VDReaderData::kVDReaderData_Max_Obstacles; ++i)
    {
        cRibbonArrow *pNewArrow = new (kMemCategory_Render, "SignUp", EA::Allocator::MEM_PERM) cRibbonArrow(key_obstacleofinterest);
        mObstacleInstances.push_back(pNewArrow);
    }

    for (unsigned char i = 0; i < VisualDirector::VDReaderData::kVDReaderData_Max_Signups; ++i)
    {
        cRibbonSignup *pNewSignup = new (kMemCategory_Render, "SignUp", EA::Allocator::MEM_PERM) cRibbonSignup(key_pointofinterest);
        mSignUpInstances.push_back(pNewSignup);
    }
}

/**
  \brief Gives the ribbons of a loaded ribbon asset their model: the asset's instance name (its first
         kAssetNameCompareLength characters) says which ribbon type or post it is.
  \param assetID  The loaded asset.
*/
// 0x82E37A50
#line 178
void RibbonPresentation::AddInstance(assman::cAssetID assetID)
{
    pegasus::tInstance *pInstance = TheGameAssetManager::Get().GetRegistryObject<pegasus::tInstance>(assetID);
    XCORE_ASSERT_MSG(pInstance != NULL, "Error: Ribbon -- AddModelInstance: NULL pInstance");


    if (pInstance != NULL && pInstance->m_pRModel != NULL && pInstance->m_pRModel->m_iNumMeshes != 0)
    {
        const char *name = reinterpret_cast<const char *>(pInstance->m_Name.Pointer);



        if (strncmp(name, "rg000", kAssetNameCompareLength) == 0)
        {
            mRaceGateAssetId = assetID;
            AddRaceGateModelInstance(pInstance);
        }
        else if (strncmp(name, "sg000", kAssetNameCompareLength) == 0)
        {
            mSpotGateAssetId = assetID;
            AddSpotGateModelInstance(pInstance);
        }
        else if (strncmp(name, "poi00", kAssetNameCompareLength) == 0)
        {
            mSignUpAssetId = assetID;
            AddSignUpModelInstance(pInstance);
        }
        else if (strncmp(name, "oi000", kAssetNameCompareLength) == 0)
        {
            mObstacleAssetId = assetID;
            AddObstacleModelInstance(pInstance);
        }
        else if (strncmp(name, "cb000", kAssetNameCompareLength) == 0)
        {
            mChallengeBoundaryAssetId = assetID;
            AddChallengeBoundaryModelInstance(pInstance);
        }
        else if (strncmp(name, "ftld0", kAssetNameCompareLength) == 0)
        {
            mFollowTheLeaderAssetId = assetID;
            AddFollowTheLeaderModelInstance(pInstance);
        }
        // The post names do not follow Init's: "post2" are the race gate posts, "post3" the spot
        // gate posts, "post0" the challenge boundary posts and "post1" the follow-the-leader posts.
        else if (strncmp(name, "post2", kAssetNameCompareLength) == 0)
        {
            mPostAssetId[kPostType_RaceGate] = assetID;
            AddRaceGatePostModelInstance(pInstance);
        }
        else if (strncmp(name, "post3", kAssetNameCompareLength) == 0)
        {
            mPostAssetId[kPostType_SpotGate] = assetID;
            AddSpotGatePostModelInstance(pInstance);
        }
        else if (strncmp(name, "post0", kAssetNameCompareLength) == 0)
        {
            mPostAssetId[kPostType_ChallengeBoundary] = assetID;
            AddChallengeBoundaryPostModelInstance(pInstance);
        }
        else if (strncmp(name, "post1", kAssetNameCompareLength) == 0)
        {
            mPostAssetId[kPostType_FollowTheLeader] = assetID;
            AddFollowTheLeaderPostModelInstance(pInstance);
        }
    }
}

// 0x82E36FA8
#line 242
void RibbonPresentation::AddRaceGateModelInstance(pegasus::tInstance *pInstance)
{
    for (tRaceGateVector::iterator it = mRaceGateInstances.begin(), itEnd = mRaceGateInstances.end(); it != itEnd; ++it)
    {
        (*it)->AddBox(pInstance);
    }
}

// 0x82E36FF8
#line 251
void RibbonPresentation::AddFollowTheLeaderModelInstance(pegasus::tInstance *pInstance)
{
    for (tFollowTheLeaderVector::iterator it = mFollowTheLeaderInstances.begin(), itEnd = mFollowTheLeaderInstances.end(); it != itEnd; ++it)
    {
        (*it)->AddBox(pInstance);
    }
}

// 0x82E37048
#line 260
void RibbonPresentation::AddChallengeBoundaryModelInstance(pegasus::tInstance *pInstance)
{
    for (tChallengeBoundaryVector::iterator it = mChallengeBoundaryInstances.begin(), itEnd = mChallengeBoundaryInstances.end(); it != itEnd; ++it)
    {
        (*it)->AddBox(pInstance);
    }
}

// 0x82E37098
#line 269
void RibbonPresentation::AddSpotGateModelInstance(pegasus::tInstance *pInstance)
{
    for (tSpotGateVector::iterator it = mSpotGateInstances.begin(), itEnd = mSpotGateInstances.end(); it != itEnd; ++it)
    {
        (*it)->AddBox(pInstance);
    }
}

// 0x82E370E8
#line 278
void RibbonPresentation::AddObstacleModelInstance(pegasus::tInstance *pInstance)
{
    for (tObstacleVector::iterator it = mObstacleInstances.begin(), itEnd = mObstacleInstances.end(); it != itEnd; ++it)
    {
        (*it)->AddInstance(pInstance);
    }
}

// 0x82E371C0
#line 287
void RibbonPresentation::AddSignUpModelInstance(pegasus::tInstance *pInstance)
{
    for (tSignUpVector::iterator it = mSignUpInstances.begin(), itEnd = mSignUpInstances.end(); it != itEnd; ++it)
    {
        (*it)->AddInstance(pInstance);
    }
}

// 0x82E37298
#line 296
void RibbonPresentation::AddRaceGatePostModelInstance(pegasus::tInstance *pInstance)
{
    for (tRaceGateVector::iterator it = mRaceGateInstances.begin(), itEnd = mRaceGateInstances.end(); it != itEnd; ++it)
    {
        (*it)->AddPost(pInstance);
    }
}

// 0x82E372E8
#line 305
void RibbonPresentation::AddSpotGatePostModelInstance(pegasus::tInstance *pInstance)
{
    for (tSpotGateVector::iterator it = mSpotGateInstances.begin(), itEnd = mSpotGateInstances.end(); it != itEnd; ++it)
    {
        (*it)->AddPost(pInstance);
    }
}

// 0x82E37338
#line 315
void RibbonPresentation::AddChallengeBoundaryPostModelInstance(pegasus::tInstance *pInstance)
{
    for (tChallengeBoundaryVector::iterator it = mChallengeBoundaryInstances.begin(), itEnd = mChallengeBoundaryInstances.end(); it != itEnd; ++it)
    {
        (*it)->AddPost(pInstance);
    }
}

// 0x82E37388
#line 324
void RibbonPresentation::AddFollowTheLeaderPostModelInstance(pegasus::tInstance *pInstance)
{
    for (tFollowTheLeaderVector::iterator it = mFollowTheLeaderInstances.begin(), itEnd = mFollowTheLeaderInstances.end(); it != itEnd; ++it)
    {
        (*it)->AddPost(pInstance);
    }
}

/**
  \brief Places the ribbons of every shown type from the visual director's data and hides the rest.
         The animation step is the presentation time since the last update (frames and fraction, as
         seconds), 0 after a jump of CLOTH_MAX_FRAME_DELTA frames or more; dT is not used.
  \param dT  Frame time (unused).
*/
// 0x82E251B0
#line 336
void RibbonPresentation::Update(float dT)
{
    PROFILE_FUNCTION();

    const ITimeController::TimeInfo timeInfo = Presentation::Get()->GetDataSys().GetTimeController()->GetTickCount();
    const float frame = (float)timeInfo._frame;
    float timeStep = frame - mPrevFrame;
    if (timeStep < CLOTH_MAX_FRAME_DELTA && timeStep > -CLOTH_MAX_FRAME_DELTA)
    {
        timeStep = (timeInfo._delta - mPrevDelta) + timeStep;
        timeStep = timeStep * kUpdateTime;
        timeStep = (timeStep >= 0.0f) ? timeStep : -timeStep;

    }
    else
    {
        timeStep = 0.0f;
    }



    mPrevFrame = frame;
    mPrevDelta = timeInfo._delta;
    const VisualDirector::VDReaderData &outData = Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData();
    if (IsRenderable(kRenderType_RaceGate) && outData.bRaceGates)
    {
        const VisualDirector::VD_RaceGatesInfo vdRaceGatesInfo = outData.sRaceGates;
        tRaceGateVector::iterator it = mRaceGateInstances.begin();
        const tRaceGateVector::iterator itEnd = mRaceGateInstances.end();
        for (unsigned char i = 0; it != itEnd; ++it, ++i)
        {


            (*it)->Update(&vdRaceGatesInfo.mRaceGates[i], timeStep);
        }
    }
    else
    {
        tRaceGateVector::iterator it = mRaceGateInstances.begin();
        const tRaceGateVector::iterator itEnd = mRaceGateInstances.end();
        for (; it != itEnd; ++it)
        {
            cRibbonRaceGate *raceGate = *it;
            if (raceGate->IsEnable())
            {
                raceGate->SetEnable(false);
            }
        }
    }

    if (IsRenderable(kRenderType_SpotGate) && outData.bSpotGates)
    {
        const VisualDirector::VD_SpotGatesInfo vdSpotGatesInfo = outData.sSpotGates;
        tSpotGateVector::iterator it = mSpotGateInstances.begin();
        const tSpotGateVector::iterator itEnd = mSpotGateInstances.end();
        for (unsigned char i = 0; it != itEnd; ++it, ++i)
        {


            (*it)->Update(&vdSpotGatesInfo.mSpotGates[i], timeStep);
        }
    }
    else
    {
        tSpotGateVector::iterator it = mSpotGateInstances.begin();
        const tSpotGateVector::iterator itEnd = mSpotGateInstances.end();
        for (; it != itEnd; ++it)
        {
            cRibbonSpotGate *spotGate = *it;
            if (spotGate->IsEnable())
            {
                spotGate->SetEnable(false);
            }
        }
    }

    const int numSignUps = IsRenderable(kRenderType_SignUp) ? outData.mNumSignUps : 0;

    tSignUpVector::iterator itSignUp = mSignUpInstances.begin();
    const tSignUpVector::iterator itSignUpEnd = mSignUpInstances.end();
    int signUpIndex = 0;
    for (; signUpIndex < numSignUps && itSignUp != itSignUpEnd; ++signUpIndex, ++itSignUp)
    {
        cRibbonSignup *signUp = *itSignUp;

        signUp->SetSignupType(outData.sVDReader_Signups[signUpIndex].mSignupType);
        signUp->Update(rw::math::vpu::Vector3(outData.sVDReader_Signups[signUpIndex].mTransform.GetW().mV), timeStep);
        if (!signUp->IsEnable())
        {
            signUp->SetEnable(true);
        }
    }

    // The signups past the shown ones are hidden.
    for (; signUpIndex < VisualDirector::VDReaderData::kVDReaderData_Max_Signups && itSignUp != itSignUpEnd; ++signUpIndex, ++itSignUp)
    {
        cRibbonSignup *signUp = *itSignUp;
        if (signUp->IsEnable())
        {
            signUp->SetEnable(false);
        }
    }




    const int numObstacles = IsRenderable(kRenderType_Obstacle) ? outData.mNumObstacles : 0;
    tObstacleVector::iterator itObstacle = mObstacleInstances.begin();
    const tObstacleVector::iterator itObstacleEnd = mObstacleInstances.end();
    int obstacleIndex = 0;
    for (; obstacleIndex < numObstacles && itObstacle != itObstacleEnd; ++obstacleIndex, ++itObstacle)
    {
        cRibbonArrow *obstacle = *itObstacle;



        obstacle->Update(rw::math::vpu::Vector3(outData.sVDReader_Obstacles[obstacleIndex].mTransform.GetW().mV), timeStep);
        if (!obstacle->IsEnable())
        {
            obstacle->SetEnable(true);
        }
    }

    for (; obstacleIndex < VisualDirector::VDReaderData::kVDReaderData_Max_Obstacles && itObstacle != itObstacleEnd; ++obstacleIndex, ++itObstacle)
    {
        cRibbonArrow *obstacle = *itObstacle;
        if (obstacle->IsEnable())
        {
            obstacle->SetEnable(false);
        }
    }




    const int numFollowMeTargets = IsRenderable(kRenderType_FollowTheLeader) ? outData.mNumFollowMeTargets : 0;

    tFollowTheLeaderVector::iterator itFollowTheLeader = mFollowTheLeaderInstances.begin();
    const tFollowTheLeaderVector::iterator itFollowTheLeaderEnd = mFollowTheLeaderInstances.end();
    int followMeIndex = 0;
    for (; followMeIndex < numFollowMeTargets && itFollowTheLeader != itFollowTheLeaderEnd; ++followMeIndex, ++itFollowTheLeader)
    {
        cRibbon4PostBox *followTheLeader = *itFollowTheLeader;
        followTheLeader->Update(&outData.sVDReader_FollowMeTargets[followMeIndex], timeStep);
        if (!followTheLeader->IsEnable())
        {
            followTheLeader->SetEnable(true);
        }
    }

    for (; followMeIndex < VisualDirector::VDReaderData::kVDReaderData_Max_FollowMeTargets && itFollowTheLeader != itFollowTheLeaderEnd; ++followMeIndex, ++itFollowTheLeader)
    {
        cRibbon4PostBox *followTheLeader = *itFollowTheLeader;
        if (followTheLeader->IsEnable())
        {
            followTheLeader->SetEnable(false);
        }
    }




    const int numChallengeBoundaries = IsRenderable(kRenderType_ChallengeBoundary) ? outData.mNumChallengeBoundaries : 0;

    tChallengeBoundaryVector::iterator itBoundary = mChallengeBoundaryInstances.begin();
    const tChallengeBoundaryVector::iterator itBoundaryEnd = mChallengeBoundaryInstances.end();
    int boundaryIndex = 0;
    for (; boundaryIndex < numChallengeBoundaries && itBoundary != itBoundaryEnd; ++boundaryIndex, ++itBoundary)
    {
        cRibbon4PostBox *boundary = *itBoundary;
        boundary->Update(&outData.sVDReader_ChallengeBoundaries[boundaryIndex], timeStep);
        if (!boundary->IsEnable())
        {
            boundary->SetEnable(true);
        }
    }

    for (; boundaryIndex < VisualDirector::VDReaderData::kVDReaderData_Max_ChallengeBoundaries && itBoundary != itBoundaryEnd; ++boundaryIndex, ++itBoundary)
    {
        cRibbon4PostBox *boundary = *itBoundary;
        if (boundary->IsEnable())
        {
            boundary->SetEnable(false);
        }
    }
}

/**
  \brief Takes the model of an unloading ribbon asset away from its ribbons (the asset id says which).
  \param assetID  The unloading asset.
*/
// 0x82E013D0
#line 509
void RibbonPresentation::RemInstance(assman::cAssetID assetID)
{

    pegasus::tInstance *pInstance = TheGameAssetManager::Get().GetRegistryObject<pegasus::tInstance>(assetID);

    XCORE_ASSERT_MSG(pInstance != NULL, "Error: RemRibbonRenderInstance: NULL pInstance");

    // pInstance is used even when the assert fired (as the binary).
    if (pInstance->m_pRModel != NULL)
    {



        if (mRaceGateAssetId == assetID)
        {
            RmvRaceGateModelInstance();
        }
        else if (mSignUpAssetId == assetID)
        {
            RmvSignUpModelInstance();
        }
        else if (mObstacleAssetId == assetID)
        {
            RmvObstacleModelInstance();
        }
        else if (mSpotGateAssetId == assetID)
        {
            RmvSpotGateModelInstance();
        }
        else if (mChallengeBoundaryAssetId == assetID)
        {
            RmvChallengeBoundaryModelInstance();
        }
        else if (mFollowTheLeaderAssetId == assetID)
        {
            RmvFollowTheLeaderModelInstance();
        }
        else if (mPostAssetId[kPostType_RaceGate] == assetID)
        {
            RmvRaceGatePostModelInstance();
        }
        else if (mPostAssetId[kPostType_SpotGate] == assetID)
        {
            RmvSpotGatePostModelInstance();
        }
        else if (mPostAssetId[kPostType_ChallengeBoundary] == assetID)
        {
            RmvChallengeBoundaryPostModelInstance();
        }
        else if (mPostAssetId[kPostType_FollowTheLeader] == assetID)
        {
            RmvFollowTheLeaderPostModelInstance();
        }
    }
}

// 0x82DFA160
#line 564
void RibbonPresentation::RmvRaceGateModelInstance()
{
    for (tRaceGateVector::iterator it = mRaceGateInstances.begin(), itEnd = mRaceGateInstances.end(); it != itEnd; ++it)
    {
        (*it)->RmvBox();
    }
}

// 0x82DFA210
#line 573
void RibbonPresentation::RmvFollowTheLeaderModelInstance()
{
    for (tFollowTheLeaderVector::iterator it = mFollowTheLeaderInstances.begin(), itEnd = mFollowTheLeaderInstances.end(); it != itEnd; ++it)
    {
        (*it)->RmvBox();
    }
}

// 0x82DFA2C0
#line 582
void RibbonPresentation::RmvChallengeBoundaryModelInstance()
{
    for (tChallengeBoundaryVector::iterator it = mChallengeBoundaryInstances.begin(), itEnd = mChallengeBoundaryInstances.end(); it != itEnd; ++it)
    {
        (*it)->RmvBox();
    }
}

// 0x82DFA370
#line 591
void RibbonPresentation::RmvSpotGateModelInstance()
{
    for (tSpotGateVector::iterator it = mSpotGateInstances.begin(), itEnd = mSpotGateInstances.end(); it != itEnd; ++it)
    {
        (*it)->RmvBox();
    }
}

// 0x82DFA420
#line 600
void RibbonPresentation::RmvObstacleModelInstance()
{
    for (tObstacleVector::iterator it = mObstacleInstances.begin(), itEnd = mObstacleInstances.end(); it != itEnd; ++it)
    {
        (*it)->Purge();
    }
}

// 0x82DFA4D0
#line 609
void RibbonPresentation::RmvSignUpModelInstance()
{
    for (tSignUpVector::iterator it = mSignUpInstances.begin(), itEnd = mSignUpInstances.end(); it != itEnd; ++it)
    {
        (*it)->Purge();
    }
}

// 0x82DFA580
#line 618
void RibbonPresentation::RmvRaceGatePostModelInstance()
{
    for (tRaceGateVector::iterator it = mRaceGateInstances.begin(), itEnd = mRaceGateInstances.end(); it != itEnd; ++it)
    {
        (*it)->RmvPost();
    }
}

// 0x82DFA5E8
#line 627
void RibbonPresentation::RmvSpotGatePostModelInstance()
{
    for (tSpotGateVector::iterator it = mSpotGateInstances.begin(), itEnd = mSpotGateInstances.end(); it != itEnd; ++it)
    {
        (*it)->RmvPost();
    }
}

// 0x82DFA650
#line 636
void RibbonPresentation::RmvChallengeBoundaryPostModelInstance()
{
    for (tChallengeBoundaryVector::iterator it = mChallengeBoundaryInstances.begin(), itEnd = mChallengeBoundaryInstances.end(); it != itEnd; ++it)
    {
        (*it)->RmvPost();
    }
}

// 0x82DFA6B8
#line 645
void RibbonPresentation::RmvFollowTheLeaderPostModelInstance()
{
    for (tFollowTheLeaderVector::iterator it = mFollowTheLeaderInstances.begin(), itEnd = mFollowTheLeaderInstances.end(); it != itEnd; ++it)
    {
        (*it)->RmvPost();
    }
}

} // namespace Sk8
