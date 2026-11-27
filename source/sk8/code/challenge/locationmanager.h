// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cLocationManager: the world's locations (spawn points with their sub-locations) and the
/// streamer locations, by name hash.

#ifndef CHALLENGE_LOCATIONMANAGER_H
#define CHALLENGE_LOCATIONMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_map.h"
#include "EASTL/fixed_vector.h"
#include "EASTL/string.h"
#include "interfaces/ilocationspawner.h"
#include "rw/math/vpu/matrix44affine.h"
#include "challenge/locationparser.h"
#include "pegasus/raindata.h"
#include "scaffold/singletons/thefileloader.h"
namespace assman {

class cAssetID;

} // namespace assman

namespace Sk8 {

/// The location manager: the locations loaded from location data (pegasus::tLocationDesc, by name
/// hash) with their spawn points, the active location and the one pending, and the streamer
/// locations read from the world's location file. It spawns the skater (ILocationSpawner).
class cLocationManager : public ILocationSpawner
{
    typedef eastl::fixed_vector<tLocationParseInfo const *,512,1,eastl::allocator> tStreamLocationVector;
    typedef eastl::fixed_map<unsigned int,tLocationParseInfo,256,1,eastl::less<unsigned int>,eastl::allocator> tStreamerLocationMap;
public:
    /// The location SetActiveLocation asked for, made active by Update (LocationHash 0xFFFFFFFF: none).
    struct tPendingLocationInfo
    {
        unsigned int LocationHash;
        bool ResetToFirstSpawn;

        // 0x829B95F0
        tPendingLocationInfo()
        : LocationHash(0xFFFFFFFF),
              ResetToFirstSpawn(false)
        {
        }

        // 0x829B2A78
        void Reset()
        {
            LocationHash = 0xFFFFFFFF;
            ResetToFirstSpawn = false;
        }
    };

    typedef eastl::fixed_map<unsigned int,pegasus::tLocationDesc const *,128,1,eastl::less<unsigned int>,eastl::allocator> tLocationMap;
private:
    eastl::fixed_map<unsigned int,tLocationParseInfo,256,1,eastl::less<unsigned int>,eastl::allocator> StreamerMapping;
    cLocationManager::tPendingLocationInfo PendingLocation;
    const pegasus::tLocationDesc *ActiveLocation;
    eastl::fixed_map<unsigned int,pegasus::tLocationDesc const *,128,1,eastl::less<unsigned int>,eastl::allocator> LocationMapping;
    rw::math::vpu::Matrix44Affine DefaultStreamerLocationOrientation;
    rw::math::vpu::Matrix44Affine DefaultLocationOrientation;
    rw::math::vpu::Vector3 DefaultLocationPosistion;
    eastl::vector<pegasus::tLocationDesc *,eastl::allocator> DebugSeedLocations;

public:
    cLocationManager();

    virtual ~cLocationManager();

    void Update(float dT);

    void SetActiveLocation(const char *locationName, bool resetToFirstSpawn);

    unsigned int GetNumSpawnLocations() const;

    virtual rw::math::vpu::Matrix44Affine GetSpawnLocation(int spawnIndex) const;

    virtual rw::math::vpu::Matrix44Affine GetSpawnLocation(const char *locationName, int spawnIndex) const;

    virtual rw::math::vpu::Matrix44Affine GetSpawnLocation(unsigned int locationKey, int spawnIndex) const;

private:
    rw::math::vpu::Matrix44Affine GetSpawnLocation(const pegasus::tLocationDesc *desc, int spawnIndex) const;

public:
    virtual bool IsSpawnerReady();

    // 0x829CFB40
    virtual bool IsActiveLocationReady()
    {
        return ActiveLocation != NULL;
    }

    bool IsValidLocation(unsigned int locationKey) const;

    bool IsValidLocation(const char *locationName) const;

    const rw::math::vpu::Vector3 &GetLocationPosition(unsigned int locationKey) const;

    const rw::math::vpu::Vector3 &GetLocationPosition(const char *locationName) const;

    const rw::math::vpu::Matrix44Affine &GetLocationOrientation(unsigned int locationKey) const;

    const rw::math::vpu::Matrix44Affine &GetLocationOrientation(const char *locationName) const;

    unsigned int AddLocationData(assman::cAssetID assetID);

    unsigned int RemoveLocationData(assman::cAssetID assetID);

    static void GenerateLocationFileName(eastl::basic_string<char,eastl::allocator> &locationFile, const char *worldFile);

    void LoadStreamerLocationData(const char *filename);

    const rw::math::vpu::Matrix44Affine &GetStreamerLocation(unsigned int locationKey) const;

    const rw::math::vpu::Matrix44Affine &GetStreamerLocation(const char *locationName) const;

    bool IsValidStreamerLocation(unsigned int locationKey) const;

    bool IsValidStreamerLocation(const char *locationName) const;

    void GetAllStreamerLocations(eastl::fixed_vector<tLocationParseInfo const *,512,1,eastl::allocator> &streamerVector) const;

    void DebugSeedData();

private:
    void CleanupSeedData();
};

} // namespace Sk8

#endif // CHALLENGE_LOCATIONMANAGER_H
