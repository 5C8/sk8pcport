// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::RibbonPresentation: the challenge ribbon markers of the presentation (sign-ups, obstacle
/// arrows, race and spot gates, challenge boundaries, follow-the-leader boxes).
#ifndef PRESENTATION_RIBBON_RIBBONPRESENTATION_H
#define PRESENTATION_RIBBON_RIBBONPRESENTATION_H
#if defined _MSC_VER
    #pragma once
#endif
#include "presentation/renderpresentation.h"
#include "presentation/ribbon/ribbonpresentity.h"
#include "presentation/ribbon/ribbontypes.h"
namespace Sk8 {

/// Renders the challenge ribbons: instances of each ribbon type created from their model assets,
/// with the types currently shown kept as a 6-bit eRenderType mask.
class RibbonPresentation : private RenderPresentation
{
public:
    enum eNameCompareLength { kAssetNameCompareLength = 5 };
    enum eInstanceType
    {
        kInstanceType_SignUp = 0, kInstanceType_Obstacle = 1, kInstanceType_RaceGate = 2, kInstanceType_SpotGate = 3,
        kInstanceType_ChallengeBoundary = 4, kInstanceType_FollowTheLeader = 5, kInstanceType_Max = 6,
    };
    enum ePostType
    {
        kPostType_RaceGate = 0, kPostType_SpotGate = 1, kPostType_ChallengeBoundary = 2, kPostType_FollowTheLeader = 3,
        kPostType_Num = 4,
    };
    enum eRenderType
    {
        kRenderType_None = 0, kRenderType_SignUp = 1, kRenderType_Obstacle = 2, kRenderType_RaceGate = 4,
        kRenderType_SpotGate = 8, kRenderType_ChallengeBoundary = 16, kRenderType_FollowTheLeader = 32,
        kRenderType_All = 63,
    };
    typedef eastl::fixed_vector<cRibbonArrow *,16,1,eastl::allocator> tObstacleVector;
    typedef eastl::fixed_vector<cRibbonSignup *,16,1,eastl::allocator> tSignUpVector;
    typedef eastl::fixed_vector<cRibbonRaceGate *,4,1,eastl::allocator> tRaceGateVector;
    typedef eastl::fixed_vector<cRibbonSpotGate *,4,1,eastl::allocator> tSpotGateVector;
    typedef eastl::fixed_vector<cRibbon4PostBox *,16,1,eastl::allocator> tFollowTheLeaderVector;
    typedef eastl::fixed_vector<cRibbon4PostBox *,16,1,eastl::allocator> tChallengeBoundaryVector;
private:
    eastl::fixed_vector<cRibbonArrow *,16,1,eastl::allocator> mObstacleInstances;
    assman::cAssetID mObstacleAssetId;
    eastl::fixed_vector<cRibbonSignup *,16,1,eastl::allocator> mSignUpInstances;
    assman::cAssetID mSignUpAssetId;
    eastl::fixed_vector<cRibbonRaceGate *,4,1,eastl::allocator> mRaceGateInstances;
    assman::cAssetID mRaceGateAssetId;
    eastl::fixed_vector<cRibbonSpotGate *,4,1,eastl::allocator> mSpotGateInstances;
    assman::cAssetID mSpotGateAssetId;
    eastl::fixed_vector<cRibbon4PostBox *,16,1,eastl::allocator> mFollowTheLeaderInstances;
    assman::cAssetID mFollowTheLeaderAssetId;
    eastl::fixed_vector<cRibbon4PostBox *,16,1,eastl::allocator> mChallengeBoundaryInstances;
    assman::cAssetID mChallengeBoundaryAssetId;
    assman::cAssetID mPostAssetId[4];
    float mPrevDelta;
    float mPrevFrame;
    unsigned int mRenderTypes : 6;
public:
    RibbonPresentation();
    virtual ~RibbonPresentation();
    void RemInstance(assman::cAssetID assetID);
    void AddInstance(assman::cAssetID assetID);
    void Update(float dT);
    void Flush();
    void Purge();
    void SetRenderTypes(unsigned int rendertype)    // 0x82CAD490
    {
        mRenderTypes = rendertype; XCORE_ASSERT_MSG(mRenderTypes == rendertype, "RibbonPresentation mRenderType Bitfield is not large enough (%d %d)\n", rendertype, mRenderTypes);
    }
    bool IsRenderable(RibbonPresentation::eRenderType type) { return (mRenderTypes & type) != 0; }    // 0x82DF1538
    unsigned int GetRenderTypes() const;
    // The ribbons render in every view.
    void AddRibbonEntityToRender(RibbonPresEntity *pEntity) { AddEntityToRenderViews(pEntity, Render::eRenderViewAll); }    // 0x82DF1560
    void RmvRibbonEntityFrmRender(RibbonPresEntity *pEntity) { RmvEntityFrmRenderViews(pEntity, Render::eRenderViewAll); }  // 0x82DF1570

    void Init();

private:
    void AddRaceGateModelInstance(pegasus::tInstance *pInstance);

    void AddSpotGateModelInstance(pegasus::tInstance *pInstance);

    void AddChallengeBoundaryModelInstance(pegasus::tInstance *pInstance);

    void AddObstacleModelInstance(pegasus::tInstance *pInstance);

    void AddSignUpModelInstance(pegasus::tInstance *pInstance);

    void AddFollowTheLeaderModelInstance(pegasus::tInstance *pInstance);

    void AddRaceGatePostModelInstance(pegasus::tInstance *pInstance);

    void AddSpotGatePostModelInstance(pegasus::tInstance *pInstance);

    void AddChallengeBoundaryPostModelInstance(pegasus::tInstance *pInstance);

    void AddFollowTheLeaderPostModelInstance(pegasus::tInstance *pInstance);

    void RmvRaceGateModelInstance();

    void RmvFollowTheLeaderModelInstance();

    void RmvChallengeBoundaryModelInstance();

    void RmvSpotGateModelInstance();

    void RmvObstacleModelInstance();

    void RmvSignUpModelInstance();

    void RmvRaceGatePostModelInstance();

    void RmvSpotGatePostModelInstance();

    void RmvChallengeBoundaryPostModelInstance();

    void RmvFollowTheLeaderPostModelInstance();
};

} // namespace Sk8

#endif // PRESENTATION_RIBBON_RIBBONPRESENTATION_H
