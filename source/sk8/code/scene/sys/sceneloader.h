// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The scene loader: loads each NIS scene's characters and animation databases before the scene plays.

#ifndef SCENE_SYS_SCENELOADER_H
#define SCENE_SYS_SCENELOADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iaddloader.h"
#include "scenetypes.h"
#include "assman/assetloader.h"
#include "EASTL/hash_map.h"
#include "EASTL/list.h"
#include "EASTL/vector.h"
#include "scene/isceneloader.h"
#include "xcore/impl/print.h"

namespace xcore {

class ASyncLoadOp;

} // namespace xcore

namespace Sk8 {
namespace Scene {

/// Something a scene loads (a character or an animation database), updated until it is loaded.
class ILoader
{
public:
    ILoader() { }                                       // 0x82F542A0
    virtual ~ILoader() { }                              // 0x82F542B8
    virtual eLoaderType GetType() = 0;
    virtual bool IsLoaded() = 0;
    virtual void Load() = 0;
    virtual void Unload() = 0;
    virtual void Update() = 0;
};
/// Asset request callback of a scene character: keeps the loaded character's asset ID and signals completion.
class CharacterAssetsLoaded : public assman::cAssetRequestCallback
{
public:
    CharacterAssetsLoaded() : mAssetID(assman::kInvalidAssetID), mComplete(false) { }      // 0x82F54330

    bool IsDone() const { return mComplete; }           // 0x82F54360
    void Reset() { mComplete = false; }                 // 0x82F54370
    assman::cAssetID GetID() const { return mAssetID; } // 0x82F54380
private:
    virtual void OnComplete(assman::cAssetID assetID)   // 0x82F58E38
    {
        // A request that failed completes with the null asset ID: report it, but still record the ID
        // and signal completion so the loader does not wait forever.
        if (assetID == assman::kNullAssetID)
        {
            XCORE_PRINT("Scene", "[Scene] Scene character load failure.\n");
        }

        mAssetID = assetID;
        mComplete = true;
    }

    assman::cAssetID mAssetID;
    volatile bool mComplete;
};

/// Loads a scene character: its character schema (by name and category) and the schema's assets.
class SceneCharacterLoader : public ILoader
{
public:
    SceneCharacterLoader(const char *schemaName, Schema::CharacterSchema::Category category);

    virtual ~SceneCharacterLoader();

    virtual eLoaderType GetType() { return LOADER_TYPE_SCENE_CHARACTER; }               // 0x82F67458

    virtual bool IsLoaded();
    virtual void Load();
    virtual void Unload();
    virtual void Update();
    const char *GetSchemaName() { return mSchemaName.c_str(); }                         // 0x82F58F38
    assman::cAssetID GetSchemaAssetID() { return mCharacterAssestsLoaded.GetID(); }     // 0x82F543A8
private:
    eastl::basic_string<char,xcore::eastl_alloc<39> > mSchemaName;
    Schema::CharacterSchema::Category mCategory;
    bool mFoundLoaded;
    bool mError;
    CharacterAssetsLoaded mCharacterAssestsLoaded;
};
/// Loads a scene character animation database file asynchronously.
class SceneCharacterAnimLoader : public ILoader
{
public:
    SceneCharacterAnimLoader(const char *animDBName);
    virtual ~SceneCharacterAnimLoader();
    virtual eLoaderType GetType() { return LOADER_TYPE_SCENE_CHARACTER_ANIM; }          // 0x82F674F0

    virtual bool IsLoaded();
    virtual void Load();
    virtual void Unload();
    virtual void Update();
    const char *GetAnimDBName() { return mAnimDBName.c_str(); }                         // 0x82F58F48
    void *GetDataPtr() { return mData; }                                                // 0x82F543B8

private:
    eastl::basic_string<char,xcore::eastl_alloc<39> > mAnimDBName;
    xcore::ASyncLoadOp *mAsyncOp;
    void *mData;
    unsigned int mDataSize;
    bool mComplete;
};

/// Pool of loaded animation databases (the trick book's animation viewer): loads the latest requested one
/// and keeps up to mMaxPoolItems loaded.
class AnimPoolLoader : public IAnimPoolLoader
{
    typedef eastl::list<SceneCharacterAnimLoader *,xcore::eastl_alloc<39> > LoadedPoolItems_t;
    const unsigned int mMaxPoolItems;
    bool mIsRunning;
    eastl::basic_string<char,xcore::eastl_alloc<39> > mCurRequestName;
    eastl::basic_string<char,xcore::eastl_alloc<39> > mCurViewingName;
    SceneCharacterAnimLoader *mCurLoading;
    SceneCharacterAnimLoader *mCurViewing;
    eastl::list<SceneCharacterAnimLoader *,xcore::eastl_alloc<39> > mLoadedPoolItems;

public:
    AnimPoolLoader();

    virtual ~AnimPoolLoader();

    bool IsRunning();

    void *GetData(const char *animDBName);

    virtual void Init();

    virtual void Purge();

    virtual void RequestAnim(const char *animName);

    virtual bool GetViewingAnimName(char *viewAnimDBName, char *viewAnimPlayName, unsigned int maxNameLength);

    void Update();

private:
    eastl::basic_string<char,xcore::eastl_alloc<39> > MakeAnimDBName(const char *animName);

    void AddToLoadedPool(SceneCharacterAnimLoader *loader);

    void StartLoading(const char *animName);

    void SetViewing(const char *animName, SceneCharacterAnimLoader *loader);

    void ProcessLatestRequest();
};

/// The scene loader: the loaders (characters, animation databases) each scene registered, loaded on request
/// one scene at a time, plus the animation pool.
class SceneLoader : public ISceneLoader, private IAddLoader
{
    typedef eastl::vector<ILoader *,xcore::eastl_alloc<39> > Loaders_t;
    typedef eastl::hash_map<unsigned int,eastl::vector<ILoader *,xcore::eastl_alloc<39> > *,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,xcore::eastl_alloc<39>,0> IDToLoadersMap_t;
public:
    /// The scene being loaded and the index of its next loader.
    struct CurrentLoad_t
    {
        bool mInProgress;
        unsigned int mSceneHash;
        unsigned int mCurrentIndex;
    };

private:
    eastl::hash_map<unsigned int,eastl::vector<ILoader *,xcore::eastl_alloc<39> > *,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,xcore::eastl_alloc<39>,0> mIDToLoadersMap;
    SceneLoader::CurrentLoad_t mCurrentSceneLoad;
    void (*mCurrentCallback)(unsigned int);
    AnimPoolLoader mAnimPoolLoader;

public:
    SceneLoader();

    virtual ~SceneLoader();

    virtual bool IsLoaded(unsigned int sceneHash);

    virtual SceneError Load(unsigned int sceneHash);

    virtual SceneError LoadAndCallback(unsigned int sceneHash, void (*callback)(unsigned int));

    virtual SceneError Unload(unsigned int sceneHash);

    virtual IAnimPoolLoader *GetAnimPoolLoader();

    virtual void AddSceneCharacterLoader(unsigned int sceneHash, const char *schemaName, const Schema::CharacterSchema::Category category);

    virtual void AddSceneCharacterAnimLoader(unsigned int sceneHash, const char *animDBName);

    void Init();

    void Purge();

    void Update();

    void *GetAnimLoaderData(const char *animDBName);

    assman::cAssetID GetSchemaAssetID(unsigned int sceneHash, const char *schemaName);

private:
    eastl::vector<ILoader *,xcore::eastl_alloc<39> > *GetLoadersForScene(unsigned int sceneHash);

    void LoadComplete();
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SYS_SCENELOADER_H
