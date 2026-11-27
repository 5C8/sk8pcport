// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::MapBackEndManager: the map back-end module (the table of challenge, challenge object and
/// pedestrian icons on the front-end map and the HUD minimap, and their iterators), and
/// Sk8::BE::MapIconData's out-of-line members.

#include "be_mapmanager.h"

#include "challenge/locationmanager.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "entity/actor.h"
#include "rw/math/vpu/detail/matrix44affine_type_inline.h"
#include "scaffold/core/math/euler.h"
#include "util/hashname.h"

/// Teleporter challenge collection keys (Attrib::StringToKey of their names; names not in the binary).
static const unsigned __int64 kMapTeleporterPlanBKeyA = 0x1B85C0859AB8A3FFull;
static const unsigned __int64 kMapTeleporterPlanBKeyB = 0x468C7A6D7003F6C6ull;
static const unsigned __int64 kMapTeleporterXGamesKeyA = 0x722901AF192ACD18ull;
static const unsigned __int64 kMapTeleporterXGamesKeyB = 0x095745BEE1F0F06Dull;
static const unsigned __int64 kMapTeleporterMegaCompoundKeyA = 0xAD8EA872FB3C040Eull;
static const unsigned __int64 kMapTeleporterMegaCompoundKeyB = 0xBC8287731C447DBDull;

/// Skater slots RefreshCompetitorIcons scans (the network game's player limit).
enum { kMapManagerMaxSkaters = 6 };

namespace Sk8 {
namespace BE {

unsigned __int64 MapIconData::mChallengeID_Default;
unsigned __int64 MapIconData::mPedestrianID_Default;
int MapIconData::mChallengeItemNumber_Default;
eMapIconType MapIconData::mIconType_Default;
eMapProgCategory MapIconData::mPathType_Default;

#line 28
// 0x8386E490
MapIconData::MapIconData()
{
}


// 0x8386E4C0
MapIconData::~MapIconData()
{
}
/// Copies every field of another icon; the icon type is recomputed from the running challenge of the id.
// 0x8386E4C8
void MapIconData::copyMapIconData(MapIconData &copyData)
{
    ChallengeRuntime::cActivity *activity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(copyData.GetChallengeID());
    SetChallengeID(copyData.GetChallengeID());
    SetPedestrianID(copyData.GetPedestrianID());
    SetChallengeItemNumber(copyData.GetChallengeItemNumber());
    SetIconType(activity);
    SetPathType(copyData.GetPathType());
    SetPosition(copyData.GetPosition());
    SetRotation(copyData.GetRotation());
    SetScale(copyData.GetScale());
    SetAnimationFrame(copyData.GetAnimationFrame());
    SetIsMiniMapOnly(copyData.GetIsMiniMapOnly());
    SetIsFEMapOnly(copyData.GetIsFEMapOnly());
    SetIsPinchPoint(copyData.GetIsPinchPoint());
}

// 0x8386E640
void MapBackEndManager::Init()
{

    boolInit = true;

    for (int intIndex = 0; intIndex < kMaxMapIconsTracked; ++intIndex)
    {
        mIconData[intIndex].ResetIconData();
    }

    ResetFEIconIterator();
    ResetHUDIconIterator();

    boolInit = false;
}

// 0x8386E6C8
void MapBackEndManager::Purge()
{

}

// 0x8386E6D0
int MapBackEndManager::GetIconIndex(unsigned __int64 intChallengeID, unsigned __int64 intPedestrianID, int intChallengeItemNumber)
{
    for (int intIndex = 0; intIndex < kMaxMapIconsTracked; ++intIndex)
    {
        if (mIconData[intIndex].CompareID(intChallengeID, intPedestrianID, intChallengeItemNumber))
            return intIndex;
        else
        if (mIconData[intIndex].CompareID(MapIconData::mChallengeID_Default, MapIconData::mPedestrianID_Default, MapIconData::mChallengeItemNumber_Default))
        {
            return kNoIcon;
        }
    }

    return kNoIcon;
}

/// \return The first empty slot (0 when every slot is used).
// 0x8386E7B8
int MapBackEndManager::GetNextEmptyIconIndex()
{

    int intReturn = 0;

    for (int intIndex = 0; intIndex < kMaxMapIconsTracked; ++intIndex)
    {
        if (mIconData[intIndex].CompareID(MapIconData::mChallengeID_Default, MapIconData::mPedestrianID_Default, MapIconData::mChallengeItemNumber_Default))
        {
            return intIndex;
        }
    }

    return intReturn;
}
/// Clears the target slot and moves the source icon into it (the source slot is cleared).
// 0x8386E860
void MapBackEndManager::OverwriteIcons(int intSourceIndex, int intTargetIndex)
{

    XCORE_ASSERT(intTargetIndex > kNoIcon);

    mIconData[intTargetIndex].ResetIconData();

    if (intSourceIndex == intTargetIndex || intSourceIndex == kNoIcon)
        return;


    XCORE_ASSERT(intSourceIndex > kNoIcon);

    mIconData[intTargetIndex].copyMapIconData(mIconData[intSourceIndex]);


    mIconData[intSourceIndex].ResetIconData();

}

// 0x8386E958
eMapIconType MapBackEndManager::GetIconType(Attrib::Gen::challenges *activity)
{
    Challenge::eChallengeTypes challengeType = activity->ChallengeType();
    switch (challengeType)
    {

        case Challenge::eChallengeTypes_BestTrick:
            return eMapIconType_Best_Trick;
        case Challenge::eChallengeTypes_DeathRace:
        case Challenge::eChallengeTypes_SpotRace:
            return eMapIconType_DeathRace;
        case Challenge::eChallengeTypes_Demo:
            return eMapIconType_Demo;
        case Challenge::eChallengeTypes_Follow:
            return eMapIconType_FollowMe;
        case Challenge::eChallengeTypes_Jam:
            return eMapIconType_Jam;
        case Challenge::eChallengeTypes_Pro:
            if (activity->Name()[0] == 'f')
            {
                return eMapIconType_Pro_Sponsor;
            }
            else
            {
                return eMapIconType_Pro_Challenge;
            }
        case Challenge::eChallengeTypes_Security:
            return eMapIconType_NoSkateZone;
        case Challenge::eChallengeTypes_OwnTheSpot:
            if (SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetSpotStatus(activity->GetCollection()) == eSpotStatus_Owned)
            {
                return eMapIconType_OwnTheSpotCompleted;
            }
            else
            {
                return eMapIconType_OwnTheSpot;
            }
        case Challenge::eChallengeTypes_Point2PointRace:
            return eMapIconType_PointToPoint;
        case Challenge::eChallengeTypes_SKATE:
            if (activity->Name()[0] == 'f')
            {
                return eMapIconType_SKATE_FreePlay;
            }
            else
            {
                return eMapIconType_SKATE;
            }
        case Challenge::eChallengeTypes_Tutorial:
            return eMapIconType_Tutorial;
        case Challenge::eChallengeTypes_Film:
            return eMapIconType_Film;
        case Challenge::eChallengeTypes_Photo:
            return eMapIconType_Photographer;
        case Challenge::eChallengeTypes_TrainStation:
            return eMapIconType_TrainStation;
        case Challenge::eChallengeTypes_SkateShop:
        {
            FE::eSk8HUDSkateShopType skateShopType = activity->SkateShopType();

            switch (skateShopType)
            {
                case FE::eSk8HUDSkateShopType_Hero:
                    return eMapIconType_SkateShopSmag;
                case FE::eSk8HUDSkateShopType_AntiHero:
                    return eMapIconType_SkateShopThrasher;
                case FE::eSk8HUDSkateShopType_Addidas:
                    return eMapIconType_SkateShopAdidas;
                default:
                    return eMapIconType_SkateShopSmag;
            }
        }


        case Challenge::eChallengeTypes_Goto:
            return activity->GotoMapIcon();
        case Challenge::eChallengeTypes_MegaRamp:
        case Challenge::eChallengeTypes_StreetSkating:
            return eMapIconType_XGames;
        case Challenge::eChallengeTypes_Teleporter:
            // The teleporter's own collection decides where it leads.
            switch (activity->GetCollection())
            {
                case kMapTeleporterPlanBKeyA:
                case kMapTeleporterPlanBKeyB:
                    return eMapIconType_PlanBTeleporter;


                case kMapTeleporterXGamesKeyA:
                case kMapTeleporterXGamesKeyB:
                    return eMapIconType_XGamesTeleporter;


                case kMapTeleporterMegaCompoundKeyA:
                case kMapTeleporterMegaCompoundKeyB:
                    return eMapIconType_MegaCompoundTeleporter;


                default:
                    return eMapIconType_None;
            }


        default:
            return eMapIconType_None;
    }
}



/// \return The challenge type a map icon type stands for (mega ramp for the X Games icon; unknown for
///         icons that are no challenge).
// 0x8386ECC0
Challenge::eChallengeTypes MapBackEndManager::GetChallengeType(eMapIconType mapIconType)
{
    switch (mapIconType)
    {
        case eMapIconType_Best_Trick:
            return Challenge::eChallengeTypes_BestTrick;
        case eMapIconType_DeathRace:
            return Challenge::eChallengeTypes_DeathRace;
        case eMapIconType_Demo:
            return Challenge::eChallengeTypes_Demo;
        case eMapIconType_FollowMe:
            return Challenge::eChallengeTypes_Follow;
        case eMapIconType_Jam:
            return Challenge::eChallengeTypes_Jam;
        case eMapIconType_Pro_Challenge:
        case eMapIconType_Pro_Sponsor:
            return Challenge::eChallengeTypes_Pro;
        case eMapIconType_NoSkateZone:
            return Challenge::eChallengeTypes_Security;
        case eMapIconType_OwnTheSpot:
            return Challenge::eChallengeTypes_OwnTheSpot;
        case eMapIconType_PointToPoint:
            return Challenge::eChallengeTypes_Point2PointRace;
        case eMapIconType_SKATE:
            return Challenge::eChallengeTypes_SKATE;
        case eMapIconType_Tutorial:
            return Challenge::eChallengeTypes_Tutorial;
        case eMapIconType_Photographer:
            return Challenge::eChallengeTypes_Photo;
        case eMapIconType_TrainStation:
            return Challenge::eChallengeTypes_TrainStation;
        case eMapIconType_SkateShopSmag:
            return Challenge::eChallengeTypes_SkateShop;
        case eMapIconType_SkateShopAdidas:
            return Challenge::eChallengeTypes_SkateShop;
        case eMapIconType_SkateShopThrasher:
            return Challenge::eChallengeTypes_SkateShop;
        case eMapIconType_Film:
            return Challenge::eChallengeTypes_Film;
        case eMapIconType_XGames:
            return Challenge::eChallengeTypes_MegaRamp;
        default:
            return Challenge::eChallengeTypes_Unknown;
    }
}
/// \return The heading of an orientation's forward (z) axis.
// 0x8386EE50
float MapBackEndManager::GetRotationAngle(rw::math::vpu::Matrix44Affine matrixOrientation)
{
    return Math::GetHeadingFromVector(matrixOrientation.GetZ());
}

// 0x8386EE80
void MapBackEndManager::AddChallengeIcon(ChallengeRuntime::cActivity *activity, bool pinchPoint)
{
    Challenge::tLocationID locationID = activity->Location();
    rw::math::vpu::Matrix44Affine mat = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetLocationManager().GetStreamerLocation(locationID.LocationName);
    rw::math::vpu::Vector3 locationPosition(0.0f, 0.0f, 0.0f);
    locationPosition = mat.Pos();

    // No location (at the origin): no icon.
    if (locationPosition.GetX() == 0.0f && locationPosition.GetZ() == 0.0f)
        return;

    eMapProgCategory newPathType = GetIconPath(activity);
    eMapIconType iconType = GetIconType(activity);

    if (iconType == eMapIconType_OwnTheSpot)
    {
        UnlockablesBackEnd *ulbe = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(BE_MODULE_UNLOCKABLES));
        bool unlocked = ulbe->IsUnlocked(UnlockablesBackEnd::eUNLOCK_OWN_THE_SPOT, UnlockablesBackEnd::GetStringHash(activity->Name()));
        if (!unlocked)
        {

            return;
        }
    }
    if ((iconType == eMapIconType_SkateShopSmag || iconType == eMapIconType_SkateShopThrasher || iconType == eMapIconType_SkateShopAdidas) &&

        activity->ChallengeType() != Challenge::eChallengeTypes_Goto)
    {
        bool isShopOpen = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsShopAvailable(activity);

        if (!isShopOpen)
        {
            return;
        }
    }


    AddChallengeIcon(activity->GetCollection(), activity->ChallengeType(), newPathType, locationPosition, iconType, pinchPoint);
}

// 0x8386F110
void MapBackEndManager::AddChallengeIcon(unsigned __int64 intChallengeID, Challenge::eChallengeTypes challengeType, eMapProgCategory pathType, rw::math::vpu::Vector3 newPosition, eMapIconType iconType, bool pinchPoint)
{
    int intIconIndex = GetIconIndex(intChallengeID, MapIconData::mPedestrianID_Default, MapIconData::mChallengeItemNumber_Default);


    if (intIconIndex == kNoIcon)
    {
        intIconIndex = GetNextEmptyIconIndex();
        XCORE_ASSERT((intIconIndex != kNoIcon));
        mIconData[intIconIndex].SetChallengeID(intChallengeID);
    }

    ChallengeRuntime::cActivity *activity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(intChallengeID);
    mIconData[intIconIndex].SetIconType(activity);
    mIconData[intIconIndex].SetPathType(pathType);
    mIconData[intIconIndex].SetPosition(newPosition);
    mIconData[intIconIndex].SetIsMiniMapOnly(false);
    mIconData[intIconIndex].SetIsPinchPoint(pinchPoint);
}
/// Adds an icon for one object of a challenge at a named location (minimap only).
// 0x8386F2C8
void MapBackEndManager::AddChallengeObjectIcon(ChallengeRuntime::cActivity *activity, int intObjectIndex, eMapIconType iconType, Challenge::tLocationID placeLocation)
{
    rw::math::vpu::Vector3 locationPosition = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetLocationManager().GetLocationPosition(placeLocation.LocationName);
    rw::math::vpu::Matrix44Affine transform = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetLocationManager().GetLocationOrientation(placeLocation.LocationName);
    AddChallengeObjectIcon(activity->GetCollection(), intObjectIndex, iconType, locationPosition, GetRotationAngle(transform));
}
/// Adds (or updates) the minimap icon of one object of a challenge.
// 0x8386F3B0
void MapBackEndManager::AddChallengeObjectIcon(unsigned __int64 intChallengeID, int intObjectIndex, eMapIconType iconType, rw::math::vpu::Vector3 newPosition, float rotAngle)
{
    int intIconIndex = GetIconIndex(intChallengeID, MapIconData::mPedestrianID_Default, intObjectIndex);

    if (intIconIndex == kNoIcon)
    {
        intIconIndex = GetNextEmptyIconIndex();
        XCORE_ASSERT((intIconIndex != kNoIcon));
        mIconData[intIconIndex].SetChallengeID(intChallengeID);
        mIconData[intIconIndex].SetChallengeItemNumber(intObjectIndex);
    }

    mIconData[intIconIndex].SetIconType(iconType);
    mIconData[intIconIndex].SetPosition(newPosition);
    mIconData[intIconIndex].SetRotation(rotAngle);
    mIconData[intIconIndex].SetIsMiniMapOnly(true);
}
/// Adds (or updates) the minimap icon of a pedestrian.
// 0x8386F500
void MapBackEndManager::AddPedestrianIcon(unsigned __int64 intPedestrianID, eMapIconType iconType, rw::math::vpu::Vector3 newPosition, float rotAngle, float scale)
{
    int intIconIndex = GetIconIndex(MapIconData::mChallengeID_Default, intPedestrianID, MapIconData::mChallengeItemNumber_Default);

    if (intIconIndex == kNoIcon)
    {
        intIconIndex = GetNextEmptyIconIndex();
        XCORE_ASSERT((intIconIndex != kNoIcon));
        mIconData[intIconIndex].SetPedestrianID(intPedestrianID);
    }

    mIconData[intIconIndex].SetIconType(iconType);
    mIconData[intIconIndex].SetPosition(newPosition);
    mIconData[intIconIndex].SetRotation(rotAngle);
    mIconData[intIconIndex].SetScale(scale);
    mIconData[intIconIndex].SetIsMiniMapOnly(true);
}
/// Adds (or updates) an icon by pedestrian id that shows on both maps (the map screen's waypoint marker).
// 0x8386F658
void MapBackEndManager::UpdateGenericIcon(unsigned __int64 intPedestrianID, eMapIconType iconType, rw::math::vpu::Vector3 newPosition, float rotAngle, float scale)
{
    int intIconIndex = GetIconIndex(MapIconData::mChallengeID_Default, intPedestrianID, MapIconData::mChallengeItemNumber_Default);

    if (intIconIndex == kNoIcon)
    {
        intIconIndex = GetNextEmptyIconIndex();
        XCORE_ASSERT((intIconIndex != kNoIcon));
        mIconData[intIconIndex].SetPedestrianID(intPedestrianID);
    }

    mIconData[intIconIndex].SetIconType(iconType);
    mIconData[intIconIndex].SetPosition(newPosition);
    mIconData[intIconIndex].SetRotation(rotAngle);
    mIconData[intIconIndex].SetScale(scale);
}
/// Moves the icon of a challenge object (it must exist).
// 0x8386F798
void MapBackEndManager::UpdateChallengeObjectIcon(unsigned __int64 intChallengeID, int intObjectIndex, rw::math::vpu::Vector3 newPosition, float rotAngle)
{
    int intIconIndex = GetIconIndex(intChallengeID, MapIconData::mPedestrianID_Default, intObjectIndex);


    XCORE_ASSERT((intIconIndex != kNoIcon));

    mIconData[intIconIndex].SetPosition(newPosition);
    mIconData[intIconIndex].SetRotation(rotAngle);
}
/// Adds or moves a security guard's minimap icon.
// 0x8386F860
void MapBackEndManager::UpdateSecurityGuardIcon(unsigned __int64 intPedestrianID, rw::math::vpu::Vector3 newPosition, float rotAngle)
{
    int intIconIndex = GetIconIndex(MapIconData::mChallengeID_Default, intPedestrianID, MapIconData::mChallengeItemNumber_Default);

    if (intIconIndex == kNoIcon)
    {

        AddPedestrianIcon(intPedestrianID, eMapIconType_SecurityGuard, newPosition, rotAngle, 1.0f);
    }
    else
    {
        mIconData[intIconIndex].SetPosition(newPosition);
        mIconData[intIconIndex].SetRotation(rotAngle);
        mIconData[intIconIndex].SetIconType(eMapIconType_SecurityGuard);
        mIconData[intIconIndex].SetIsMiniMapOnly(true);
    }
}
/// Adds or moves an offline competitor's minimap icon.
// 0x8386F998
void MapBackEndManager::UpdateCompetitorIcon(unsigned __int64 intPedestrianID, rw::math::vpu::Vector3 newPosition, float rotAngle, float scale)
{
    int intIconIndex = GetIconIndex(MapIconData::mChallengeID_Default, intPedestrianID, MapIconData::mChallengeItemNumber_Default);

    if (intIconIndex == kNoIcon)
    {

        AddPedestrianIcon(intPedestrianID, eMapIconType_Competitor, newPosition, rotAngle, scale);
    }
    else
    {

        mIconData[intIconIndex].SetIconType(eMapIconType_Competitor);
        mIconData[intIconIndex].SetPosition(newPosition);
        mIconData[intIconIndex].SetRotation(rotAngle);
        mIconData[intIconIndex].SetScale(scale);
    }
}
/// Adds or moves an online competitor's minimap icon (icon OnlineCompetitor01.. by pedestrian id 1..).
// 0x8386FAD0
void MapBackEndManager::UpdateOnlineCompetitorIcon(unsigned __int64 intPedestrianID, rw::math::vpu::Vector3 newPosition, float rotAngle, float scale)
{
    int intIconIndex = GetIconIndex(MapIconData::mChallengeID_Default, intPedestrianID, MapIconData::mChallengeItemNumber_Default);

    if (intIconIndex == kNoIcon)
    {

        AddPedestrianIcon(intPedestrianID, (eMapIconType)(intPedestrianID + eMapIconType_OnlineCompetitorBegin - 1), newPosition, rotAngle, scale);
    }
    else
    {

        mIconData[intIconIndex].SetIconType((eMapIconType)(intPedestrianID + eMapIconType_OnlineCompetitorBegin - 1));
        mIconData[intIconIndex].SetPosition(newPosition);
        mIconData[intIconIndex].SetRotation(rotAngle);
        mIconData[intIconIndex].SetScale(scale);
    }
}
/// Adds or moves the follow-the-leader icon.
// 0x8386FC20
void MapBackEndManager::UpdateFollowLeaderIcon(unsigned __int64 intPedestrianID, rw::math::vpu::Vector3 newPosition, float rotAngle, float scale)
{
    int intIconIndex = GetIconIndex(MapIconData::mChallengeID_Default, intPedestrianID, MapIconData::mChallengeItemNumber_Default);

    if (intIconIndex == kNoIcon)
    {

        AddPedestrianIcon(intPedestrianID, eMapIconType_FollowLeader, newPosition, rotAngle, scale);
    }
    else
    {
        mIconData[intIconIndex].SetPosition(newPosition);
        mIconData[intIconIndex].SetRotation(rotAngle);
        mIconData[intIconIndex].SetScale(scale);
    }
}
/// Adds or moves the online session marker icon.
// 0x8386FD38
void MapBackEndManager::UpdateSessionMarkerIcon(unsigned __int64 intPedestrianID, rw::math::vpu::Vector3 newPosition, float rotAngle, float scale)
{
    int intIconIndex = GetIconIndex(MapIconData::mChallengeID_Default, intPedestrianID, MapIconData::mChallengeItemNumber_Default);

    if (intIconIndex == kNoIcon)
    {

        AddPedestrianIcon(intPedestrianID, eMapIconType_SessionMarker, newPosition, rotAngle, scale);
    }
    else
    {
        mIconData[intIconIndex].SetPosition(newPosition);
        mIconData[intIconIndex].SetRotation(rotAngle);
        mIconData[intIconIndex].SetScale(scale);
    }
}

// 0x8386FE50
void MapBackEndManager::UpdateChallengeObjectIconType(ChallengeRuntime::cActivity *activity, int intObjectIndex, eMapIconType newIconType)
{
    UpdateChallengeObjectIconType(activity->GetCollection(), intObjectIndex, newIconType);
}
/// Changes the icon type of a challenge object's icon (it must exist).
// 0x8386FEB8
void MapBackEndManager::UpdateChallengeObjectIconType(unsigned __int64 intChallengeID, int intObjectIndex, eMapIconType newIconType)
{
    int intIconIndex = GetIconIndex(intChallengeID, MapIconData::mPedestrianID_Default, intObjectIndex);


    XCORE_ASSERT((intIconIndex != kNoIcon));

    mIconData[intIconIndex].SetIconType(newIconType);
}
/// Refreshes the icons of the other skaters (pedestrian ids 1..6): AI skaters as competitors (the leader of
/// a follow challenge as the follow-leader icon), remote skaters of a network game as online competitors.
// 0x8386FF48
void MapBackEndManager::RefreshCompetitorIcons()
{
    if (boolInit)
        return;

    ChallengeRuntime::cActivity *challenge = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetMainChallenge();
    SkaterManager *skateManager = &SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetSkaterManager();
    int localSimIndex = skateManager->GetLocalSimIndex();
    bool netGame = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().IsNetworkGame();
    for (unsigned int i = 0; i < kMapManagerMaxSkaters; ++i)
    {
        const Actor *actor = skateManager->FindByIndex(i);
        unsigned __int64 pedId = i + 1;

        if (actor == NULL)
        {

            RemovePedestrianIcon(pedId);
            continue;
        }


        if (actor->GetAIController() != NULL)
        {
            if (challenge != NULL && challenge->ChallengeType() == Challenge::eChallengeTypes_Follow)
            {
                if (actor->GetPlayerID() == 1)
                {

                    UpdateFollowLeaderIcon(pedId, actor->GetPosition(), actor->GetHeading(), 1.1f);
                }
                else
                {
                    UpdateCompetitorIcon(pedId, actor->GetPosition(), actor->GetHeading(), 1.0f);
                }
            }
            else
            {
                UpdateCompetitorIcon(pedId, actor->GetPosition(), actor->GetHeading(), 1.0f);
            }
        }
        else
        if (netGame)
        {

            if (actor->GetPlayerID() != localSimIndex && actor != skateManager->GetLocal())
            {
                UpdateOnlineCompetitorIcon(pedId, actor->GetPosition(), actor->GetHeading(), 1.0f);
            }
            else
            {
                RemovePedestrianIcon(pedId);
            }
        }
    }

}
// 0x83870250
void MapBackEndManager::UpdateChallengeObjectIconFrame(unsigned __int64 intChallengeID, int intObjectIndex, int newFrame)
{
    int intIconIndex = GetIconIndex(intChallengeID, MapIconData::mPedestrianID_Default, intObjectIndex);

    if (intIconIndex == kNoIcon)
        RemoveChallengeObjectIcon(intChallengeID, intObjectIndex);
    else
        mIconData[intIconIndex].SetAnimationFrame(newFrame);
}
/// Sets the animation frame of a pedestrian's icon (the icon is removed when it is missing).
// 0x838702D8
void MapBackEndManager::UpdatePedestrianIconFrame(unsigned __int64 intPedestrianID, int newFrame)
{
    int intIconIndex = GetIconIndex(MapIconData::mChallengeID_Default, intPedestrianID, MapIconData::mChallengeItemNumber_Default);

    if (intIconIndex == kNoIcon)
        RemovePedestrianIcon(intPedestrianID);
    else
        mIconData[intIconIndex].SetAnimationFrame(newFrame);
}
/// Starts a pedestrian icon's chase animation: its frame is the simulation time in milliseconds.
// 0x83870360
void MapBackEndManager::UpdatePedestrianIconChaseStarted(unsigned __int64 intPedestrianID)
{
    int intIconIndex = GetIconIndex(MapIconData::mChallengeID_Default, intPedestrianID, MapIconData::mChallengeItemNumber_Default);
    int start_time_ms = (int)(SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetTime() * 1000.0f);

    if (intIconIndex == kNoIcon)
        RemovePedestrianIcon(intPedestrianID);
    else
        UpdatePedestrianIconFrame(intPedestrianID, start_time_ms);
}

// 0x83870408
void MapBackEndManager::SetChallengeIconFEOnly(ChallengeRuntime::cActivity *activity, bool isFEOnly)
{
    SetChallengeIconFEOnly(activity->GetCollection(), isFEOnly);
}
/// Shows a challenge's icon on the front-end map only (or on both maps).
// 0x83870458
void MapBackEndManager::SetChallengeIconFEOnly(unsigned __int64 intChallengeID, bool isFEOnly)
{
    int intIconIndex = GetIconIndex(intChallengeID, MapIconData::mPedestrianID_Default, MapIconData::mChallengeItemNumber_Default);


    XCORE_ASSERT((intIconIndex != kNoIcon));

    mIconData[intIconIndex].SetIsFEMapOnly(isFEOnly);
}

// 0x838704F0
void MapBackEndManager::RemoveAllIcons()
{
    for (int intIndex = 0; intIndex < kMaxMapIconsTracked; ++intIndex)
    {
        mIconData[intIndex].ResetIconData(); }

}

// 0x83870550
void MapBackEndManager::RemoveChallengeIcon(ChallengeRuntime::cActivity *activity)
{
    RemoveChallengeIcon(activity->GetCollection());
}
/// Removes a challenge's icon: the last used icon moves into its slot so the used slots stay packed.
// 0x83870590
void MapBackEndManager::RemoveChallengeIcon(unsigned __int64 intChallengeID)
{
    int intIconIndex = GetIconIndex(intChallengeID, MapIconData::mPedestrianID_Default, MapIconData::mChallengeItemNumber_Default);

    if (intIconIndex != kNoIcon)
    {
        int intLastIconIndex = GetNextEmptyIconIndex() - 1;

        OverwriteIcons(intLastIconIndex, intIconIndex);
    }
}

// 0x83870608
void MapBackEndManager::RemoveAllChallengeIcon(ChallengeRuntime::cActivity *activity)
{
    RemoveAllChallengeIcon(activity->GetCollection());
}
/// Removes every icon of a challenge (the challenge itself and all its objects), keeping the slots packed.
// 0x83870648
void MapBackEndManager::RemoveAllChallengeIcon(unsigned __int64 intChallengeID)
{
    for (int intIndex = 0; intIndex < kMaxMapIconsTracked; ++intIndex)
    {
        if (mIconData[intIndex].GetChallengeID() == intChallengeID)
        {
            int intLastIconIndex = GetNextEmptyIconIndex() - 1;
            OverwriteIcons(intLastIconIndex, intIndex);

            // The slot now holds the moved icon: check it again.
            intIndex--;
        }
    }
}
// 0x838706E8
void MapBackEndManager::RemovePedestrianIcon(unsigned __int64 intPedestrianID)
{
    int intIconIndex = GetIconIndex(MapIconData::mChallengeID_Default, intPedestrianID, MapIconData::mChallengeItemNumber_Default);

    if (intIconIndex != kNoIcon)
    {
        int intLastIconIndex = GetNextEmptyIconIndex() - 1;

        OverwriteIcons(intLastIconIndex, intIconIndex);
    }
}

// 0x83870760
void MapBackEndManager::RemoveChallengeObjectIcon(ChallengeRuntime::cActivity *activity, int intObjectIndex)
{
    RemoveChallengeObjectIcon(activity->GetCollection(), intObjectIndex);
}
/// Removes the icon of one challenge object, keeping the slots packed.
// 0x838707B0
void MapBackEndManager::RemoveChallengeObjectIcon(unsigned __int64 intChallengeID, int intObjectIndex)
{
    int intIconIndex = GetIconIndex(intChallengeID, MapIconData::mPedestrianID_Default, intObjectIndex);

    if (intIconIndex != kNoIcon)
    {
        int intLastIconIndex = GetNextEmptyIconIndex() - 1;
        OverwriteIcons(intLastIconIndex, intIconIndex);
    }
}

// 0x83870828
void MapBackEndManager::ResetFEIconIterator()
{
    intFEIndex = 0;
    FECursor = NULL;
}
/// Restarts the HUD iterator (the competitor icons are refreshed first).
// 0x83870848
void MapBackEndManager::ResetHUDIconIterator()
{



    RefreshCompetitorIcons();

    intHUDIndex = 0;
    HUDCursor = NULL;
}
/// \return The next icon of the front-end map (minimap-only icons skipped), NULL at the end.
// 0x83870888
MapIconData *MapBackEndManager::GetNextFEIcon()
{
    bool boolNotDone = true;

    if (mIconData[intFEIndex].CompareID(MapIconData::mChallengeID_Default, MapIconData::mPedestrianID_Default, MapIconData::mChallengeItemNumber_Default))
    {
        return NULL;
    }

    FECursor = &mIconData[intFEIndex];

    while (boolNotDone && intFEIndex < kMaxMapIconsTracked)
    {
        if (mIconData[intFEIndex].CompareID(MapIconData::mChallengeID_Default, MapIconData::mPedestrianID_Default, MapIconData::mChallengeItemNumber_Default))
        {
            return FECursor;
        }

        intFEIndex++;

        if (!mIconData[intFEIndex].GetIsMiniMapOnly())
        {
            boolNotDone = false;
        }
    }

    return FECursor;
}
/// \return The next icon of the HUD minimap (front-end-only icons skipped), NULL at the end.
// 0x838709E8
MapIconData *MapBackEndManager::GetNextHUDIcon()
{
    bool boolNotDone = true;

    if (mIconData[intHUDIndex].CompareID(MapIconData::mChallengeID_Default, MapIconData::mPedestrianID_Default, MapIconData::mChallengeItemNumber_Default))
    {
        return NULL;
    }

    HUDCursor = &mIconData[intHUDIndex];

    while (boolNotDone && intHUDIndex < kMaxMapIconsTracked)
    {
        if (mIconData[intHUDIndex].CompareID(MapIconData::mChallengeID_Default, MapIconData::mPedestrianID_Default, MapIconData::mChallengeItemNumber_Default))
        {
            return HUDCursor;
        }

        intHUDIndex++;

        if (!mIconData[intHUDIndex].GetIsFEMapOnly())
        {
            boolNotDone = false;
        }
    }

    return HUDCursor;
}
// 0x83870B48
bool MapBackEndManager::notFEEnd()
{
    if (intFEIndex >= kMaxMapIconsTracked || mIconData[intFEIndex].CompareID(MapIconData::mChallengeID_Default, MapIconData::mPedestrianID_Default, MapIconData::mChallengeItemNumber_Default))
    {
        return false;
    }

    return true;
}

// 0x83870BD0
bool MapBackEndManager::notHUDEnd()
{
    if (intHUDIndex >= kMaxMapIconsTracked || mIconData[intHUDIndex].CompareID(MapIconData::mChallengeID_Default, MapIconData::mPedestrianID_Default, MapIconData::mChallengeItemNumber_Default))
    {
        return false;
    }

    return true;
}

/// Challenges whose icon path is not the one their name's prefix gives.
#line 864
static tSpecialIconPathMapping kSpecialIconPathMapping[] = { { GetHashValue32("he_a4_prochallenge01"), eMapProgCategory_MAX }, { GetHashValue32("he_a4_prochallenge02"), eMapProgCategory_MAX }, { GetHashValue32("he_p3_prochallenge01"), eMapProgCategory_Hero }, { GetHashValue32("he_p5_follow01"), eMapProgCategory_MAX }, { GetHashValue32("fp_pe_besttrick01"), eMapProgCategory_MAX }, { GetHashValue32("fp_pe_besttrick02"), eMapProgCategory_MAX }, { GetHashValue32("fp_pe_jam01"), eMapProgCategory_MAX }, { GetHashValue32("ah_a3_prochallenge01"), eMapProgCategory_MAX }, { GetHashValue32("ah_a4_prochallenge01"), eMapProgCategory_MAX }, { GetHashValue32("ah_p5_prochallenge01"), eMapProgCategory_MAX }, { GetHashValue32("ah_p5_prochallenge02"), eMapProgCategory_MAX },
};





/// \return The progression path of a challenge's icon: the special mapping, else by name prefix ("ah_"
///         anti-hero, "f..." none, else hero).
// 0x83870C58
eMapProgCategory MapBackEndManager::GetIconPath(ChallengeRuntime::cActivity *activity) const
{
    const char *activityName = activity->Name();
    XCORE_ASSERT(activity != 0);
    unsigned int activityNameHash = GetHashValue32(activityName);


    for (unsigned int i = 0; i < xLENGTHOF(kSpecialIconPathMapping); ++i)
    {
        if (activityNameHash == kSpecialIconPathMapping[i].ActivityHash)
        {
            return kSpecialIconPathMapping[i].IconPath;
        }
    }


    char firstLetter = activityName[0];
    switch (firstLetter)
    {
        case 'a':
        {
            return eMapProgCategory_AntiHero;
        }
        case 'f':
        {
            return eMapProgCategory_MAX;
        }
        default:
        {
            return eMapProgCategory_Hero;
        }
    }

}
/// Sets the icon type from a challenge (MapBackEndManager::GetIconType); no change for NULL.
// 0x83870D70
void MapIconData::SetIconType(Attrib::Gen::challenges *activity)
{
    if (activity != NULL)
    {
        MapBackEndManager *mapBackEnd = static_cast<MapBackEndManager *>(BackEndManager::GetInterface(BE_MODULE_MAP));
        mIconType = mapBackEnd->GetIconType(activity);
    }
}

} // namespace BE
} // namespace Sk8
