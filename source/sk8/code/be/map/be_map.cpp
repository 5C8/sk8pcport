// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::MapBackend: the map screen back end (map state, district extents, world/map coordinate
/// conversion, the challenge icon list and the popups and icon names of the map).

#include "be_map.h"

#include "be/be_eastereggs.h"
#include "be/be_game.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/scrapbook/bestate_mapscreen.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_missionobjectives.h"
#include "challenge/locationmanager.h"
#include "challenge/progressiondata.h"
#include "challenge/progressionmanager.h"
#include "challenge/stategraph/activity.h"
#include "entity/actor.h"
#include "rw/math/vpu/detail/matrix44affine_type_inline.h"
#include "scaffold/attrib/attribsysutils.h"
#include "sim/sim.h"
#include "util/WorldPainter/layerman.h"

/// District rectangles of the map in world x/z: min x, min z, max x, max z (the financial district is two
/// rectangles).
static const float DISTFinancial1_Extents[4] = { -640.0f, 0.0f, 768.0f, 1408.0f };
static const float DISTFinancial2_Extents[4] = { -128.0f, 0.0f, 768.0f, 1152.0f };
static const float DISTOldTown_Extents[4] = { 0.0f, -128.0f, 1792.0f, 1408.0f };
static const float DISTOutskirts_Extents[4] = { -1152.0f, -1408.0f, 1408.0f, 1024.0f };
static const float DISTUrbanRes_Extents[4] = { -128.0f, -1152.0f, 896.0f, 0.0f };
static const float DISTSuburbs_Extents[4] = { -200.0f, 0.0f, 800.0f, 1150.0f };
/// Map units per world unit.
static const float kWorldMapRatio = 0.270000011f;

/// Attribute class key of the challenges class (Attrib::Gen::challenges::ClassKey(); the binary uses the
/// constant, not the call).
#define MAP_CHALLENGES_CLASS_KEY 0x8876E0B556740E36ull
/// Icon id of the waypoint marker the player sets on the map.
#define MAP_WAYPOINT_ICON_ID 0xFF00FF01

/// WorldPainter district keys (Attrib::StringToKey of the palette names; same values as NetUtil.cpp).
static const unsigned __int64 kMapDistrictFinancial = 0xAED1D446015163DAull;     // "district_financial"
static const unsigned __int64 kMapDistrictUrbanRes = 0x4909317811E08CC5ull;      // "district_urbanres"
static const unsigned __int64 kMapDistrictOldTown = 0x2F0EF20009AD80ADull;       // "district_oldtown"
static const unsigned __int64 kMapDistrictSuburbs = 0x74A358CA39273F27ull;       // "district_suburbs"
static const unsigned __int64 kMapDistrictXGames = 0xFD6A3E6BFCFEFA6Aull;        // "district_xgames"
static const unsigned __int64 kMapDistrictPlanB = 0x4923413B578BD562ull;         // "district_planb"

namespace Sk8 {
namespace BE {

const float World_Extents[4] = { -1408.0f, -2688.0f, 1792.0f, 1408.0f };
/// Extents of the city map (minimum and maximum of the two horizontal coordinates). External const in the
/// binary (no header declares it, no code reads it); its .rdata follows World_Extents (game337, from be_lib.cpp).
extern const float Map_Extents[4] = { -454.0f, -555.0f, 410.0f, 516.299988f };
sUnlockableLocationTemplates gUnlockableLocationTemplates[7] =
{
    { eUnlockableLocations_ah_u4_diypark01, eMapDistrict_OldTown, "ah_u4_diypark01" },
    { eUnlockableLocations_he_a4_planbwarehouse01, eMapDistrict_OldTown, "he_a4_planbwarehouse01" },
    { eUnlockableLocations_he_p3_mansionpool01, eMapDistrict_Suburbs, "he_p3_mansionpool01" },
    { eUnlockableLocations_fp_pe_stadiumfences01, eMapDistrict_Financial, "fp_pe_stadiumfences01" },
    { eUnlockableLocations_fp_pe_megacompound01, eMapDistrict_Suburbs, "fp_pe_megacompound01" },
    { eUnlockableLocations_ah_p5_matrixelevator01, eMapDistrict_Financial, "ah_p5_matrixelevator01" },
    { eUnlockableLocations_he_p5_artgallery01, eMapDistrict_UrbanResidential, "he_p5_artgallery01" }
};
bool MapBackend::mMarkerPlaced;
int MapBackend::mNumMapIconTracked;
const MapIconData *MapBackend::mHilightedIcon = NULL;
#line 30
const rw::math::vpu::Vector2 kOriginPosOnMap(-73.84f, 136.16f);
#line 46
MapBackend::MapStateInformation MapBackend::mMapState;
rw::math::vpu::Vector2 MapBackend::mMarkerPosition;


MapIconData MapBackend::mMapIconList[200];
eastl::vector<MapIconData *,eastl::allocator> MapBackend::mBadIconList;
eastl::vector<unsigned __int64,eastl::allocator> MapBackend::mChallengeIds;

#line 56
// 0x83868530
eMapDistrict MapBackend::GetHighlightedDistrict()
{
    if (mMapState.mHighlight >= eMapDistrict_MAX)
        return eMapDistrict_Financial;
    else
        return mMapState.mHighlight;
}


// 0x83868560
void MapBackend::SetHighlightedDistrict(eMapDistrict dist)
{
    if (dist < eMapDistrict_MAX)
    {
        mMapState.mHighlight = dist;
    }
}


// 0x83868588
eMapScreenState MapBackend::GetScreenState()
{
    return mMapState.mScreenState;
}


// 0x83868598
void MapBackend::SetScreenState(eMapScreenState scrState)
{

    if (scrState < eMapScreenState_Max)
    {
        XCORE_PRINT("FE", "[ HUDState:Mapscreen ] SetScreen State to %d \n", scrState);
        mMapState.mScreenState = scrState;
    }
}



// 0x83868618
void MapBackend::SetCursorPosition(MapBackend::FrontEndPosition pos)
{
    mMapState.mCursorPosition = pos;
    XCORE_PRINT("FE", "[ HUDState:Mapscreen ] Cursor position is set to %f, %f \n", mMapState.mCursorPosition.x, mMapState.mCursorPosition.y);
}



// 0x838686C8
MapBackend::FrontEndPosition MapBackend::GetCursorPosition()
{
    return mMapState.mCursorPosition;
}


/// Places the map marker and moves the waypoint icon to its world position.
// 0x838686D8
void MapBackend::SetMarkerPosition(rw::math::vpu::Vector2 &pos)
{



    mMarkerPosition = pos;
    mMarkerPlaced = true;

    rw::math::vpu::Vector3 worldPos = MapCoordToWorldCoord(pos);

    MapBackEndManager *mapBackEnd = static_cast<MapBackEndManager *>(BackEndManager::GetInterface(BE_MODULE_MAP));
    mapBackEnd->UpdateGenericIcon(MAP_WAYPOINT_ICON_ID, eMapIconType_Waypoint, worldPos, 0.0f, 1.0f);
}



// 0x83868790
rw::math::vpu::Vector2 MapBackend::GetMarkerPosition()
{
    return mMarkerPosition;
}


// 0x838687C8
void MapBackend::SetMarkerPlaced(bool flag)
{
    mMarkerPlaced = flag;
}


// 0x838687E0
bool MapBackend::GetMarkerPlaced()
{
    return mMarkerPlaced;
}




/// \return A fixed placeholder position (60, 0, 700).
// 0x838687F0
rw::math::vpu::Vector3 MapBackend::GetMarkerWorldPosition()
{
    return rw::math::vpu::Vector3(60.0f, 0.0f, 700.0f);
}


// 0x83868840
rw::math::vpu::Vector3 MapBackend::GetWorldMinExtent()
{

    rw::math::vpu::Vector3 minExtent;
    minExtent.SetX(World_Extents[0]);
    minExtent.SetY(World_Extents[1]);

    return minExtent;
}


// 0x838688A0
rw::math::vpu::Vector3 MapBackend::GetWorldMaxExtent()
{

    rw::math::vpu::Vector3 maxExtent;
    maxExtent.SetX(World_Extents[2]);
    maxExtent.SetY(World_Extents[3]);

    return maxExtent;
}

/// \return The minimum corner of a district's rectangle (x and, in y, the world z).
// 0x83868900
rw::math::vpu::Vector3 MapBackend::GetDistrictMinExtent(eMapDistrict districtID)
{
    rw::math::vpu::Vector3 minExtent;

    switch (districtID)
    {
        case eMapDistrict_Financial:
            // The financial district is the union of two rectangles.
            minExtent.SetY(DISTFinancial1_Extents[1]);
            minExtent.SetX(DISTFinancial1_Extents[0]);

            if (DISTFinancial1_Extents[0] > DISTFinancial2_Extents[0])
            {
                minExtent.SetX(DISTFinancial2_Extents[0]);
            }
            if (DISTFinancial1_Extents[1] > DISTFinancial2_Extents[1])
            {
                minExtent.SetY(DISTFinancial2_Extents[1]);
            }
            break;
        case eMapDistrict_OldTown:
            minExtent.SetX(DISTOldTown_Extents[0]);
            minExtent.SetY(DISTOldTown_Extents[1]);
            break;
        case eMapDistrict_UrbanResidential:
            minExtent.SetX(DISTUrbanRes_Extents[0]);
            minExtent.SetY(DISTUrbanRes_Extents[1]);
            break;
        case eMapDistrict_Suburbs:
            minExtent.SetX(DISTSuburbs_Extents[0]);
            minExtent.SetY(DISTSuburbs_Extents[1]);
            break;
        case eMapDistrict_Industry:
            minExtent.SetX(DISTOutskirts_Extents[0]); // industry uses the outskirts rectangle
            minExtent.SetY(DISTOutskirts_Extents[1]);
            break;
        default:
            XCORE_ASSERT_MSG(false, "requested invalid district for extents");
    }

    return minExtent;
}

/// \return The maximum corner of a district's rectangle (x and, in y, the world z).
// 0x83868AF0
rw::math::vpu::Vector3 MapBackend::GetDistrictMaxExtent(eMapDistrict districtID)
{
    rw::math::vpu::Vector3 maxExtent;

    switch (districtID)
    {
        case eMapDistrict_Financial:

            maxExtent.SetY(DISTFinancial1_Extents[3]);
            maxExtent.SetX(DISTFinancial1_Extents[2]);

            if (DISTFinancial1_Extents[2] < DISTFinancial2_Extents[2])
            {
                maxExtent.SetX(DISTFinancial2_Extents[2]);
            }
            if (DISTFinancial1_Extents[3] < DISTFinancial2_Extents[3])
            {
                maxExtent.SetY(DISTFinancial2_Extents[3]);
            }
            break;
        case eMapDistrict_OldTown:
            maxExtent.SetX(DISTOldTown_Extents[2]);
            maxExtent.SetY(DISTOldTown_Extents[3]);
            break;
        case eMapDistrict_UrbanResidential:
            maxExtent.SetX(DISTUrbanRes_Extents[2]);
            maxExtent.SetY(DISTUrbanRes_Extents[3]);
            break;
        case eMapDistrict_Suburbs:
            maxExtent.SetX(DISTSuburbs_Extents[2]);
            maxExtent.SetY(DISTSuburbs_Extents[3]);
            break;
        case eMapDistrict_Industry:
            maxExtent.SetX(DISTOutskirts_Extents[2]);
            maxExtent.SetY(DISTOutskirts_Extents[3]);
            break;
        default:
            XCORE_ASSERT_MSG(false, "requested invalid district for extents");
    }

    return maxExtent;
}











/// Converts a world position to map coordinates (world x and z, scaled, from the map origin).
// 0x83868CE0
rw::math::vpu::Vector2 MapBackend::WorldCoordToMapCoord(const rw::math::vpu::Vector3 &worldCoord)
{

    rw::math::vpu::Vector2 mapCoord(0.0f, 0.0f);



    mapCoord.SetX(worldCoord.GetX() * kWorldMapRatio + kOriginPosOnMap.GetX());
    mapCoord.SetY(worldCoord.GetZ() * kWorldMapRatio + kOriginPosOnMap.GetY());

    return mapCoord;
}


/// Converts map coordinates back to a world position on the ground plane (y = 0).
// 0x83868E10
rw::math::vpu::Vector3 MapBackend::MapCoordToWorldCoord(const rw::math::vpu::Vector2 &mapCoord)
{

    rw::math::vpu::Vector3 worldCoord(0.0f, 0.0f, 0.0f);

    worldCoord.SetX((mapCoord.GetX() - kOriginPosOnMap.GetX()) / kWorldMapRatio);
    worldCoord.SetZ((mapCoord.GetY() - kOriginPosOnMap.GetY()) / kWorldMapRatio);
    worldCoord.SetY(0.0f);

    return worldCoord;
}

// 0x83868F60
void MapBackend::LoadMapIcons()
{
    mNumMapIconTracked = 0;


    UnlockablesBackEnd *unlockBackEnd = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(BE_MODULE_UNLOCKABLES));

    eastl::vector<cImportedChallengeWrapper *> allChallenges;



    eastl::vector<unsigned __int64> trainStationKeys;
    AttribSysUtils::GetLeafCollections(MAP_CHALLENGES_CLASS_KEY, Attrib::StringToKey("train_stations"), trainStationKeys);

    XCORE_PRINT("FE", "TRAIN STATIONS\n");
    for (eastl::vector<unsigned __int64>::iterator iter = trainStationKeys.begin(); iter != trainStationKeys.end(); ++iter)
    {
        unsigned __int64 key = *iter;
        Attrib::Gen::challenges activity(key, 0);

        MapIconData *data = &mMapIconList[mNumMapIconTracked];
        data->ResetIconData();
        data->SetChallengeID(key);
        data->SetPathType(eMapProgCategory_MAX);
        data->SetIconType(&activity);
        data->SetIsPinchPoint(SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengePinchPoint(key));

        const char *locationName = GetMapIconLocationName(activity);
        if (locationName)
        {
            const rw::math::vpu::Matrix44Affine &rMatrix = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetLocationManager().GetStreamerLocation(locationName);
            data->SetPosition(rMatrix.GetW());
        }

        PrintChallengeInfo(activity, *data);
        mNumMapIconTracked++;
    }

    GameBackEnd *gameBackEnd = static_cast<GameBackEnd *>(BackEndManager::GetInterface(BE_MODULE_GAME));
    if (gameBackEnd->GetGameMode() == CommonBackEnd::GM_SinglePlayer) // skate shops are only on the single player map
    {


        eastl::vector<unsigned __int64> skateShopKeys;
        AttribSysUtils::GetLeafCollections(MAP_CHALLENGES_CLASS_KEY, Attrib::StringToKey("skate_shops"), skateShopKeys);
        XCORE_PRINT("FE", "SKATE SHOPS\n");
        for (eastl::vector<unsigned __int64>::iterator iter = skateShopKeys.begin(); iter != skateShopKeys.end(); ++iter)
        {
            unsigned __int64 key = *iter;
            Attrib::Gen::challenges activity(key, 0);

            bool isShopAvailable = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsShopAvailable(&activity);
            if (isShopAvailable)
            {
                MapIconData *data = &mMapIconList[mNumMapIconTracked];
                data->ResetIconData();
                data->SetChallengeID(key);
                data->SetPathType(eMapProgCategory_MAX);
                data->SetIconType(&activity);
                data->SetIsPinchPoint(SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengePinchPoint(key));

                const char *locationName = GetMapIconLocationName(activity);
                if (locationName)
                {
                    const rw::math::vpu::Matrix44Affine &rMatrix = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetLocationManager().GetStreamerLocation(locationName);
                    data->SetPosition(rMatrix.GetW());
                }

                PrintChallengeInfo(activity, *data);
                mNumMapIconTracked++;
            }
        }
    }


    allChallenges.clear();
    SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetOpenChallenges(eMapProgCategory_Hero, &allChallenges);
    XCORE_PRINT("FE", "HERO CHALLENGES\n");
    for (eastl::vector<cImportedChallengeWrapper *>::iterator iter = allChallenges.begin(); iter != allChallenges.end(); ++iter)
    {
        MapIconData *data = &mMapIconList[mNumMapIconTracked];
        data->ResetIconData();
        data->SetChallengeID((*iter)->mKey);
        data->SetPathType(eMapProgCategory_Hero);
        data->SetIsPinchPoint(SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengePinchPoint((*iter)->mKey));

        Attrib::Gen::challenges activity(data->GetChallengeID(), 0);
        data->SetIconType(&activity);

        const char *locationName = GetMapIconLocationName(activity);
        if (locationName)
        {
            const rw::math::vpu::Matrix44Affine &rMatrix = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetLocationManager().GetStreamerLocation(locationName);
            data->SetPosition(rMatrix.GetW());
        }

        PrintChallengeInfo(activity, *data);

        mNumMapIconTracked++;
    }


    allChallenges.clear();
    SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetOpenChallenges(eMapProgCategory_AntiHero, &allChallenges);

    XCORE_PRINT("FE", "ANTI-HERO CHALLENGES\n");
    for (eastl::vector<cImportedChallengeWrapper *>::iterator iter = allChallenges.begin(); iter != allChallenges.end(); ++iter)
    {
        MapIconData *data = &mMapIconList[mNumMapIconTracked];
        data->ResetIconData();
        data->SetChallengeID((*iter)->mKey);
        data->SetPathType(eMapProgCategory_AntiHero);
        data->SetIsPinchPoint(SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengePinchPoint((*iter)->mKey));

        Attrib::Gen::challenges activity(data->GetChallengeID(), 0);
        data->SetIconType(&activity);

        const char *locationName = GetMapIconLocationName(activity);
        if (locationName)
        {
            const rw::math::vpu::Matrix44Affine &rMatrix = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetLocationManager().GetStreamerLocation(locationName);
            data->SetPosition(rMatrix.GetW());
        }

        PrintChallengeInfo(activity, *data);

        mNumMapIconTracked++;
    }


    allChallenges.clear();
    SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetOpenChallenges(eMapProgCategory_Tutorial, &allChallenges);

    XCORE_PRINT("FE", "TUTORIAL CHALLENGES\n");
    for (eastl::vector<cImportedChallengeWrapper *>::iterator iter = allChallenges.begin(); iter != allChallenges.end(); ++iter)
    {
        MapIconData *data = &mMapIconList[mNumMapIconTracked];
        data->ResetIconData();
        data->SetChallengeID((*iter)->mKey);
        data->SetPathType(eMapProgCategory_MAX);
        data->SetIsPinchPoint(SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengePinchPoint((*iter)->mKey));

        Attrib::Gen::challenges activity(data->GetChallengeID(), 0);
        data->SetIconType(&activity);

        const char *locationName = GetMapIconLocationName(activity);
        if (locationName)
        {
            const rw::math::vpu::Matrix44Affine &rMatrix = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetLocationManager().GetStreamerLocation(locationName);
            data->SetPosition(rMatrix.GetW());
        }

        PrintChallengeInfo(activity, *data);

        mNumMapIconTracked++;
    }


    allChallenges.clear();
    SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetOpenChallenges(eMapProgCategory_OwnTheSpot, &allChallenges);

    XCORE_PRINT("FE", "OWN THE SPOT CHALLENGES\n");
    int spotIndex = -1;
    for (eastl::vector<cImportedChallengeWrapper *>::iterator iter = allChallenges.begin(); iter != allChallenges.end(); ++iter)
    {
        spotIndex++;

        Attrib::Gen::challenges activity((*iter)->mKey, 0);
        if (activity.ChallengeType() == Challenge::eChallengeTypes_OwnTheSpot &&
            // Only spots the player has unlocked go on the map.
            unlockBackEnd->IsUnlocked(UnlockablesBackEnd::eUNLOCK_OWN_THE_SPOT, UnlockablesBackEnd::GetStringHash(activity.Name())))
        {
            MapIconData *data = &mMapIconList[mNumMapIconTracked];
            data->ResetIconData();
            data->SetChallengeID((*iter)->mKey);
            data->SetPathType(eMapProgCategory_MAX);
            data->SetIconType(&activity);
            data->SetSpotIndex(spotIndex);
            if (SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetSpotStatus((*iter)->mKey) == eSpotStatus_Owned)
            {
                data->SetIconType(eMapIconType_OwnTheSpotCompleted);
            }

            data->SetIsPinchPoint(SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengePinchPoint((*iter)->mKey));

            const char *locationName = GetMapIconLocationName(activity);
            if (locationName)
            {
                const rw::math::vpu::Matrix44Affine &rMatrix = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetLocationManager().GetStreamerLocation(locationName);
                data->SetPosition(rMatrix.GetW());
            }

            PrintChallengeInfo(activity, *data);

            mNumMapIconTracked++;
        }
    }


    allChallenges.clear();
    SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetOpenChallenges(eMapProgCategory_Pro, &allChallenges);


    XCORE_PRINT("FE", "PRO CHALLENGES\n");
    for (eastl::vector<cImportedChallengeWrapper *>::iterator iter = allChallenges.begin(); iter != allChallenges.end(); ++iter)
    {
        Attrib::Gen::challenges activity((*iter)->mKey, 0);


        if (activity.ChallengeType() == Challenge::eChallengeTypes_Pro || activity.ChallengeType() == Challenge::eChallengeTypes_Follow || activity.ChallengeType() == Challenge::eChallengeTypes_SKATE)
        {
            MapIconData *data = &mMapIconList[mNumMapIconTracked];
            data->ResetIconData();
            data->SetChallengeID((*iter)->mKey);
            data->SetPathType(eMapProgCategory_MAX);
            data->SetIconType(&activity);

            // Pro challenges count as pinch points while the pro pool is open.
            data->SetIsPinchPoint(SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsProPoolOpen());

            const char *locationName = GetMapIconLocationName(activity);
            if (locationName)
            {
                const rw::math::vpu::Matrix44Affine &rMatrix = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetLocationManager().GetStreamerLocation(locationName);
                data->SetPosition(rMatrix.GetW());
            }

            PrintChallengeInfo(activity, *data);

            mNumMapIconTracked++;
        }
    }


    allChallenges.clear();
    SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetOpenChallenges(eMapProgCategory_XGames, &allChallenges);

    XCORE_PRINT("FE", "XGAMES CHALLENGES\n");
    for (eastl::vector<cImportedChallengeWrapper *>::iterator iter = allChallenges.begin(); iter != allChallenges.end(); ++iter)
    {
        Attrib::Gen::challenges activity((*iter)->mKey, 0);


        if (activity.ChallengeType() == Challenge::eChallengeTypes_MegaRamp || activity.ChallengeType() == Challenge::eChallengeTypes_StreetSkating || activity.ChallengeType() == Challenge::eChallengeTypes_Jam)
        {
            MapIconData *data = &mMapIconList[mNumMapIconTracked];
            data->ResetIconData();
            data->SetChallengeID((*iter)->mKey);
            data->SetPathType(eMapProgCategory_MAX);
            data->SetIconType(&activity);
            data->SetIsPinchPoint(SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengePinchPoint((*iter)->mKey));

            const char *locationName = GetMapIconLocationName(activity);
            if (locationName)
            {
                const rw::math::vpu::Matrix44Affine &rMatrix = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetLocationManager().GetStreamerLocation(locationName);
                data->SetPosition(rMatrix.GetW());
            }

            PrintChallengeInfo(activity, *data);

            mNumMapIconTracked++;
        }
    }
}
// 0x83869E50
void MapBackend::QueryChallengesFromProgression(eMapProgCategory path)
{
    XCORE_ASSERT(path < eMapProgCategory_MAX);


    eastl::vector<cImportedChallengeWrapper *> allChallenges;
    SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetOpenChallenges(path, &allChallenges);

    for (eastl::vector<cImportedChallengeWrapper *>::iterator iter = allChallenges.begin(); iter != allChallenges.end(); ++iter)
    {
        MapIconData *data = &mMapIconList[mNumMapIconTracked];
        data->ResetIconData();
        data->SetChallengeID((*iter)->mKey);
        data->SetPathType(path);

        Attrib::Gen::challenges activity(data->GetChallengeID(), 0);
        data->SetIconType(&activity);

        const char *locationName = GetMapIconLocationName(activity);
        if (locationName)
        {
            const rw::math::vpu::Matrix44Affine &rMatrix = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetLocationManager().GetStreamerLocation(locationName);
            data->SetPosition(rMatrix.GetW());
        }

        PrintChallengeInfo(activity, *data);

        mNumMapIconTracked++;
    }
}
// 0x8386A018
void MapBackend::PrintChallengeInfo(const Attrib::Gen::challenges &activity, const MapIconData &data)
{
    XCORE_PRINT("FE", "=======================================\n");
    XCORE_PRINT("FE", "Challenge ID %ul\n", data.GetChallengeID());

    if (activity.Name())
        XCORE_PRINT("FE", "Challenge name %s\n", activity.Name());
    else
        XCORE_PRINT("FE", "Challenge name %s\n", "NULL");
    XCORE_PRINT("FE", "Challenge Title %s\n", activity.Title());
    XCORE_PRINT("FE", "Challenge icon type %d\n", data.GetIconType());
    XCORE_PRINT("FE", "Challenge pos is (%f, %f, %f)\n", data.GetPosition().GetX().GetFloat(), data.GetPosition().GetY().GetFloat(), data.GetPosition().GetZ().GetFloat());
}



/// Fills the list with the details of every map icon the front-end iterator returns (minimap-only icons
/// excluded).
// 0x8386A290
void MapBackend::GetFEIconDetails(eastl::vector<MapBackend::sChallengeIconDetail,eastl::allocator> &details)
{
    MapBackEndManager *mapBackEnd = static_cast<MapBackEndManager *>(BackEndManager::GetInterface(BE_MODULE_MAP));
    mapBackEnd->ResetFEIconIterator();

    while (mapBackEnd->notFEEnd())
    {
        const MapIconData *mapIconData = mapBackEnd->GetNextFEIcon();
        if (!mapIconData->GetIsMiniMapOnly())
        {
            sChallengeIconDetail tempDetail = CreateIconDetail(*mapIconData);
            const sChallengeIconDetail &iconDetail = tempDetail;
            details.push_back(iconDetail);
        }
    }
}





/// Fills the list with the challenge icons of one progression path (shops, train stations, films, spots,
/// tutorials and sponsors excluded); icons still at the origin are collected in mBadIconList and printed.
// 0x8386A328
void MapBackend::GetChallengeIconDetailsByProgression(eMapProgCategory prog, eastl::vector<MapBackend::sChallengeIconDetail,eastl::allocator> &details)
{
    mBadIconList.clear();

    for (int i = 0; i < mNumMapIconTracked; ++i)
    {
        MapIconData *mapIconData = &mMapIconList[i];

        XCORE_ASSERT(mapIconData != 0);










        if (mapIconData->GetPathType() == prog && mapIconData->GetIconType() != eMapIconType_SkateShopAdidas && mapIconData->GetIconType() != eMapIconType_TrainStation && mapIconData->GetIconType() != eMapIconType_Film && mapIconData->GetIconType() != eMapIconType_OwnTheSpot && mapIconData->GetIconType() != eMapIconType_OwnTheSpotCompleted && mapIconData->GetIconType() != eMapIconType_Tutorial && mapIconData->GetIconType() != eMapIconType_Pro_Sponsor && mapIconData->GetIconType() != eMapIconType_SKATE_FreePlay)
        {
            // An icon still at the origin never got a location.


            if (mapIconData->GetPosition().GetX() == 0.0f && mapIconData->GetPosition().GetY() == 0.0f && mapIconData->GetPosition().GetZ() == 0.0f)
            {
                mBadIconList.push_back(mapIconData);
                Attrib::Gen::challenges activity(mapIconData->GetChallengeID(), 0);
            }
            else
            {
                sChallengeIconDetail tempDetail = CreateIconDetail(*mapIconData);
                tempDetail.mChallengeIndex = i;
                details.push_back(tempDetail);
            }
        }
    }

    XCORE_PRINT("FE", "BAD CHALLENGE ICONS\n");
    for (unsigned int i = 0; i < mBadIconList.size(); ++i)
    {
        Attrib::Gen::challenges activity(mBadIconList[i]->GetChallengeID(), 0);
        PrintChallengeInfo(activity, *mBadIconList[i]);
    }
}



/// Fills the list with the legend icons (shops, train stations, tutorials, spots, pro, follow, S.K.A.T.E.,
/// best trick, jam and X Games icons off the hero and anti-hero paths); icons at the origin are printed.
// 0x8386A660
void MapBackend::GetLegendIconDetails(eastl::vector<MapBackend::sChallengeIconDetail,eastl::allocator> &details)
{
    mBadIconList.clear();

    for (int i = 0; i < mNumMapIconTracked; ++i)
    {
        MapIconData *mapIconData = &mMapIconList[i];
        XCORE_ASSERT(mapIconData != 0);














        if (mapIconData->GetPathType() != eMapProgCategory_Hero && mapIconData->GetPathType() != eMapProgCategory_AntiHero && (mapIconData->GetIconType() == eMapIconType_SkateShopSmag || mapIconData->GetIconType() == eMapIconType_SkateShopThrasher || mapIconData->GetIconType() == eMapIconType_SkateShopAdidas || mapIconData->GetIconType() == eMapIconType_TrainStation || mapIconData->GetIconType() == eMapIconType_Tutorial || mapIconData->GetIconType() == eMapIconType_OwnTheSpot || mapIconData->GetIconType() == eMapIconType_OwnTheSpotCompleted || mapIconData->GetIconType() == eMapIconType_Pro_Sponsor || mapIconData->GetIconType() == eMapIconType_Pro_Challenge || mapIconData->GetIconType() == eMapIconType_FollowMe || mapIconData->GetIconType() == eMapIconType_SKATE_FreePlay || mapIconData->GetIconType() == eMapIconType_Best_Trick || mapIconData->GetIconType() == eMapIconType_Jam || mapIconData->GetIconType() == eMapIconType_XGames))
        {



            if (mapIconData->GetPosition().GetX() == 0.0f && mapIconData->GetPosition().GetY() == 0.0f && mapIconData->GetPosition().GetZ() == 0.0f)
            {
                mBadIconList.push_back(mapIconData);
                Attrib::Gen::challenges activity(mapIconData->GetChallengeID(), 0);
            }
            else
            {
                sChallengeIconDetail tempDetail = CreateIconDetail(*mapIconData);
                tempDetail.mChallengeIndex = i;
                details.push_back(tempDetail);
            }


        }
    }
    XCORE_PRINT("FE", "BAD LEGEND ICONS\n");
    for (unsigned int i = 0; i < mBadIconList.size(); ++i)
    {
        Attrib::Gen::challenges activity(mBadIconList[i]->GetChallengeID(), 0);
        PrintChallengeInfo(activity, *mBadIconList[i]);
    }
}

/// Builds the front-end detail of a map icon: challenge type, name string id, path, completed and
/// pinch-point flags, map position and world x/z.
// 0x8386AA00
MapBackend::sChallengeIconDetail MapBackend::CreateIconDetail(const MapIconData &mapIconData)
{
    MapBackEndManager *mapBackEnd = static_cast<MapBackEndManager *>(BackEndManager::GetInterface(BE_MODULE_MAP));
    sChallengeIconDetail iconDetail;

    iconDetail.mIconType = mapIconData.GetIconType();
    iconDetail.mType = mapBackEnd->GetChallengeType(iconDetail.mIconType);


    switch (iconDetail.mIconType)
    {
        case eMapIconType_TrainStation:
            iconDetail.mName = "ID_MAP_TRAIN_STATION";
            break;
        case eMapIconType_SkateShopSmag:
            iconDetail.mName = "ID_MAP_SKATE_SHOP";
            break;
        case eMapIconType_SkateShopThrasher:
            iconDetail.mName = "ID_MAP_PUNK_SHOP";
            break;
        case eMapIconType_SkateShopAdidas:
            iconDetail.mName = "ID_MAP_ADIDAS_SHOP";
            break;
        case eMapIconType_Tutorial:
            iconDetail.mName = "ID_MAP_TUTORIAL";
            break;
        case eMapIconType_OwnTheSpot:
            iconDetail.mName = "ID_MAP_OWN_THE_SPOT";
            break;
        case eMapIconType_OwnTheSpotCompleted:
            iconDetail.mName = "ID_MAP_PRO_SPOT_OWNED";
            break;
        case eMapIconType_Pro_Challenge:
        case eMapIconType_Pro_Sponsor:
            iconDetail.mName = "ID_MAP_PRO_CHALLENGE";
            break;
        case eMapIconType_SKATE_FreePlay:
            iconDetail.mName = "ID_MAP_PRO_SKATE";
            break;
        case eMapIconType_FollowMe:
            iconDetail.mName = "ID_MISSION_TEMPLATE_FOLLOW_TITLE";
            break;
        case eMapIconType_XGames:
            iconDetail.mName = "ID_LOCATION_X_GAMES";
            break;
        case eMapIconType_Jam:
            iconDetail.mName = "ID_MISSION_TEMPLATE_JAM_TITLE";
            break;
        default:
            iconDetail.mName = "DEFAULT";
    }

    iconDetail.mProgession = mapIconData.GetPathType();
    iconDetail.mbCompleted = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengeCompleted(mapIconData.GetChallengeID());
    iconDetail.mbPinchPoint = mapIconData.GetIsPinchPoint();

    rw::math::vpu::Vector2 pos = WorldCoordToMapCoord(mapIconData.GetPosition());
    iconDetail.mPosition.SetX(pos.GetX());
    iconDetail.mPosition.SetY(pos.GetY());

    iconDetail.locationInWorld.SetX(mapIconData.GetPosition().GetX());
    iconDetail.locationInWorld.SetY(mapIconData.GetPosition().GetZ());

    return iconDetail;
}
/// Fills the list with one row per challenge type that has an icon on the path: its completed, open and
/// total challenge counts.
// 0x8386AD48
void MapBackend::GetProgressionDetails(eMapProgCategory prog, eastl::vector<MapBackend::sProgressionDetails,eastl::allocator> &details)
{
    XCORE_ASSERT(prog < eMapProgCategory_MAX);

    bool isChallengeOnMap[eMapIconType_MAX];
    for (int i = 0; i < eMapIconType_MAX; ++i)
    {
        isChallengeOnMap[i] = false;
    }

    MapBackEndManager *mapBackEnd = static_cast<MapBackEndManager *>(BackEndManager::GetInterface(BE_MODULE_MAP));


    for (int i = 0; i < mNumMapIconTracked; ++i)
    {
        MapIconData *mapIconData = &mMapIconList[i];

        eMapIconType iconType = mapIconData->GetIconType();

        // Shops, train stations, spots, tutorials and sponsors have no progression row.






        if (mapIconData->GetPathType() == prog && iconType != eMapIconType_SkateShopSmag && iconType != eMapIconType_SkateShopThrasher && iconType != eMapIconType_SkateShopAdidas && iconType != eMapIconType_TrainStation && iconType != eMapIconType_OwnTheSpot && iconType != eMapIconType_Tutorial && iconType != eMapIconType_Pro_Sponsor)
        {
            isChallengeOnMap[iconType] = true;
        }
    }

    for (int i = 0; i < eMapIconType_MAX; ++i)
    {

        if (isChallengeOnMap[i] == true)
        {

            sProgressionDetails detail;
            detail.mProgressionCategory = prog;
            detail.mIconType = (eMapIconType)i;
            detail.mChallengeType = mapBackEnd->GetChallengeType(detail.mIconType);

            int completed = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetCompletedChallengeCount(detail.mChallengeType, detail.mProgressionCategory);
            int open = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetOpenChallengeCount(detail.mChallengeType, detail.mProgressionCategory);
            int total = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetChallengeCount(detail.mChallengeType, detail.mProgressionCategory);
            detail.mCompleted = completed;
            detail.mMaxCompleted = completed + open;
            detail.mTotal = total;

            details.push_back(detail);
        }
    }
}

// 0x8386AFA0
eMapDistrict MapBackend::GetUnlockableLocationDistrict(eUnlockableLocations location)
{
    XCORE_ASSERT(location < eUnlockableLocations_Max);
    return gUnlockableLocationTemplates[location].district;
}
/// \return True when an unlockable location is open (despite the name): every location is with the
///         free-skate locations or all-unlock easter egg, else the location's unlock flag decides.
// 0x8386B000
bool MapBackend::GetLocationLocked(eUnlockableLocations location)
{

    EasterEggsBackEnd *easterEggsBackEnd = static_cast<EasterEggsBackEnd *>(BackEndManager::GetInterface(BE_MODULE_EASTEREGGS));
    if (easterEggsBackEnd->IsEasterEggUnlocked(EASTER_FREESKATE_LOCATIONSUNLOCK, true) || easterEggsBackEnd->IsEasterEggUnlocked(EASTER_FREESKATE_ALLUNLOCK, true))
    {
        return true;
    }

    UnlockablesBackEnd *unlockBackEnd = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(BE_MODULE_UNLOCKABLES));
    return unlockBackEnd->IsUnlocked(UnlockablesBackEnd::eUNLOCK_LOCATIONS, UnlockablesBackEnd::GetStringHash(gUnlockableLocationTemplates[location].name));
}

// 0x8386B0A8
void MapBackend::ClearChallengeIds()
{
    mChallengeIds.clear();
}
/// Highlights a map icon (-1: none) while the map shows the detail view, then sets the map screen's
/// icon-highlight state.
// 0x8386B0D0
void MapBackend::SetIconHilighted(int index)
{
    if (GetScreenState() == eMapScreenState_Detail)
    {
        XCORE_ASSERT(index < mNumMapIconTracked);

        mHilightedIcon = NULL;
        if (index > -1)
        {
            mHilightedIcon = &mMapIconList[index];
        }
    }

    // The map screen state is told even when the map is not in the detail view.
    BackEndState_MapScreen *bestateMap = static_cast<BackEndState_MapScreen *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_MapScreenMain));
    bestateMap->SetInternalState(eMapScreenState_SetIconHilight);
}


// 0x8386B188
const MapIconData *MapBackend::GetIconHilighted()
{
    return mHilightedIcon;
}
/// \return The popup movie of the highlighted icon ("DoTrainStationPopup" for a train station), or
///         "ERROR" when nothing is highlighted or the icon has no popup.
// 0x8386B198
eastl::basic_string<char,eastl::allocator> MapBackend::GetPopupFileName()
{
    eastl::basic_string<char,eastl::allocator> errorFileName("ERROR");

    if (mHilightedIcon == NULL)
        return errorFileName;

    switch (mHilightedIcon->GetIconType())
    {
        case eMapIconType_TrainStation:
            return "DoTrainStationPopup";
            break;

        case eMapIconType_SkateShopSmag:
            return "source/screens/mapping/Popups/popup_shop_regs.swf";

        case eMapIconType_SkateShopThrasher:
            return "source/screens/mapping/Popups/popup_shop_slappys.swf";

        case eMapIconType_SkateShopAdidas:
            return "source/screens/mapping/Popups/popup_shop_adidas.swf";

        case eMapIconType_OwnTheSpot:
        case eMapIconType_OwnTheSpotFound:
        case eMapIconType_OwnTheSpotCompleted:
            return "source/screens/mapping/Popups/popup_spot.swf";

        case eMapIconType_Photographer:
        case eMapIconType_Best_Trick:
        case eMapIconType_DeathRace:
        case eMapIconType_Demo:
        case eMapIconType_FollowMe:
        case eMapIconType_Jam:
        case eMapIconType_PointToPoint:
        case eMapIconType_SKATE:
        case eMapIconType_SKATE_FreePlay:
        case eMapIconType_Pro_Challenge:
        case eMapIconType_Pro_Sponsor:
        case eMapIconType_Tutorial:
        case eMapIconType_XGames:
            return "source/screens/mapping/Popups/popup_challenge.swf";
    }



    return errorFileName;
}

/// \return The local skater's position in map coordinates.
// 0x8386B450
rw::math::vpu::Vector2 MapBackend::GetSkaterLocationOnMainMap()
{
    SkaterManager &skaterManager = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetSkaterManager();
    const Actor *actor = skaterManager.FindByIndex(skaterManager.GetLocalIndex());
    XCORE_ASSERT(actor);

    rw::math::vpu::Vector2 location = WorldCoordToMapCoord(actor->GetPosition());

    return location;
}
/// \return The popup text of the highlighted challenge icon: title, type, description and up to three
///         objective titles.
// 0x8386B4F8
MapBackend::sChallengePopupDetail MapBackend::GetChallengePopupDetail()
{
    XCORE_ASSERT(GetIconHilighted());

    Attrib::Gen::challenges activity(mHilightedIcon->GetChallengeID(), 0);

    sChallengePopupDetail popup;
    popup.mName = activity.Title() == NULL ? "#TITLE N/A" : activity.Title();
    popup.mType = Challenge::gChallengeTemplate[activity.ChallengeType()].mTitle;
    popup.mDesc = activity.Description() == NULL ? "#DESC N/A" : activity.Description();

    ChallengeObjectiveItem objectiveItems[3];
    // The binary hands the attribute instance to the helper as the activity that contains it.
    int numObjectives = MissionBackEndManager::GetObjectiveHelper()->FillInObjectives(static_cast<ChallengeRuntime::cActivity *>(&activity), objectiveItems);
    for (int i = 0; i < 3; ++i)
    {
        if (i < numObjectives)
        {
            popup.mObjectives[i] = objectiveItems[i].GetObjectiveTitle();
        }
        else
        {
            popup.mObjectives[i] = "";
        }
    }

    return popup;
}

// 0x8386B738
MapBackend::sSpotPopupDetail MapBackend::GetSpotPopupDetail()
{
    XCORE_ASSERT(GetIconHilighted());

    Attrib::Gen::challenges activity(mHilightedIcon->GetChallengeID(), 0);

    sSpotPopupDetail popup;
    popup.mName = activity.Title() == NULL ? "#TITLE N/A" : activity.Title();
    popup.mDesc = activity.Description() == NULL ? "#DESC N/A" : activity.Description();
    popup.mSpotIndex = mHilightedIcon->GetSpotIndex();

    XCORE_ASSERT(popup.mSpotIndex >= 0);

    if (mHilightedIcon->GetIconType() == eMapIconType_OwnTheSpotCompleted)
    {
        popup.mIsOwned = true;
        popup.mAbd = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().GetSpotABD(mHilightedIcon->GetChallengeID());
    }
    else
    {
        popup.mIsOwned = false;
        popup.mAbd = activity.PointRequirement();
    }

    return popup;
}
/// \return The Flash icon name of a map icon type; challenge icons depend on the path (Skatemag = hero,
///         Thrasher = anti-hero, Nopath = neither); NULL for types the map does not show.
// 0x8386B8F0
const char *MapBackend::GetMapIconName(eMapProgCategory path, eMapIconType type)
{

    XCORE_ASSERT(path <= eMapProgCategory_MAX);
    XCORE_ASSERT(type < eMapIconType_MAX);

    switch (type)
    {
        case eMapIconType_Best_Trick:
            if (path == eMapProgCategory_Hero) return "Icon_Skatemag_Besttrick";
            else if (path == eMapProgCategory_AntiHero) return "Icon_Thrasher_Besttrick";
            else return "Icon_Nopath_Besttrick";

        case eMapIconType_DeathRace:
            return path == eMapProgCategory_Hero ? "Icon_Skatemag_Deathrace" : "Icon_Thrasher_Deathrace";

        case eMapIconType_Demo:
            return path == eMapProgCategory_Hero ? "Icon_Skatemag_Demo" : "Icon_Thrasher_Demo";

        case eMapIconType_FollowMe:
            if (path == eMapProgCategory_Hero) return "Icon_Skatemag_Follow me";
            else if (path == eMapProgCategory_AntiHero) return "Icon_Thrasher_Follow me";
            else return "Icon_Nopath_Follow me";

        case eMapIconType_Jam:
            if (path == eMapProgCategory_Hero) return "Icon_Skatemag_Jam";
            else if (path == eMapProgCategory_AntiHero) return "Icon_Thrasher_Jam";
            else return "Icon_Nopath_Jam";

        case eMapIconType_Photographer:
            return path == eMapProgCategory_Hero ? "Icon_Skatemag_Photo" : "Icon_Thrasher_Photo";


        case eMapIconType_Pro_Challenge:
            switch (path)
            {
                case eMapProgCategory_Hero:

                    return "Icon_Skatemag_Pro";

                case eMapProgCategory_AntiHero:

                    return "Icon_Thrasher_Pro";

                default:

                    return "Icon_Nopath_Pro";

            }



        case eMapIconType_Pro_Sponsor:
            return "Icon_Nopath_Pro";

        case eMapIconType_SKATE:
            return path == eMapProgCategory_Hero ? "Icon_Skatemag_SKATE" : "Icon_Thrasher_SKATE";

        case eMapIconType_SKATE_FreePlay:
            return "Icon_Nopath_SKATE";

        case eMapIconType_Tutorial:
            return path == eMapProgCategory_Hero ? "Icon_Skatemag_Tutorial" : "Icon_Thrasher_Tutorial";

        case eMapIconType_Film:
            return path == eMapProgCategory_Hero ? "Icon_Skatemag_Film" : "Icon_Thrasher_Film";

        case eMapIconType_SkateShopSmag:
            return "Icon_Regular";

        case eMapIconType_SkateShopThrasher:
            return "Icon_Slappys";

        case eMapIconType_SkateShopAdidas:
            return "Icon_Adidas";

        case eMapIconType_TrainStation:
            return "Icon_train";


        case eMapIconType_OwnTheSpot:
        case eMapIconType_OwnTheSpotFound:
            return "Icon_spot";

        case eMapIconType_XGames:
            return "Icon_Xgames";

        case eMapIconType_OwnTheSpotCompleted:
            return "Icon_spotowned";

        case eMapIconType_SessionMarker:
            return "Icon_session_marker";

        case eMapIconType_Waypoint:
            return "Icon_waypoint";

        case eMapIconType_NorthMarker:
            return "Icon_north";


    }

    return NULL;
}

// 0x8386BD20
const Sk8::Net::PresenceDistrict MapBackend::WorldCoordToDistrict(rw::math::vpu::Vector3 worldCoord)
{


    WorldPainter::LayerMan &layerMan = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetWorldPainter();
    unsigned __int64 key = (unsigned __int64)-1;

    key = layerMan.GetAttribData(WorldPainter::eDistricts, rw::math::vpu::Vector2(worldCoord.GetX(), worldCoord.GetZ()), NULL);
    switch (key)
    {
        case kMapDistrictSuburbs: return Net::PD_Suburbs;
        case kMapDistrictOldTown: return Net::PD_OldTown;
        case kMapDistrictUrbanRes: return Net::PD_Urban;
        case kMapDistrictFinancial: return Net::PD_Financial;
        case kMapDistrictPlanB: return Net::PD_PlanB;
        case kMapDistrictXGames: return Net::PD_XGames;
    }


    return Net::PD_Financial;
}
// 0x8386BED8
bool MapBackend::IsInHilightedDistrict(rw::math::vpu::Vector3 worldCoord)
{
    eMapDistrict viewedDistrict = GetHighlightedDistrict();
    Net::PresenceDistrict iconDistrict = WorldCoordToDistrict(worldCoord);

    XCORE_PRINT("FE", "Viewed district is %d, iconDistrict = %d\n", viewedDistrict, iconDistrict);
    switch (viewedDistrict)
    {
        case eMapDistrict_OldTown:
            return iconDistrict == Net::PD_OldTown || iconDistrict == Net::PD_PlanB;

        case eMapDistrict_Suburbs:
            return iconDistrict == Net::PD_Suburbs;

        case eMapDistrict_UrbanResidential:
            return iconDistrict == Net::PD_Urban;

        case eMapDistrict_Financial:
            return iconDistrict == Net::PD_Financial || iconDistrict == Net::PD_XGames;

        default:
            XCORE_PRINT("FE", "In default case, viewed district = %d\n", viewedDistrict);
            return false;
    }
}
// 0x8386C068
const char *MapBackend::GetMapIconLocationName(const Attrib::Gen::challenges &activity)
{
    Challenge::tLocationID mapIconLocation;
    bool validMapIcon = activity.MapIconLocation(mapIconLocation);

    if (validMapIcon == true && mapIconLocation.LocationName != NULL)
    {
        return mapIconLocation.LocationName;
    }
    else
    {
        const Challenge::tLocationID &location = activity.Location();

        if (location.LocationName != NULL)
        {
            return location.LocationName;
        }
        else
        {
            return NULL;
        }
    }
}
// 0x8386C0F0
eMapDistrict MapBackend::GetCurrentDistrict()
{
    if (!SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::IsValid())
    {
        return eMapDistrict_Industry;
    }

    SkaterManager &skaterManager = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetSkaterManager();
    const Actor *actor = skaterManager.FindByIndex(skaterManager.GetLocalIndex());
    if (actor == NULL)
    {
        return eMapDistrict_Industry;
    }

    Net::PresenceDistrict dist = WorldCoordToDistrict(actor->GetPosition());
    switch (dist)
    {
        case Net::PD_Financial: return eMapDistrict_Financial;
        case Net::PD_OldTown: return eMapDistrict_OldTown;
        case Net::PD_Suburbs: return eMapDistrict_Suburbs;
        case Net::PD_Urban: return eMapDistrict_UrbanResidential;
        default: return eMapDistrict_Industry;
    }
}

} // namespace BE
} // namespace Sk8
