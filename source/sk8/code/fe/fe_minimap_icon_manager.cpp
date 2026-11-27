// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::FrontEndMiniMapIconManager: collects the mini map icons of the map back end on the sim side (fading
/// and culling them by distance), hands them to the render side under a mutex and draws them around the mini map;
/// also the icon list FrontEndMiniMapIcons and the icon textures (MiniMapIcon::GetAssetID).
///
/// The code of the 10/11/2007 zd link and of the final build (sk8_na_f fe_lib.obj, 0x82444510..0x82445A50); the
/// 10/10 decomp had moved it to fe/hud2/components/MiniMapIconManager.cpp (kept, unbuilt). The source lines are
/// the same: the zd 10/11 asserts and prints carry the lines of the 10/10 file (GetMinimapIcon 607, AddIcon 629).
/// Comment addresses are the final build's (its map names them).
///
/// Built in the fe_lib unity build after fe_minimap.cpp: RenderIconOnScreen draws with fe_minimap.cpp's static
/// STANDARD_UV, so this file compiles only in that unit.

#include "fe_minimap_icon_manager.h"

#include "fe/fe_thumbnail.h"
#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "be/map/be_mapmanager.h"
#include "be/missions/be_missionmanager.h"
#include "eathread/eathread_mutex.h"
#include "presentation/presentation.h"
#include "rw/audio/core/private/pbase.h"
#include "rw/math/fpu/constants.h"
#include "scaffold/core/math/angle.h"
#include "scaffold/core/math/math.h"

namespace Sk8 {
namespace FE {

/// Tuning of the mini map icons (console variables, section FE_MiniMap_Icons).
namespace {

cVarIntRef kFEMiniMapPlayerIconSize("FE_MiniMap_Icons", "kFEMiniMapPlayerIconSize", "Size - Player", 16, 2, 32, NULL);
cVarIntRef kFEMiniMapEventIconSize("FE_MiniMap_Icons", "kFEMiniMapEventIconSize", "Size - Event", 32, 2, 32, NULL);
cVarIntRef kFEMiniMapOnlineSkaterIconSize("FE_MiniMap_Icons", "kFEMiniMapOnlineSkaterIconSize", "Size - Skaters(online)", 16, 2, 32, NULL);
cVarFloatRef kFEMiniMapIconAlpha("FE_MiniMap_Icons", "kFEMiniMapIconAlpha", "Alpha", 1.0f, 0.1f, 1.0f, NULL);
cVarFloatRef kFEMiniMapOuterRingRadius("FE_MiniMap_Icons", "kFEMiniMapOuterRingRadius", "Radius - Ring", 71.2811f, 10.0f, 256.0f, NULL);
cVarFloatRef kFEMiniMapDistanceForFadeStart("FE_MiniMap_Icons", "kFEMiniMapDistanceForFadeStart", "Fade Start", 60.0f, 10.0f, 600.0f, NULL);
cVarFloatRef kFEMiniMapDistanceForFadeFarDistance("FE_MiniMap_Icons", "kFEMiniMapDistanceForFadeFarDistance", "Fade Far Distance", 350.0f, 10.0f, 600.0f, NULL);
cVarFloatRef kFEMiniMapDistanceForDisappear("FE_MiniMap_Icons", "kFEMiniMapDistanceForDisappear", "Fade End All", 10000.0f, 10.0f, 10000.0f, NULL);
cVarFloatRef kFEMiniMapDistanceForDisappearGlobal("FE_MiniMap_Icons", "kFEMiniMapDistanceForDisappearGlobal", "Fade End Global Challenges", 350.0f, 10.0f, 10000.0f, NULL);
cVarFloatRef kFEMiniMapDistanceForDisappearSkateShop("FE_MiniMap_Icons", "kFEMiniMapDistanceForDisappearSkateShop", "Fade End Skate Shops", 250.0f, 10.0f, 5000.0f, NULL);
cVarFloatRef kFEMiniMapDistanceForDisappearTrain("FE_MiniMap_Icons", "kFEMiniMapDistanceForDisappearTrain", "Fade End Train", 250.0f, 10.0f, 5000.0f, NULL);
cVarFloatRef kFEMiniMapDistanceForDisappearOwnTheSpot("FE_MiniMap_Icons", "kFEMiniMapDistanceForDisappearOwnTheSpot", "Fade End Own The Spot", 250.0f, 10.0f, 5000.0f, NULL);
cVarFloatRef kFEMiniMapDistanceForDisappearSecurity("FE_MiniMap_Icons", "kFEMiniMapDistanceForDisappearSecurity", "Fade End Security", 200.0f, 10.0f, 5000.0f, NULL);
cVarFloatRef kFEMiniMapPopupIconScale("FE_MiniMap_Icons", "kFEMiniMapPopupIconScale", "Popup Scale", 9.3f, 1.0f, 512.0f, NULL);
cVarFloatRef kFEMiniMapPopupIconFadeInLength("FE_MiniMap_Icons", "kFEMiniMapPopupIconFadeInLength", "Popup FadeIn Length", 0.1f, 0.01f, 20.0f, NULL);
cVarFloatRef kFEMiniMapPopupIconZoomDelay("FE_MiniMap_Icons", "kFEMiniMapPopupIconZoomDelay", "Popup Zoom Delay", 0.8f, 0.01f, 20.0f, NULL);
cVarFloatRef kFEMiniMapPopupIconZoomLength("FE_MiniMap_Icons", "kFEMiniMapPopupIconZoomLength", "Popup Zoom Length of Anim", 0.4f, 0.001f, 10.0f, NULL);
cVarBoolRef kFEMiniMapUseDebugIcons("FE_MiniMap_Icons", "kFEMiniMapUseDebugIcons", "zDebug Icons", false, NULL);

}

// MiniMapIcon and FrontEndMiniMapIcons members the final map marks inline ("f i", fe_lib.obj 0x82401320..0x824013D8);
// fe_thumbnail.h only declares them, so they are defined here.
// f 0x82401370
MiniMapIcon::MiniMapIcon(unsigned int type, bool pinchPoint, rw::math::vpu::Vector2 pos, float rot, int state, int path)
: mType(type),
  mPinchPoint(pinchPoint),
  mPos(pos),
  mRot(rot),
  mScale(1.0),
  mState(state),
  mPath(path)
{
}

// f 0x82401320
MiniMapIcon::MiniMapIcon()
: mType(0),
  mPinchPoint(false),
  mPos(0.0, 0.0),
  mRot(0.0),
  mScale(1.0),
  mState(-1)
{
}

// f 0x824013B0
bool MiniMapIcon::IsValid() const
{
    return mState != -1;
}

// f 0x824013C8
void MiniMapIcon::Reset()
{
    mState = -1;
}

// f 0x824013D8
FrontEndMiniMapIcons::FrontEndMiniMapIcons()
{
    Clear();
}

/// Textures of the mini map icons, by icon type and (for challenges) the magazine or sponsor path.
static assman::cAssetID icon_asset_chal_BestTrick_Thrasher("minimap\\minimap_icons\\mini_icon_chal_besttrick_thrash.Texture");
static assman::cAssetID icon_asset_chal_BestTrick_SkateMag("minimap\\minimap_icons\\mini_icon_chal_besttrick_smag.Texture");
static assman::cAssetID icon_asset_chal_BestTrick_NoPath("minimap\\minimap_icons\\mini_icon_chal_besttrick_nopath.Texture");
static assman::cAssetID icon_asset_chal_deathRace_Thrasher("minimap\\minimap_icons\\mini_icon_chal_deathrace_thrash.Texture");
static assman::cAssetID icon_asset_chal_deathRace_SkateMag("minimap\\minimap_icons\\mini_icon_chal_deathrace_smag.Texture");
static assman::cAssetID icon_asset_chal_demo_Thrasher("minimap\\minimap_icons\\mini_icon_chal_demo_thrash.Texture");
static assman::cAssetID icon_asset_chal_demo_SkateMag("minimap\\minimap_icons\\mini_icon_chal_demo_smag.Texture");
static assman::cAssetID icon_asset_chal_followme_Thrasher("minimap\\minimap_icons\\mini_icon_chal_followme_thrash.Texture");
static assman::cAssetID icon_asset_chal_followme_SkateMag("minimap\\minimap_icons\\mini_icon_chal_followme_smag.Texture");
static assman::cAssetID icon_asset_chal_followme_NoPath("minimap\\minimap_icons\\mini_icon_chal_followme_nopath.Texture");
static assman::cAssetID icon_asset_chal_jam_Thrasher("minimap\\minimap_icons\\mini_icon_chal_jam_thrash.Texture");
static assman::cAssetID icon_asset_chal_jam_SkateMag("minimap\\minimap_icons\\mini_icon_chal_jam_smag.Texture");
static assman::cAssetID icon_asset_chal_jam_NoPath("minimap\\minimap_icons\\mini_icon_chal_jam_nopath.Texture");
static assman::cAssetID icon_asset_chal_ownthespotfound("minimap\\minimap_icons\\mini_icon_spot.Texture");
static assman::cAssetID icon_asset_chal_ownthespotowned("minimap\\minimap_icons\\mini_icon_spotowned.Texture");
static assman::cAssetID icon_asset_chal_photo_Thrasher("minimap\\minimap_icons\\mini_icon_chal_photo_thrash.Texture");
static assman::cAssetID icon_asset_chal_photo_SkateMag("minimap\\minimap_icons\\mini_icon_chal_photo_smag.Texture");
static assman::cAssetID icon_asset_chal_pro_Thrasher("minimap\\minimap_icons\\mini_icon_chal_pro_thrash.Texture");
static assman::cAssetID icon_asset_chal_pro_SkateMag("minimap\\minimap_icons\\mini_icon_chal_pro_smag.Texture");
static assman::cAssetID icon_asset_chal_pro_sponsor("minimap\\minimap_icons\\map_icon_chal_pro.Texture");
static assman::cAssetID icon_asset_chal_skate_Thrasher("minimap\\minimap_icons\\mini_icon_chal_skate_thrash.Texture");
static assman::cAssetID icon_asset_chal_skate_SkateMag("minimap\\minimap_icons\\mini_icon_chal_skate_smag.Texture");
static assman::cAssetID icon_asset_chal_skate("minimap\\minimap_icons\\mini_icon_chal_skate_nopath.Texture");
static assman::cAssetID icon_asset_chal_tutorial_Thrasher("minimap\\minimap_icons\\mini_icon_chal_tutorial_thrash.Texture");
static assman::cAssetID icon_asset_chal_tutorial_SkateMag("minimap\\minimap_icons\\mini_icon_chal_tutorial_smag.Texture");
static assman::cAssetID icon_asset_chal_security("minimap\\minimap_icons\\mini_icon_security.Texture");
static assman::cAssetID icon_asset_shop_adidas("minimap\\minimap_icons\\mini_icon_shop_adidas.Texture");
static assman::cAssetID icon_asset_shop_smag("minimap\\minimap_icons\\mini_icon_shop_smag.Texture");
static assman::cAssetID icon_asset_shop_thrasher("minimap\\minimap_icons\\mini_icon_shop_thrash.Texture");
static assman::cAssetID icon_asset_Player("minimap\\minimap_icons\\mini_icon_arrow.Texture");
static assman::cAssetID icon_asset_Competitor("minimap\\minimap_icons\\mini_icon_skater.Texture");
static assman::cAssetID icon_asset_FollowLeader("minimap\\minimap_icons\\mini_icon_follow.Texture");
static assman::cAssetID icon_asset_PlanB_Teleporter("minimap\\minimap_icons\\mini_icon_planb.Texture");
static assman::cAssetID icon_asset_XGames_Teleporter("minimap\\minimap_icons\\mini_icon_chal_xgames.Texture");
static assman::cAssetID icon_asset_MegaCompound_Teleporter("minimap\\minimap_icons\\mini_icon_megapark.Texture");
static const assman::cAssetID icon_asset_OnlineCompetitor[6] = {
    "minimap\\minimap_icons\\mini_icon_skater01.Texture",
    "minimap\\minimap_icons\\mini_icon_skater02.Texture",
    "minimap\\minimap_icons\\mini_icon_skater03.Texture",
    "minimap\\minimap_icons\\mini_icon_skater04.Texture",
    "minimap\\minimap_icons\\mini_icon_skater05.Texture",
    "minimap\\minimap_icons\\mini_icon_skater06.Texture"
};
static assman::cAssetID icon_asset_TrainStation("minimap\\minimap_icons\\mini_icon_trainstation.Texture");
static assman::cAssetID icon_asset_raceGate("minimap\\minimap_icons\\mini_icon_racegate.Texture");
static assman::cAssetID icon_asset_waypoint("minimap\\minimap_icons\\mini_icon_waypoint.Texture");
static assman::cAssetID icon_asset_sessionmarker("minimap\\minimap_icons\\mini_icon_marker.Texture");
static assman::cAssetID icon_asset_northmarker("minimap\\minimap_icons\\mini_icon_north.Texture");
static assman::cAssetID icon_asset_missing_icon("minimap\\minimap_icons\\missingtexture.Texture");

/// Test icons shown instead of the map back end's when kFEMiniMapUseDebugIcons is set: one of each kind in a grid.
MiniMapIcon dummy_events[24] = {
    MiniMapIcon(BE::eMapIconType_None, false, rw::math::vpu::Vector2(60.0f, 700.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_TrainStation, false, rw::math::vpu::Vector2(100.0f, 700.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_SkateShopSmag, false, rw::math::vpu::Vector2(140.0f, 700.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_SkateShopSmag, false, rw::math::vpu::Vector2(140.0f, 600.0f), 0.0f, 0, 1),
    MiniMapIcon(BE::eMapIconType_Photographer, false, rw::math::vpu::Vector2(180.0f, 700.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_SecurityGuard, false, rw::math::vpu::Vector2(220.0f, 700.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_SecurityCamera, false, rw::math::vpu::Vector2(260.0f, 700.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_Competitor, false, rw::math::vpu::Vector2(300.0f, 700.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_StartLine, false, rw::math::vpu::Vector2(60.0f, 800.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_FinishLine, false, rw::math::vpu::Vector2(100.0f, 800.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_NextCheckpoint, false, rw::math::vpu::Vector2(140.0f, 800.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_Checkpoint, false, rw::math::vpu::Vector2(180.0f, 800.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_CheckpointDone, false, rw::math::vpu::Vector2(220.0f, 800.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_Best_Trick, false, rw::math::vpu::Vector2(260.0f, 800.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_DeathRace, false, rw::math::vpu::Vector2(300.0f, 800.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_Demo, false, rw::math::vpu::Vector2(60.0f, 900.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_FollowMe, false, rw::math::vpu::Vector2(100.0f, 900.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_Jam, false, rw::math::vpu::Vector2(140.0f, 900.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_NoSkateZone, false, rw::math::vpu::Vector2(180.0f, 900.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_OwnTheSpotFound, false, rw::math::vpu::Vector2(220.0f, 900.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_PointToPoint, false, rw::math::vpu::Vector2(260.0f, 900.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_SKATE, false, rw::math::vpu::Vector2(300.0f, 900.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_Pro_Challenge, false, rw::math::vpu::Vector2(60.0f, 1000.0f), 0.0f, 0, 0),
    MiniMapIcon(BE::eMapIconType_Tutorial, false, rw::math::vpu::Vector2(100.0f, 1000.0f), 0.0f, 0, 0)
};

/// The simulation singleton (game time).
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;
/// The game asset manager singleton (icon textures).
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;

enum
{
    /// Icons an icon list holds (the size of FrontEndMiniMapIcons::mIcons).
    NUM_MINIMAP_ICONS_TO_DISPLAY = 50,
    /// Entries of dummy_events.
    kNumDummyEvents = 24
};

// The #line directives put the functions with asserts and prints on their PDB lines, so these pass the
// binary's __LINE__.

// f 0x82444510
/**
  \brief Creates the manager: three empty icon lists (sim, hand-over copy, render) and the mutex guarding the copy.
*/
#line 218
FrontEndMiniMapIconManager::FrontEndMiniMapIconManager()
{
    XCORE_ASSERT(ONLINE_PLAYER_ICON_FILTER_INDEX <= 32);
}

// f 0x82444588
/**
  \brief Destroys the manager.
*/
FrontEndMiniMapIconManager::~FrontEndMiniMapIconManager()
{
}

// f 0x82444590
/**
  \brief Clears the visible icon type and zone masks and the current destination.
*/
void FrontEndMiniMapIconManager::Initialize()
{
    mVisibleIconTypes = 0;
    mVisibleIconZones = 0;
    mCurrentDestination = 0;
}

// f 0x824445A8
/**
  \brief Nothing to shut down.
*/
void FrontEndMiniMapIconManager::Shutdown()
{
}

// f 0x824445B0
/**
  \brief The colour an icon is drawn with: white, fading out with its distance from the skater beyond the outer
         ring (pinch points and the north marker never fade); challenge icons keep at least a quarter alpha.
  \param icon      The icon.
  \param distance  Its distance from the skater, in world units.
  \param zoom      Mini map zoom (screen units per world unit).
  \return          White with the icon's alpha.
*/
xcore::tRGBA FrontEndMiniMapIconManager::GetIconColorTreatment(const MiniMapIcon &icon, float distance, float zoom)
{
    float alpha = 1.0f;
    distance = distance * zoom;

    if (icon.mType != BE::eMapIconType_NorthMarker)
    {
        // Off the ring: fade from FadeStart to FadeFarDistance, gone beyond Disappear.
        if (distance > kFEMiniMapOuterRingRadius && !icon.mPinchPoint)
        {
            if (distance > kFEMiniMapDistanceForDisappear)
            {
                alpha = 0.0f;
            }
            else if (distance > kFEMiniMapDistanceForFadeStart)
            {
                alpha = 1.0f - (distance - kFEMiniMapDistanceForFadeStart) / (kFEMiniMapDistanceForFadeFarDistance - kFEMiniMapDistanceForFadeStart);
            }
        }

        alpha = alpha * kFEMiniMapIconAlpha;
    }

    switch (icon.mType)
    {
    case BE::eMapIconType_Photographer:
    case BE::eMapIconType_Best_Trick:
    case BE::eMapIconType_DeathRace:
    case BE::eMapIconType_Demo:
    case BE::eMapIconType_FollowMe:
    case BE::eMapIconType_Jam:
    case BE::eMapIconType_SKATE:
    case BE::eMapIconType_Pro_Challenge:
        if (alpha <= 0.0f)
            alpha = 0.25f;
        break;

    default:
        break;
    }

    return xcore::tRGBA(1.0f, 1.0f, 1.0f, alpha);
}

// f 0x824446F8
/**
  \brief Rebuilds the sim-side icon list from the map back end's HUD icons (or from dummy_events when
         kFEMiniMapUseDebugIcons is set) and hands it to the render side.

  An icon is listed when it is within its type's disappear distance of the skater; pinch points (not during a
  mission) are always listed and animate from the time they appeared. The player's arrow is added after the
  icons, then a pop-up icon over every security guard that has just spotted the skater.
  \param dT        Frame time (unused).
  \param player_x  Skater's world x.
  \param player_z  Skater's world z.
*/
void FrontEndMiniMapIconManager::Update(unsigned int dT, float player_x, float player_z)
{
    mSimIcons.Clear();

    if (!TheSimulation::IsValid())
        return;

    bool boolActiveMission = !BE::MissionBackEndManager::IsMissionInactive();

    if (!kFEMiniMapUseDebugIcons)
    {
        BE::MapBackEndManager *mapBackEnd = (BE::MapBackEndManager *)BE::BackEndManager::GetInterface(BE::BE_MODULE_MAP);
        BE::MapIconData *mapIconData = NULL;

        mapBackEnd->ResetHUDIconIterator();
        while (mapBackEnd->notHUDEnd())
        {
            mapIconData = mapBackEnd->GetNextHUDIcon();
            rw::math::vpu::Vector3 mapIconPos = mapIconData->GetPosition();
            int anim_time = 0;

            // During a mission no icon is a pinch point.
            bool isPinchPoint = mapIconData->GetIsPinchPoint();
            if (boolActiveMission)
                isPinchPoint = false;

            bool addToList = false;
            switch (mapIconData->GetIconType())
            {
            case BE::eMapIconType_TrainStation:
                if (Math::CompareDistance(mapIconPos, rw::math::vpu::Vector3(player_x, 0.0f, player_z), kFEMiniMapDistanceForDisappearTrain) <= 0.0f)
                {
                    addToList = true;
                }
                break;

            case BE::eMapIconType_OwnTheSpot:
                if (Math::CompareDistance(mapIconPos, rw::math::vpu::Vector3(player_x, 0.0f, player_z), kFEMiniMapDistanceForDisappearOwnTheSpot) <= 0.0f)
                {
                    addToList = true;
                }
                break;

            case BE::eMapIconType_SkateShopSmag:
            case BE::eMapIconType_SkateShopThrasher:
            case BE::eMapIconType_SkateShopAdidas:
                if (isPinchPoint || Math::CompareDistance(mapIconPos, rw::math::vpu::Vector3(player_x, 0.0f, player_z), kFEMiniMapDistanceForDisappearSkateShop) <= 0.0f)
                {
                    if (isPinchPoint)
                    {
                        // Milliseconds since the icon's animation started.
                        anim_time = (int)(TheSimulation::Get().GetTime() * 1000.0f) - mapIconData->GetAnimationFrame();
                    }
                    addToList = true;
                }
                break;

            case BE::eMapIconType_Photographer:
            case BE::eMapIconType_Best_Trick:
            case BE::eMapIconType_DeathRace:
            case BE::eMapIconType_Demo:
            case BE::eMapIconType_FollowMe:
            case BE::eMapIconType_Jam:
            case BE::eMapIconType_SKATE:
            case BE::eMapIconType_Pro_Challenge:
                if (isPinchPoint)
                {
                    anim_time = (int)(TheSimulation::Get().GetTime() * 1000.0f) - mapIconData->GetAnimationFrame();
                    addToList = true;
                }
                else if (Math::CompareDistance(mapIconPos, rw::math::vpu::Vector3(player_x, 0.0f, player_z), kFEMiniMapDistanceForDisappear) <= 0.0f)
                {
                    addToList = true;
                }
                break;

            case BE::eMapIconType_SKATE_FreePlay:
            case BE::eMapIconType_Pro_Sponsor:
            case BE::eMapIconType_Tutorial:
                if (isPinchPoint)
                {
                    anim_time = (int)(TheSimulation::Get().GetTime() * 1000.0f) - mapIconData->GetAnimationFrame();
                    addToList = true;
                }
                else if (Math::CompareDistance(mapIconPos, rw::math::vpu::Vector3(player_x, 0.0f, player_z), kFEMiniMapDistanceForDisappearGlobal) <= 0.0f)
                {
                    addToList = true;
                }
                break;

            case BE::eMapIconType_NorthMarker:
                addToList = true;
                break;

            case BE::eMapIconType_OnlineCompetitor01:
            case BE::eMapIconType_OnlineCompetitor02:
            case BE::eMapIconType_OnlineCompetitor03:
            case BE::eMapIconType_OnlineCompetitor04:
            case BE::eMapIconType_OnlineCompetitor05:
            case BE::eMapIconType_OnlineCompetitor06:
            case BE::eMapIconType_OnlineCompetitor07:
            case BE::eMapIconType_OnlineCompetitor08:
                addToList = true;
                break;

            default:
                if (Math::CompareDistance(mapIconPos, rw::math::vpu::Vector3(player_x, 0.0f, player_z), kFEMiniMapDistanceForDisappear) <= 0.0f)
                {
                    addToList = true;
                }
                break;
            }

            if (addToList)
            {
                mSimIcons.AddIcon(mapIconData->GetIconType(), rw::math::vpu::Vector2(mapIconPos.GetX(), mapIconPos.GetZ()), mapIconData->GetRotation(), mapIconData->GetScale(), anim_time, mapIconData->GetPathType(), mapIconData->GetIsPinchPoint());
            }
        }

        // The player's arrow: turned with the camera, unless the map itself rotates.
        rw::math::vpu::Vector3 heading = Sk8::Presentation::Get()->GetCameraPresentation().GetHeading();
        float rotation = kFEMiniMapRotate ? 0.0f : Math::Angle::GetHeading(rw::math::vpu::Vector3(heading.GetX(), heading.GetY(), -heading.GetZ())).Radians();
        float scale = 1.0f;

        mSimIcons.AddIcon(BE::eMapIconType_Player, rw::math::vpu::Vector2(player_x, player_z), rotation, scale, 0, 0, false);

        // Pop-ups over the security guards near the skater, while their zoom animation runs.
        mapBackEnd->ResetHUDIconIterator();
        while (mapBackEnd->notHUDEnd())
        {
            mapIconData = mapBackEnd->GetNextHUDIcon();
            rw::math::vpu::Vector3 mapIconPos = mapIconData->GetPosition();

            switch (mapIconData->GetIconType())
            {
            case BE::eMapIconType_SecurityGuard:
                {
                    int anim_time = (int)(TheSimulation::Get().GetTime() * 1000.0f) - mapIconData->GetAnimationFrame();

                    if (mapIconData->GetAnimationFrame() == 0 || anim_time / 1000.0f > kFEMiniMapPopupIconZoomDelay + kFEMiniMapPopupIconZoomLength)
                        break;

                    if (Math::CompareDistance(mapIconPos, rw::math::vpu::Vector3(player_x, 0.0f, player_z), kFEMiniMapDistanceForDisappearSecurity) <= 0.0f)
                    {
                        mSimIcons.AddIcon(BE::eMapIconType_Popup_SecurityGuard, rw::math::vpu::Vector2(mapIconPos.GetX(), mapIconPos.GetZ()), 0.0f, 1.0f, anim_time, mapIconData->GetPathType(), false);
                    }
                }
                break;
            }
        }
    }
    else
    {
        for (int i = 0; i < kNumDummyEvents; i++)
            mSimIcons.AddIcon(dummy_events[i].mType, dummy_events[i].mPos, dummy_events[i].mRot, 1.0f, dummy_events[i].mState, dummy_events[i].mPath, false);
    }

    WriteMiniMapIcons();
}

// f 0x82444E18
/**
  \brief Takes the latest icon list from the sim side and draws every icon in it; players and competitors use the
         player icon size, everything else the event icon size.
  \param dT        Frame time (unused).
  \param player_x  Skater's world x.
  \param player_z  Skater's world z.
  \param rotation  Rotation of the mini map, in radians.
  \param screen_x  Screen x of the mini map's centre.
  \param screen_y  Screen y of the mini map's centre.
  \param zoom      Mini map zoom.
  \param scale     Mini map scale.
*/
void FrontEndMiniMapIconManager::Render(unsigned int dT, float player_x, float player_z, float rotation, float screen_x, float screen_y, float zoom, float scale)
{
    ReadMiniMapIcons();

    for (int i = 0; i < NUM_MINIMAP_ICONS_TO_DISPLAY; i++)
    {
        if (mRenderIcons.GetMinimapIcon(i).IsValid())
        {
            const MiniMapIcon &icon_info = mRenderIcons.GetMinimapIcon(i);
            int icon_size = (icon_info.mType >= BE::eMapIconType_Player && icon_info.mType <= BE::eMapIconType_OnlineCompetitorEnd) ? kFEMiniMapPlayerIconSize : kFEMiniMapEventIconSize;

            RenderIconOnScreen(icon_info, player_x, player_z, icon_size, screen_x, screen_y, rotation, zoom, scale);
        }
    }
}

// f 0x82444EC8
/**
  \brief Copies the sim-side icon list to the hand-over copy, under the mutex.
*/
void FrontEndMiniMapIconManager::WriteMiniMapIcons()
{
    EA::Thread::AutoMutex mutex(mIconsMutex);
    rw::core::stdc::MemCopy(&mCopyIcons, &mSimIcons, sizeof(FrontEndMiniMapIcons));
}

// f 0x82444F30
/**
  \brief Copies the hand-over copy to the render-side icon list, under the mutex.
*/
void FrontEndMiniMapIconManager::ReadMiniMapIcons()
{
    EA::Thread::AutoMutex mutex(mIconsMutex);
    rw::core::stdc::MemCopy(&mRenderIcons, &mCopyIcons, sizeof(FrontEndMiniMapIcons));
}

// f 0x82444F98
/**
  \brief Draws one icon as a textured quad: placed by its offset from the skater (clamped to the outer ring),
         turned by its own rotation and the map's, tinted by type, with the pop-up zoom of security guard pop-ups
         and the pulse of animated (pinch point) icons.
  \param icon      The icon.
  \param player_x  Skater's world x.
  \param player_z  Skater's world z.
  \param dim       Icon size in pixels.
  \param screen_x  Screen x of the mini map's centre.
  \param screen_y  Screen y of the mini map's centre.
  \param rot       Rotation of the mini map, in radians.
  \param zoom      Mini map zoom.
  \param scale     Mini map scale.
*/
void FrontEndMiniMapIconManager::RenderIconOnScreen(const MiniMapIcon &icon, float player_x, float player_z, int dim, float screen_x, float screen_y, float rot, float zoom, float scale)
{
    tGameTextureAsset *asset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(icon.GetAssetID());

    if (asset == NULL)
        asset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(icon_asset_missing_icon);

    if (asset == NULL)
        return;

    rw::math::vpu::Vector4 verts[4];

    // The quad's corners around the icon's centre, turned by the icon's rotation.
    for (int i = 0; i < 4; i++)
    {
        // Corner i from the bits of 12 >> i: (0, 0), (1, 0), (1, 1), (0, 1).
        int c = 12 >> i;
        float ix = (float)((c & 2) >> 1);
        float iy = (float)(c & 1);

        float x = (float)dim * ix - (float)(dim / 2);
        float y = (float)dim * iy - (float)(dim / 2);

        verts[i].SetX(rw::math::vpu::Cos(icon.mRot) * x - rw::math::vpu::Sin(icon.mRot) * y);
        verts[i].SetY(rw::math::vpu::Sin(icon.mRot) * x + rw::math::vpu::Cos(icon.mRot) * y);
        verts[i].SetZ(0.5f);
        verts[i].SetW(1.0f);
    }

    // The icon's offset from the skater on screen; icons beyond the outer ring sit on it.
    float offset_x = icon.mPos.GetX() - player_x;
    float offset_y = icon.mPos.GetY() - player_z;

    float distance = rw::math::vpu::Sqrt(offset_x * offset_x + offset_y * offset_y);

    if (distance * zoom > kFEMiniMapOuterRingRadius)
    {
        offset_x = offset_x / distance * kFEMiniMapOuterRingRadius;
        offset_y = offset_y / distance * kFEMiniMapOuterRingRadius;
    }
    else
    {
        offset_x = offset_x * zoom;
        offset_y = offset_y * zoom;
    }

    xcore::tRGBA color = GetIconColorTreatment(icon, distance, zoom);

    float size_scale = 1.0f;

    switch (icon.mType)
    {
    case BE::eMapIconType_NextCheckpoint:
        color = xcore::tRGBA(0.75f, 0.75f, 0.75f, 1.0f) * color;
        break;

    case BE::eMapIconType_Checkpoint:
        color = xcore::tRGBA::kOrange * color;
        break;

    case BE::eMapIconType_CheckpointDone:
        color = xcore::tRGBA::kGreen * color;
        break;

    case BE::eMapIconType_Popup_SecurityGuard:
        {
            // mState is the milliseconds since the guard spotted the skater.
            if (icon.mState == 0)
                break;

            float anim_time = icon.mState / 1000.0f - kFEMiniMapPopupIconZoomDelay;

            if (anim_time < 0.0f)
            {
                // Before the zoom: big over the skater, fading in at the end of the delay.
                float anim_percent = 1.0f;

                if (-anim_time > kFEMiniMapPopupIconZoomDelay - kFEMiniMapPopupIconFadeInLength)
                    anim_percent = (rw::math::vpu::Sin((kFEMiniMapPopupIconZoomDelay + anim_time) / kFEMiniMapPopupIconFadeInLength * rw::math::fpu::PI - rw::math::fpu::HALF_PI) + 1.0f) / 2.0f;

                size_scale = kFEMiniMapPopupIconScale;
                offset_x = 0.0f;
                offset_y = 0.0f;
                color *= xcore::tRGBA(1.0f, 1.0f, 1.0f, anim_percent);
            }
            else if (anim_time <= kFEMiniMapPopupIconZoomLength)
            {
                // The zoom: shrinks from the pop-up scale and moves from the skater out to the guard (ease in/out).
                float anim_percent = (rw::math::vpu::Sin(anim_time / kFEMiniMapPopupIconZoomLength * rw::math::fpu::PI - rw::math::fpu::HALF_PI) + 1.0f) / 2.0f;

                size_scale = (kFEMiniMapPopupIconScale - 1.0f) * (1.0f - anim_percent) + 1.0f;
                offset_x = offset_x * anim_percent;
                offset_y = offset_y * anim_percent;
            }
        }
        break;

    default:
        // Animated icons (pinch points) pulse between 0.75 and 1.25 of their size, once a second.
        if (icon.mState > 0)
        {
            float anim_time = icon.mState / 1000.0f;

            size_scale = rw::math::vpu::Sin(anim_time * rw::math::fpu::PI);

            if (size_scale < 0.0f)
                size_scale = size_scale * -1.0f;

            size_scale = 0.75f + 0.5f * size_scale;
        }

        size_scale = size_scale * icon.mScale;
    }

    // Scale the corners, then place them at the offset turned by the map's rotation, around the map's centre.
    for (int i = 0; i < 4; i++)
    {
        float x = verts[i].GetX() * size_scale + rw::math::vpu::Cos(rot) * (offset_x * scale) - rw::math::vpu::Sin(rot) * (offset_y * scale) + screen_x;
        float y = verts[i].GetY() * size_scale + rw::math::vpu::Sin(rot) * (offset_x * scale) + rw::math::vpu::Cos(rot) * (offset_y * scale) + screen_y;

        verts[i].SetX(x);
        verts[i].SetY(y);
    }

    Sk8::Render::SimpleDraw::Draw_QuadListTextured(4, verts, STANDARD_UV, asset->mTexture, color);
}

// f 0x82445938
/**
  \brief An icon of the list.
  \param index  0 to NUM_MINIMAP_ICONS_TO_DISPLAY - 1.
  \return       The icon (free slots included).
*/
#line 605
const MiniMapIcon &FrontEndMiniMapIcons::GetMinimapIcon(int index) const
{
    XCORE_ASSERT(index >= 0 && index < NUM_MINIMAP_ICONS_TO_DISPLAY);
    return mIcons[index];
}

// f 0x82445950
/**
  \brief Puts an icon into the first free slot; prints a warning when the list is full.
  \param type        Icon type (Sk8::BE::eMapIconType).
  \param pos         Map position (world x, z).
  \param rot         Rotation, in radians.
  \param scale       Size factor.
  \param state       Animation time in milliseconds (0: not animated).
  \param path        Magazine or sponsor path of a challenge icon.
  \param pinchPoint  The icon is a pinch point.
  \return            false when the list was full.
*/
#line 612
bool FrontEndMiniMapIcons::AddIcon(unsigned int type, const rw::math::vpu::Vector2 &pos, float rot, float scale, int state, int path, bool pinchPoint)
{
    for (int i = 0; i < NUM_MINIMAP_ICONS_TO_DISPLAY; i++)
    {
        if (!mIcons[i].IsValid())
        {
            mIcons[i].mType = type;
            mIcons[i].mPos = pos;
            mIcons[i].mRot = rot;
            mIcons[i].mScale = scale;
            mIcons[i].mState = state;
            mIcons[i].mPath = path;
            mIcons[i].mPinchPoint = pinchPoint;
            return true;
        }
    }

    XCORE_PRINT("FE", "Warning: Minimap icon list is too small and needs to increase!\n");
    return false;
}

// f 0x824459C8
/**
  \brief Frees every slot.
*/
void FrontEndMiniMapIcons::Clear()
{
    for (int i = 0; i < NUM_MINIMAP_ICONS_TO_DISPLAY; i++)
        mIcons[i].Reset();
}

// f 0x824459F0
/**
  \brief The texture of the icon: by type, for challenges also by path (0 Skate Mag, 1 Thrasher, else the plain
         or sponsor icon).
  \return  The texture's asset ID; missingtexture for types without an icon.
*/
assman::cAssetID MiniMapIcon::GetAssetID() const
{
    switch (mType)
    {
    case BE::eMapIconType_Best_Trick:
        switch (mPath)
        {
        case 0:
            return icon_asset_chal_BestTrick_SkateMag;
        case 1:
            return icon_asset_chal_BestTrick_Thrasher;
        default:
            return icon_asset_chal_BestTrick_NoPath;
        }

    case BE::eMapIconType_DeathRace:
        return mPath == 0 ? icon_asset_chal_deathRace_SkateMag : icon_asset_chal_deathRace_Thrasher;

    case BE::eMapIconType_Demo:
        return mPath == 0 ? icon_asset_chal_demo_SkateMag : icon_asset_chal_demo_Thrasher;

    case BE::eMapIconType_FollowMe:
        switch (mPath)
        {
        case 0:
            return icon_asset_chal_followme_SkateMag;
        case 1:
            return icon_asset_chal_followme_Thrasher;
        default:
            return icon_asset_chal_followme_NoPath;
        }

    case BE::eMapIconType_Jam:
        switch (mPath)
        {
        case 0:
            return icon_asset_chal_jam_SkateMag;
        case 1:
            return icon_asset_chal_jam_Thrasher;
        default:
            return icon_asset_chal_jam_NoPath;
        }

    case BE::eMapIconType_Photographer:
        return mPath == 0 ? icon_asset_chal_photo_SkateMag : icon_asset_chal_photo_Thrasher;

    case BE::eMapIconType_Pro_Challenge:
        switch (mPath)
        {
        case 0:
            return icon_asset_chal_pro_SkateMag;
        case 1:
            return icon_asset_chal_pro_Thrasher;
        default:
            return icon_asset_chal_pro_sponsor;
        }

    case BE::eMapIconType_Pro_Sponsor:
        return icon_asset_chal_pro_sponsor;

    case BE::eMapIconType_SKATE:
        return mPath == 0 ? icon_asset_chal_skate_SkateMag : icon_asset_chal_skate_Thrasher;

    case BE::eMapIconType_SKATE_FreePlay:
        return icon_asset_chal_skate;

    case BE::eMapIconType_Tutorial:
        return mPath == 0 ? icon_asset_chal_tutorial_SkateMag : icon_asset_chal_tutorial_Thrasher;

    case BE::eMapIconType_SkateShopSmag:
        return icon_asset_shop_smag;

    case BE::eMapIconType_SkateShopThrasher:
        return icon_asset_shop_thrasher;

    case BE::eMapIconType_SkateShopAdidas:
        return icon_asset_shop_adidas;

    case BE::eMapIconType_TrainStation:
        return icon_asset_TrainStation;

    case BE::eMapIconType_Player:
        return icon_asset_Player;

    case BE::eMapIconType_Competitor:
        return icon_asset_Competitor;

    case BE::eMapIconType_OnlineCompetitor01:
    case BE::eMapIconType_OnlineCompetitor02:
    case BE::eMapIconType_OnlineCompetitor03:
    case BE::eMapIconType_OnlineCompetitor04:
    case BE::eMapIconType_OnlineCompetitor05:
    case BE::eMapIconType_OnlineCompetitor06:
    case BE::eMapIconType_OnlineCompetitor07:
    case BE::eMapIconType_OnlineCompetitor08:
        // Binary bug, kept: there are 8 online competitor types but 6 textures; 07 and 08 read past the array.
        return icon_asset_OnlineCompetitor[mType - BE::eMapIconType_OnlineCompetitorBegin];

    case BE::eMapIconType_FollowLeader:
        return icon_asset_FollowLeader;

    case BE::eMapIconType_OwnTheSpot:
    case BE::eMapIconType_OwnTheSpotFound:
        return icon_asset_chal_ownthespotfound;

    case BE::eMapIconType_OwnTheSpotCompleted:
        return icon_asset_chal_ownthespotowned;

    case BE::eMapIconType_SecurityGuard:
        return icon_asset_chal_security;

    case BE::eMapIconType_NextCheckpoint:
    case BE::eMapIconType_Checkpoint:
    case BE::eMapIconType_CheckpointDone:
        return icon_asset_raceGate;

    case BE::eMapIconType_Waypoint:
        return icon_asset_waypoint;

    case BE::eMapIconType_NorthMarker:
        return icon_asset_northmarker;

    case BE::eMapIconType_SessionMarker:
        return icon_asset_sessionmarker;

    case BE::eMapIconType_PlanBTeleporter:
        return icon_asset_PlanB_Teleporter;

    case BE::eMapIconType_XGamesTeleporter:
        return icon_asset_XGames_Teleporter;

    case BE::eMapIconType_MegaCompoundTeleporter:
        return icon_asset_MegaCompound_Teleporter;

    default:
        return icon_asset_missing_icon;
    }
}

} // namespace FE
} // namespace Sk8
