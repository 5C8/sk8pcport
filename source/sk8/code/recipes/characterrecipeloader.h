// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Schema::CharacterRecipeLoader: loads, registers and unloads one character recipe (a
/// CharacterSchema asset), for derived loaders that say what to load and how to apply it.

#ifndef RECIPES_CHARACTERRECIPELOADER_H
#define RECIPES_CHARACTERRECIPELOADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "characterschema.h"
#include "assman/assetloader.h"
#include "EASTL/fixed_map.h"

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace Schema {

/// Base of the character recipe loaders: loads a recipe (LoadImpl), registers it under a peer ID
/// (online players), applies its attributes to a player and unloads it, as an asset request callback
/// of its own loads. Every loader is in gRecipeLoaders (guarded by gRecipeLoadersMutex), so the
/// loaded recipes can be saved and restored (SaveRecipes, LoadRecipes). mState is read and written
/// from several threads: GetState and SetState fence each access with lwsync.
class CharacterRecipeLoader : private assman::cAssetRequestCallback
{
public:
    /// Where the loader is in loading or unloading its recipe.
    enum State
    {
        State_Unloaded = 0,
        State_Loading = 1,
        State_Loaded = 2,
        State_UnloadingPres = 3,
        State_UnloadingRecipe = 4,
    };

private:
    volatile CharacterRecipeLoader::State mState;
    assman::cAssetID mAssetID;
    CharacterSchema *mRecipe;
    __int64 mRegisteredId;
    bool mIsRegistered;
    bool mRegisterOnComplete;
    void (*mUnloadNotification)();

public:
    CharacterRecipeLoader();

    virtual ~CharacterRecipeLoader();

    void Load();

    void LoadAndRegister(__int64);

    void Unload(void (*unloadNotification)());

    void Register(__int64);

    void ApplyAttributes(int playerId);

    void BlockOnLoad();

    void BlockOnUnload();

    bool IsLoading() const { return GetState() == State_Loading; }                    // 0x82EBA9D0
    bool IsLoaded() const { return GetState() == State_Loaded; }                      // 0x827FEF20
    bool IsUnloading() const { return GetState() >= State_UnloadingPres; }            // 0x82EBA9F0
    bool IsUnloaded() const { return GetState() == State_Unloaded; }                  // 0x827FEF40
    assman::cAssetID GetAssetID() const { return mAssetID; }                          // 0x827EE858
    CharacterSchema *GetRecipe() const { return mRecipe; }                            // 0x827EE868
    __int64 GetPeerID() const { return mRegisteredId; }                               // 0x82EB6CA0

    static void SaveRecipes(void **serialized, unsigned int *serializedSize, EA::Allocator::ICoreAllocator *allocator);

    static bool LoadRecipes(const void *serialized, unsigned int serializedSize, eastl::fixed_map<__int64,CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &loaded);

    static void GetLoadedRecipes(eastl::fixed_map<__int64,CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &loaded);

protected:
    virtual void LoadImpl() = 0;

    virtual void LoadCompleteImpl() = 0;

    virtual void ApplyAttributesImpl(int) = 0;

    void LoadSchemaFromFile(const char *schemaName, const CharacterSchema::Category category, xcore::MemCategoryID memCategory);

    void LoadSchemaFromByteStream(const char *schemaName, Sk8::ByteStream &bs, xcore::MemCategoryID memCategory);

    void CreateRecipeByComponentModelAndMaterialVariant(CharacterSchema *baseSchema, const char *name, const xcore::xmap<Util::PooledString,eastl::pair<assman::cAssetID,assman::cAssetID>,38,0,eastl::less<Util::PooledString> > &assets, CharacterSchema::tInstanceCloneType cloneType);

private:
    virtual void OnComplete(assman::cAssetID assetId);

    void UnloadRecipe();

    // The barrier comes before the read and after the write, so state changes are seen in order
    // by the loading thread and the asset callback.
    CharacterRecipeLoader::State GetState() const { __lwsync(); return mState; }     // 0x827EE878
    void SetState(CharacterRecipeLoader::State state) { mState = state; __lwsync(); } // 0x82EB6CB0
};

extern eastl::fixed_vector<CharacterRecipeLoader *,14,1,eastl::allocator> gRecipeLoaders;
extern EA::Thread::Mutex gRecipeLoadersMutex;

} // namespace Schema

#endif // RECIPES_CHARACTERRECIPELOADER_H
