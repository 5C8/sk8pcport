// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cProcessArenaAsset: loader of arena assets and of the table-of-contents entries they hold.

#ifndef ASSETS_PROCESSARENAASSET_H
#define ASSETS_PROCESSARENAASSET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_hash_map.h"
#include "assets/loosetexturemanager.h"

namespace assman {

class cAsset;
class cAssetID;

} // namespace assman

namespace pegasus {

struct tTOCEntry;

} // namespace pegasus

namespace rw {

class Resource;

namespace core {
namespace arena {

class Arena;

} // namespace arena
} // namespace core
} // namespace rw

class cAssetList;

/// Loader of arena assets. The constructor registers ProcessArena and UnprocessArena as the callbacks of the arena
/// asset type with the cGameAssetManager and, in mTocCallbackMap, a Process/Unprocess pair for each type of table of
/// contents entry (tTOCEntry) an arena can hold: textures and cube maps, minimap textures, materials, instance lists,
/// trigger instance lists, location data, spline lists, the world painter, RAIN data, nav meshes, Massive data, AI path
/// data, waypoint data and depth maps. ProcessArena fixes the Arena up from its memory dump (InitializeFromMemoryDump)
/// and warns when its Pegasus version is not 22; the Process callbacks fill the cAssetList, the Unprocess ones undo it.
class cProcessArenaAsset
{
public:
    /// The functions that process and unprocess one type of table-of-contents entry, with their user data.
    struct tCallback
    {
        void (*mProcess)(cAssetList *, const pegasus::tTOCEntry &, void *);
        void (*mUnprocess)(const pegasus::tTOCEntry &, void *);
        void *mUserData;
    };

    typedef eastl::fixed_hash_map<unsigned int,cProcessArenaAsset::tCallback,32,16,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator> cTocCallbackMap;
private:
    eastl::fixed_hash_map<unsigned int,cProcessArenaAsset::tCallback,32,16,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator> mTocCallbackMap;

public:
    cProcessArenaAsset();

    ~cProcessArenaAsset();

private:
    void RegisterTocCallbacks(unsigned int type, void (*process)(cAssetList *, const pegasus::tTOCEntry &, void *), void (*unprocess)(const pegasus::tTOCEntry &, void *), void *userdata);

    void UnregisterTocCallbacks(unsigned int type);

    static assman::cAsset *ProcessArena(assman::cAssetID assetID, rw::Resource assetResource, void *userdata);

    static rw::Resource UnprocessArena(assman::cAsset *asset, void *userdata);

    static rw::core::arena::Arena *InitializeFromMemoryDump(const rw::Resource &resource);

    static void ProcessTexture(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata);

    static void UnprocessTexture(const pegasus::tTOCEntry &entry, void *userdata);

    static void ProcessMiniMapTexture(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata);

    static void UnprocessMiniMapTexture(const pegasus::tTOCEntry &entry, void *userdata);

    static void ProcessMaterial(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata);

    static void UnprocessMaterial(const pegasus::tTOCEntry &entry, void *userdata);

    static void ProcessInstanceList(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata);

    static void UnprocessInstanceList(const pegasus::tTOCEntry &entry, void *userdata);

    static void ProcessTriggerInstanceList(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata);

    static void UnprocessTriggerInstanceList(const pegasus::tTOCEntry &entry, void *userdata);

    static void ProcessSplineList(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata);

    static void UnprocessSplineList(const pegasus::tTOCEntry &entry, void *userdata);

    static void ProcessWorldPainter(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata);

    static void UnprocessWorldPainter(const pegasus::tTOCEntry &entry, void *userdata);

    static void ProcessLocationData(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata);

    static void UnprocessLocationData(const pegasus::tTOCEntry &entry, void *userdata);

    static void ProcessRAINData(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata);

    static void UnprocessRAINData(const pegasus::tTOCEntry &entry, void *userdata);

    static void ProcessNavMesh(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata);

    static void UnprocessNavMesh(const pegasus::tTOCEntry &entry, void *userdata);

    static void ProcessMassiveData(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata);

    static void UnprocessMassiveData(const pegasus::tTOCEntry &entry, void *userdata);

    static void ProcessAIPathData(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata);

    static void UnprocessAIPathData(const pegasus::tTOCEntry &entry, void *userdata);

    static void ProcessWaypointData(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata);

    static void UnprocessWaypointData(const pegasus::tTOCEntry &entry, void *userdata);

    static void ProcessDepthMapData(cAssetList *assetList, const pegasus::tTOCEntry &entry, void *userdata);

    static void UnprocessDepthMapData(const pegasus::tTOCEntry &entry, void *userdata);
};

namespace assman {

// Set by ProcessTexture while an asset is being added (HACK_IN_ADD_ASSET).
extern bool HACK_TEXTURE_JUST_LOADED;
extern bool HACK_IN_ADD_ASSET;

} // namespace assman

#endif // ASSETS_PROCESSARENAASSET_H
