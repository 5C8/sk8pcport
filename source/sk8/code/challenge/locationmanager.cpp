// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cLocationManager: the world's locations (from the pegasus location data assets, keyed by
/// name hash) and streamer locations (from the world's .loc file), the active spawn location and
/// the spawn transforms.
/// Asserts and prints pass __LINE__: functions and those statements sit on their shipped lines (a
/// #line directive where the shipped file had no room for the comments; laid out by
/// Rewrite\_tests\game89_layout.py).

#include "locationmanager.h"

#include "locationparser.h"
#include "assets/gameassetmanager.h"
#include "pegasus/locationdescdata.h"
#include "be/be_game.h"
#include "debug/debugoverlay.h"
#include "generated/eventsys/messages/cmsglocationadded.h"
#include "generated/eventsys/messages/cmsglocationremoved.h"
#include "sim/sim.h"
#include "util/hashname.h"

#include <string.h>

namespace Sk8 {

#line 17
static cVarBoolRef kShowLocations("Challenge_LocationManager", "kShowLocations", "Show Locations", false, NULL);
static cVarBoolRef kShowLocationStartPoints("Challenge_LocationManager", "kShowLocationStartPoints", "Show Start Points", false, NULL);

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlaySingleton;

/// How far apart (metres, along -z) the fallback spawn transforms of successive spawn indices are.
#define LOCATION_SPAWN_INDEX_SPACING -5.0f

// 0x829E1D08
#line 21
cLocationManager::cLocationManager()
    : ActiveLocation(NULL),
      DefaultStreamerLocationOrientation(rw::math::vpu::GetMatrix44Affine_Identity()),
      DefaultLocationOrientation(rw::math::vpu::GetMatrix44Affine_Identity()),
      DefaultLocationPosistion(rw::math::vpu::GetVector3_Zero())
{
    DebugSeedData();
}

// 0x829CFA28
#line 30
cLocationManager::~cLocationManager()
{
    StreamerMapping.clear();
    CleanupSeedData();

    XCORE_ASSERT(this->LocationMapping.empty());
}

/**
  \brief Makes a location the active one; one that is not loaded yet becomes the pending location,
         made active when its data arrives (AddLocationData).
  \param locationName       The location's name.
  \param resetToFirstSpawn  Move the stream focus to the location's first spawn point.
*/
// 0x829BF910
#line 39
void cLocationManager::SetActiveLocation(const char *locationName, bool resetToFirstSpawn)
{
    XCORE_ASSERT_MSG(locationName != NULL, "<skippable>cLocationManager::SetActiveLocation - setting location with name == NULL???");
    if (locationName != NULL)
    {
        unsigned int locationKey = kInvalidHashValue32;
        if (strlen(locationName) != 0)
            locationKey = GetHashValue32(locationName);

        const pegasus::tLocationDesc *location = NULL;
        tLocationMap::const_iterator iter = LocationMapping.find(locationKey);
        if (iter != LocationMapping.end())
        {
            location = iter->second;
            PendingLocation.Reset();
        }
        else
        {
            // Not loaded yet: AddLocationData makes it active.
            PendingLocation.LocationHash = locationKey;
            PendingLocation.ResetToFirstSpawn = resetToFirstSpawn;
        }

        ActiveLocation = location;
        if (resetToFirstSpawn && location != NULL)
        {
            rw::math::vpu::Matrix44Affine orientation = GetSpawnLocation(0);
            GameAssetManagerSingleton::Get().MoveStreamFocus(orientation.Pos());
        }
    }
}



/**
  \brief The number of spawn points of the active location.
  \return  Its sub-location count, 0 with no active location.
*/
// 0x829B3690
unsigned int cLocationManager::GetNumSpawnLocations() const
{
    if (ActiveLocation != NULL)
        return ActiveLocation->m_iNumSubLocations;

    return 0;
}

/**
  \brief A spawn transform of the active location; with none, the pending location's streamer
         location, or a fallback transform near the origin.
  \param spawnIndex  The spawn point.
  \return            The spawn transform.
*/
// 0x829CB568
#line 90
rw::math::vpu::Matrix44Affine cLocationManager::GetSpawnLocation(int spawnIndex) const
{
    if (ActiveLocation != NULL)
        return GetSpawnLocation(ActiveLocation, spawnIndex);

    if (PendingLocation.LocationHash != kInvalidHashValue32 && IsValidStreamerLocation(PendingLocation.LocationHash))
    {


        XCORE_PRINT("Challenge", "LocationManager : ActiveLocation  is NULL, using streamer location!  \n");
        return GetStreamerLocation(PendingLocation.LocationHash);
    }


    XCORE_PRINT("Challenge", "LocationManager : ActiveLocation is NULL and streamer location is invalid. Using (0,0,0)! \n");
    return rw::math::vpu::Matrix44Affine(rw::math::vpu::Vector3(rw::math::vpu::GetVecFloat_One(), rw::math::vpu::GetVecFloat_Zero(), rw::math::vpu::GetVecFloat_Zero()),
                                         rw::math::vpu::Vector3(rw::math::vpu::GetVecFloat_Zero(), rw::math::vpu::GetVecFloat_One(), rw::math::vpu::GetVecFloat_Zero()),
                                         rw::math::vpu::Vector3(rw::math::vpu::GetVecFloat_Zero(), rw::math::vpu::GetVecFloat_Zero(), rw::math::vpu::GetVecFloat_One()),
                                         rw::math::vpu::Vector3(0.0f, 0.5f, (spawnIndex + 1) * LOCATION_SPAWN_INDEX_SPACING));
}

/**
  \brief A spawn transform of a named location.
  \param locationName  The location's name.
  \param spawnIndex    The spawn point.
  \return              The spawn transform.
*/
// 0x829B36C0
#line 110
rw::math::vpu::Matrix44Affine cLocationManager::GetSpawnLocation(const char *locationName, int spawnIndex) const
{
    const unsigned int locationKey = GetHashValue32(locationName);
    return GetSpawnLocation(locationKey, spawnIndex);
}

/**
  \brief A spawn transform of a location, or a fallback transform near the origin when it is not
         loaded.
  \param locationKey  The location's name hash.
  \param spawnIndex   The spawn point.
  \return             The spawn transform.
*/
// 0x829C6868
#line 116
rw::math::vpu::Matrix44Affine cLocationManager::GetSpawnLocation(unsigned int locationKey, int spawnIndex) const
{
    tLocationMap::const_iterator iter = LocationMapping.find(locationKey);
    if (iter == LocationMapping.end())
    {





        XCORE_PRINT("Challenge", "LocationManager : Streamer location is invalid. Using (0,0,0)! \n");
        return rw::math::vpu::Matrix44Affine(rw::math::vpu::Vector3(rw::math::vpu::GetVecFloat_One(), rw::math::vpu::GetVecFloat_Zero(), rw::math::vpu::GetVecFloat_Zero()),
                                             rw::math::vpu::Vector3(rw::math::vpu::GetVecFloat_Zero(), rw::math::vpu::GetVecFloat_One(), rw::math::vpu::GetVecFloat_Zero()),
                                             rw::math::vpu::Vector3(rw::math::vpu::GetVecFloat_Zero(), rw::math::vpu::GetVecFloat_Zero(), rw::math::vpu::GetVecFloat_One()),
                                             rw::math::vpu::Vector3(0.0f, 0.5f, (spawnIndex + 1) * LOCATION_SPAWN_INDEX_SPACING));
    }

    return GetSpawnLocation(iter->second, spawnIndex);
}

/**
  \brief A spawn transform of a location: its spawn point spawnIndex; for an invalid index the
         first spawn point, and for a location without spawn points the location itself, moved by
         spawnIndex * -5 m along z.
  \param desc        The location.
  \param spawnIndex  The spawn point.
  \return            The spawn transform.
*/
// 0x829B3720
#line 131
rw::math::vpu::Matrix44Affine cLocationManager::GetSpawnLocation(const pegasus::tLocationDesc *desc, int spawnIndex) const
{
    XCORE_ASSERT(desc != 0);

    if (desc->m_iNumSubLocations != 0)
    {
        if (spawnIndex >= 0 && spawnIndex < static_cast<int>(desc->m_iNumSubLocations))
        {
            const pegasus::tSubLocationDesc *spawnPointInfo = &desc->m_SubLocations.Pointer[spawnIndex];

            XCORE_ASSERT(spawnPointInfo != 0);
            return spawnPointInfo->m_TransformMatrix;
        }


        XCORE_PRINT("Challenge", "LocationManager : spawnIndex (%d) is invalid, current NumSubLocations is (%d).  \n", spawnIndex, desc->m_iNumSubLocations);
        const pegasus::tSubLocationDesc *spawnPointInfo = desc->m_SubLocations.Pointer;
        XCORE_ASSERT(spawnPointInfo != 0);
        rw::math::vpu::Matrix44Affine orientation = spawnPointInfo->m_TransformMatrix;
        orientation.Pos() += rw::math::vpu::Vector3(0.0f, 0.0f, spawnIndex * LOCATION_SPAWN_INDEX_SPACING);
        return orientation;
    }




    XCORE_PRINT("Challenge", "LocationManager : spawnIndex (%d) is invalid, current NumSubLocations is (%d).  \n", spawnIndex, desc->m_iNumSubLocations);
    rw::math::vpu::Matrix44Affine orientation = desc->m_TransformMatrix;
    orientation.Pos() += rw::math::vpu::Vector3(0.0f, 0.0f, spawnIndex * LOCATION_SPAWN_INDEX_SPACING);
    return orientation;
}

/**
  \brief Says whether the skater can be spawned: no location is pending, or the seed locations
         are not all that is loaded.
  \return  True when spawning can go ahead.
*/
// 0x829B9C90
#line 165
bool cLocationManager::IsSpawnerReady()
{
    if (PendingLocation.LocationHash == kInvalidHashValue32)
        return true;

    if (LocationMapping.size() >= DebugSeedLocations.size())
        return true;

    return false;
}

/**
  \brief Says whether a location is loaded.
  \param locationName  The location's name.
  \return              True when it is.
*/
// 0x829CB770
#line 177
bool cLocationManager::IsValidLocation(const char *locationName) const
{
    return LocationMapping.find(GetHashValue32(locationName)) != LocationMapping.end();
}

/**
  \brief Says whether a location is loaded.
  \param locationKey  The location's name hash.
  \return             True when it is.
*/
// 0x829C69E0
#line 183
bool cLocationManager::IsValidLocation(unsigned int locationKey) const
{
    return LocationMapping.find(locationKey) != LocationMapping.end();
}

/**
  \brief The position of a location.
  \param locationName  The location's name.
  \return              Its position, (0, 0, 0) when it is not loaded.
*/
// 0x829CB7F0
#line 189
const rw::math::vpu::Vector3 &cLocationManager::GetLocationPosition(const char *locationName) const
{
    return GetLocationPosition(GetHashValue32(locationName));
}

/**
  \brief The position of a location.
  \param locationKey  The location's name hash.
  \return             Its position, (0, 0, 0) when it is not loaded.
*/
// 0x829C6A58
#line 195
const rw::math::vpu::Vector3 &cLocationManager::GetLocationPosition(unsigned int locationKey) const
{
    tLocationMap::const_iterator iter = LocationMapping.find(locationKey);
    if (iter != LocationMapping.end())
    {
        const rw::math::vpu::Matrix44Affine *orientation = &iter->second->m_TransformMatrix;
        if (orientation != NULL)
            return orientation->Pos();
    }

    return DefaultLocationPosistion;
}

/**
  \brief The transform of a location.
  \param locationName  The location's name.
  \return              Its transform, the identity when it is not loaded.
*/
// 0x829CB840
#line 208
const rw::math::vpu::Matrix44Affine &cLocationManager::GetLocationOrientation(const char *locationName) const
{
    return GetLocationOrientation(GetHashValue32(locationName));
}

/**
  \brief The transform of a location.
  \param locationKey  The location's name hash.
  \return             Its transform, the identity when it is not loaded.
*/
// 0x829C6AF8
#line 214
const rw::math::vpu::Matrix44Affine &cLocationManager::GetLocationOrientation(unsigned int locationKey) const
{
    tLocationMap::const_iterator iter = LocationMapping.find(locationKey);
    if (iter != LocationMapping.end())
    {
        const rw::math::vpu::Matrix44Affine *orientation = &iter->second->m_TransformMatrix;
        if (orientation != NULL)
            return *orientation;
    }

    return DefaultLocationOrientation;
}

/**
  \brief Adds the named locations of a pegasus location data asset (cMsgLocationAdded for each);
         the pending location becomes active when it is among them.
  \param assetID  The location data asset.
  \return         The number of locations added.
*/
// 0x829DC5A8
#line 227
unsigned int cLocationManager::AddLocationData(assman::cAssetID assetID)
{
    const pegasus::tLocationDescData *locationData = GameAssetManagerSingleton::Get().GetRegistryObject<const pegasus::tLocationDescData>(assetID);

    unsigned int numAdded = 0;
    for (unsigned int i = 0; i < locationData->m_uiNumLocationDescs; ++i)
    {
        const pegasus::tLocationDesc *location = &locationData->m_LocationDescs.Pointer[i];
        if (location->m_Name.Pointer == NULL)
            continue;

        const unsigned int locationKey = GetHashValue32(reinterpret_cast<const char *>(location->m_Name.Pointer));
        LocationMapping[locationKey] = location;

        cMsgLocationAdded msg(location->m_TransformMatrix.Pos(), locationKey);
        SimulationSingleton::Get().GetBroadcaster().SendMsg(msg);

        if (PendingLocation.LocationHash != kInvalidHashValue32 && PendingLocation.LocationHash == locationKey)
        {
            ActiveLocation = location;
            if (PendingLocation.ResetToFirstSpawn
                && !static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().isReplayGame)
            {
                rw::math::vpu::Matrix44Affine orientation = GetSpawnLocation(0);
                GameAssetManagerSingleton::Get().MoveStreamFocus(orientation.Pos());
            }

            PendingLocation.Reset();
        }

        ++numAdded;
    }

    return numAdded;
}





/**
  \brief Removes the named locations of a pegasus location data asset (cMsgLocationRemoved for
         each); the active location is cleared when it is among them.
  \param assetID  The location data asset.
  \return         The number of locations removed.
*/
// 0x829CB8D0
unsigned int cLocationManager::RemoveLocationData(assman::cAssetID assetID)
{
    const pegasus::tLocationDescData *locationData = GameAssetManagerSingleton::Get().GetRegistryObject<const pegasus::tLocationDescData>(assetID);

    unsigned int numRemoved = 0;
    for (unsigned int i = 0; i < locationData->m_uiNumLocationDescs; ++i)
    {
        const pegasus::tLocationDesc *location = &locationData->m_LocationDescs.Pointer[i];
        if (location->m_Name.Pointer != NULL)
        {
            const unsigned int locationKey = GetHashValue32(reinterpret_cast<const char *>(location->m_Name.Pointer));

            cMsgLocationRemoved msg(locationKey);
            SimulationSingleton::Get().GetBroadcaster().SendMsg(msg);

            tLocationMap::iterator iter = LocationMapping.find(locationKey);
            if (iter != LocationMapping.end())
                LocationMapping.erase(iter);

            ++numRemoved;
        }

        if (location == ActiveLocation)
            ActiveLocation = NULL;
    }

    return numRemoved;
}

/**
  \brief Reads the streamer locations of a .loc file into StreamerMapping (keyed by name hash).
  \param filename  The .loc file.
*/
// 0x829DC888
#line 306
void cLocationManager::LoadStreamerLocationData(const char *filename)
{
    eastl::fixed_vector<tLocationParseInfo, 256, true> locations;
    cLocationParser<256> parser(filename, locations);

    for (eastl::fixed_vector<tLocationParseInfo, 256, true>::iterator iter = locations.begin(); iter != locations.end(); ++iter)
    {
        const unsigned int locationKey = GetHashValue32(iter->Name);
        StreamerMapping[locationKey] = *iter;
    }
}


/**
  \brief The transform of a streamer location.
  \param locationName  The location's name.
  \return              Its transform, the identity when there is none of that name.
*/
// 0x829CBB70
const rw::math::vpu::Matrix44Affine &cLocationManager::GetStreamerLocation(const char *locationName) const
{
    return GetStreamerLocation(GetHashValue32(locationName));
}

/**
  \brief The transform of a streamer location.
  \param locationKey  The location's name hash.
  \return             Its transform, the identity when there is none with that hash.
*/
// 0x829C6BB0
#line 331
const rw::math::vpu::Matrix44Affine &cLocationManager::GetStreamerLocation(unsigned int locationKey) const
{
    tStreamerLocationMap::const_iterator iter = StreamerMapping.find(locationKey);
    if (iter != StreamerMapping.end())
        return iter->second.Transform;

    return DefaultStreamerLocationOrientation;
}

/**
  \brief Says whether there is a streamer location of a name.
  \param locationName  The location's name.
  \return              True when there is.
*/
// 0x829CBC08
bool cLocationManager::IsValidStreamerLocation(const char *locationName) const
{
    return IsValidStreamerLocation(GetHashValue32(locationName));
}

/**
  \brief Says whether there is a streamer location with a name hash.
  \param locationKey  The location's name hash.
  \return             True when there is.
*/
// 0x829C6C38
#line 352
bool cLocationManager::IsValidStreamerLocation(unsigned int locationKey) const
{
    return StreamerMapping.find(locationKey) != StreamerMapping.end();
}

/**
  \brief The .loc file of a world file: data\content\world\[stream\]<world name>.loc (stream\ with
         world streaming on).
  \param locationFile  Receives the file name.
  \param worldFile     The world file.
*/
// 0x829CFB68
#line 358
void cLocationManager::GenerateLocationFileName(eastl::basic_string<char,eastl::allocator> &locationFile, const char *worldFile)
{
    char tmp[256];
    strcpy(tmp, worldFile);

    // Strip the extension and the directories.
    char *extension = strrchr(tmp, '.');
    if (extension != NULL)
        *extension = '\0';

    const char *lastSlash = strrchr(tmp, '\\');
    const char *worldName = (lastSlash != NULL) ? lastSlash + 1 : tmp;

    if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetWorldStreamingEnabled())
        locationFile.sprintf("data\\content\\world\\stream\\%s.loc", worldName);
    else
        locationFile.sprintf("data\\content\\world\\%s.loc", worldName);
}















/**
  \brief Debug display (kShowLocations): a box, arrow, axes and name at every location, and with
         kShowLocationStartPoints at each of its spawn points.
  \param dT  The frame time (not used).
*/
// 0x829BFAA8
void cLocationManager::Update(float dT)
{
    if (kShowLocations)
    {
        Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlaySingleton::Get();

        for (tLocationMap::const_iterator iter = LocationMapping.begin(); iter != LocationMapping.end(); ++iter)
        {
            const pegasus::tLocationDesc *location = iter->second;
            if (location == NULL)
                continue;

            xcore::tRGBA colour = xcore::tRGBA::kBlue;
            colour.Alpha() = 0.3f;

            const rw::math::vpu::Matrix44Affine &orientation = location->m_TransformMatrix;
            debugOverlay.DrawBox(orientation, rw::math::vpu::Vector3(0.1f, 0.1f, 0.1f), colour, colour, 1);
            debugOverlay.DrawArrow(orientation.Pos(), orientation.Pos() + orientation.ZAxis(), xcore::tRGBA::kWhite, xcore::tRGBA::kBlue, 1);
            debugOverlay.DrawAxes(orientation, 0.5f, 1);
            debugOverlay.DrawText3D(orientation.Pos() + rw::math::vpu::GetVector3_YAxis() * 0.1f, 20.0f, xcore::tRGBA::kOrange, reinterpret_cast<const char *>(location->m_Name.Pointer));

            if (kShowLocationStartPoints)
            {
                for (unsigned int i = 0; i < location->m_iNumSubLocations; ++i)
                {
                    const pegasus::tSubLocationDesc &spawnPoint = location->m_SubLocations.Pointer[i];
                    const rw::math::vpu::Matrix44Affine &spawnOrientation = spawnPoint.m_TransformMatrix;
                    debugOverlay.DrawBox(spawnOrientation, rw::math::vpu::Vector3(0.1f, 0.1f, 0.1f), colour, colour, 1);
                    debugOverlay.DrawArrow(spawnOrientation.Pos(), spawnOrientation.Pos() + spawnOrientation.ZAxis(), xcore::tRGBA::kWhite, xcore::tRGBA::kPurple, 1);
                    debugOverlay.DrawAxes(spawnOrientation, 0.5f, 1);
                    debugOverlay.DrawText3D(spawnOrientation.Pos() + rw::math::vpu::GetVector3_YAxis() * 0.1f, 20.0f, xcore::tRGBA::kOrange, reinterpret_cast<const char *>(spawnPoint.m_Name.Pointer));
                }
            }
        }
    }
}











/**
  \brief Lists all streamer locations.
  \param streamerVector  Receives a pointer to each one.
*/
// 0x829D8088
void cLocationManager::GetAllStreamerLocations(eastl::fixed_vector<tLocationParseInfo const *,512,1,eastl::allocator> &streamerVector) const
{
    for (tStreamerLocationMap::const_iterator iter = StreamerMapping.begin(); iter != StreamerMapping.end(); ++iter)
        streamerVector.push_back(&iter->second);
}

/**
  \brief Adds the debug seed locations (fixed positions, identity orientation, no spawn points)
         to the locations, so the game can spawn before the location data loads.
*/
// 0x829DCA48
#line 458
void cLocationManager::DebugSeedData()
{
    struct tLocationSeedData
    {
        const char *Name;
        float X;
        float Y;
        float Z;
    };

    static const tLocationSeedData seedData[] =
    {
        { "SeedLocation0", 118.5f, -35.8f, 675.0f },
        { "SeedLocation1", -60.0f, 0.0f, 10.0f },
        { "SeedLocation2", 0.0f, 0.0f, 0.0f },
        { "SeedLocation3", 48.7f, -2.4f, 60.3f },
        { "SeedLocation4", 61.8f, -37.2f, 692.0f },
        { "SeedLocation5", 119.5f, -35.8f, 675.0f },
        { "SeedLocation6", 26.0f, 0.0f, 61.0f },
        { "SeedLocation7", -75.0f, 0.0f, 55.0f },
        { "SecurityGuardSeed0", 35.5f, -34.7f, 726.8f },
    };

    for (const tLocationSeedData *seed = seedData; seed < seedData + sizeof(seedData) / sizeof(seedData[0]); ++seed)
    {
        pegasus::tLocationDesc *data = new (kMemCategory_Challenge, "SeedData0", EA::Allocator::MEM_PERM) pegasus::tLocationDesc;
        memset(data, 0, sizeof(pegasus::tLocationDesc));
        data->m_TransformMatrix = rw::math::vpu::GetMatrix44Affine_Identity();
        data->m_TransformMatrix.Pos() = rw::math::vpu::Vector3(seed->X, seed->Y, seed->Z);

        char *name = new (kMemCategory_Challenge, "SeedData0::Name", EA::Allocator::MEM_PERM) char[strlen(seed->Name) + 1];
        data->m_Name.Pointer = reinterpret_cast<unsigned char *>(name);
        strcpy(name, seed->Name);

        DebugSeedLocations.push_back(data);

        const unsigned int locationKey = GetHashValue32(reinterpret_cast<const char *>(data->m_Name.Pointer));
        LocationMapping[locationKey] = data;
    }
}

/**
  \brief Removes the debug seed locations from the locations and frees them.
*/
// 0x829CBC80
void cLocationManager::CleanupSeedData()
{
    const unsigned int numSeedLocations = DebugSeedLocations.size();
    for (unsigned int i = 0; i < numSeedLocations; ++i)
    {
        pegasus::tLocationDesc *data = DebugSeedLocations[i];

        LocationMapping.erase(GetHashValue32(reinterpret_cast<const char *>(data->m_Name.Pointer)));
        delete[] data->m_Name.Pointer;
        delete data;
    }

    DebugSeedLocations.clear();
}

} // namespace Sk8
