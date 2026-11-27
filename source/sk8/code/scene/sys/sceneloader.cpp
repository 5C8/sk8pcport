// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::SceneLoader: loads each NIS scene's characters and animation databases before it
/// plays, plus the trickbook's pool of animation databases.

#include "sceneloader.h"

#include "scenebindirectory.h"
#include "scenemanagerimpl.h"
#include "assets/gameassetmanager.h"
#include "recipes/schemamanager.h"
#include "scene/isceneplayer.h"
#include "scene/scenemanager.h"
#include "xcore/impl/fileloader.h"

typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > SceneManagerSingleton;
typedef SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> > SchemaManagerSingleton;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > FileLoaderSingleton;
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorSingleton;

namespace Sk8 {
namespace Scene {

// 0x82F6DC50
SceneCharacterLoader::SceneCharacterLoader(const char *schemaName, Schema::CharacterSchema::Category category)
: mSchemaName(schemaName), mCategory(category), mFoundLoaded(false), mError(false)
{
}

// 0x82F673C0
SceneCharacterLoader::~SceneCharacterLoader()
{
}

#line 22
// 0x82F59458
bool SceneCharacterLoader::IsLoaded()
{
    if (!mFoundLoaded && mCharacterAssestsLoaded.IsDone())
    {
        XCORE_PRINT("Scene", "[Scene] Scene character schema %s load complete\n", mSchemaName.c_str());
        mFoundLoaded = true;
    }

    // A loader that could not load anything counts as loaded, so the scene does not wait for it.
    if (mError)
    {
        return true;
    }
    return mCharacterAssestsLoaded.IsDone();
}

/// Starts loading the character schema and its assets. "current_player" is the player's own
/// skater, which is already loaded: it is flagged as an error so the loader never waits for it.
#line 40
// 0x82F5CDC8
void SceneCharacterLoader::Load()
{
    if (rw::core::stdc::StringCompare(mSchemaName.c_str(), "current_player") == 0)
    {
        mCharacterAssestsLoaded.Reset();
        mFoundLoaded = false;
        mError = true;
    }
    else
    {
        XCORE_PRINT("Scene", "[Scene] Scene character schema %s load started\n", mSchemaName.c_str());
        const bool cloneOn = SceneManagerSingleton::Get().Player()->IsCharacterCloneOn();
        SchemaManagerSingleton::Get().LoadSchemaFromFile(mSchemaName.c_str(), mCategory, NULL, &mCharacterAssestsLoaded, kMemCategory_CharMarquee, NULL,
            cloneOn ? Schema::CharacterSchema::CloneType_EverythingButBlendTargetsClone : Schema::CharacterSchema::CloneType_NoClone);
    }
}




/// Requests the unload of the loaded character schema (when there is one).
// 0x82F5CF38
void SceneCharacterLoader::Unload()
{
    if (!mError)
    {
        Schema::CharacterSchema *schema = GameAssetManagerSingleton::Get().GetRegistryObject<Schema::CharacterSchema>(mCharacterAssestsLoaded.GetID());
        if (schema != NULL)
        {
            SchemaManagerSingleton::Get().RequestUnload(schema, NULL);

            XCORE_PRINT("Scene", "[Scene] Scene character schema %s unloaded\n", mSchemaName.c_str());
        }
        else
        {
            XCORE_PRINT("Scene", "[Scene] Scene character schema %s unloaded but no recipe\n", mSchemaName.c_str());
        }
    }

    mCharacterAssestsLoaded.Reset();
    mFoundLoaded = false;
}

// 0x82F56D08
void SceneCharacterLoader::Update()
{
}


// 0x82F6DCD8
SceneCharacterAnimLoader::SceneCharacterAnimLoader(const char *animDBName)
: mAnimDBName(animDBName), mAsyncOp(NULL), mData(NULL), mDataSize(0), mComplete(false)
{
}

// 0x82F67468
SceneCharacterAnimLoader::~SceneCharacterAnimLoader()
{
}

// 0x82F56D10
bool SceneCharacterAnimLoader::IsLoaded()
{
    return mComplete;
}

/// Starts the asynchronous load of data\<animation database>.
#line 104
// 0x82F6DD60
void SceneCharacterAnimLoader::Load()
{
    XCORE_PRINT("Scene", "[Scene] Scene character anim %s load started\n", mAnimDBName.c_str());
    XCORE_ASSERT(mData == NULL);
    XCORE_ASSERT(mAsyncOp == NULL);
    eastl::basic_string<char, xcore::eastl_alloc<39> > fullPath("data\\");
    fullPath += mAnimDBName.c_str();
    xcore::XAllocator &xallocator = XAllocatorSingleton::Get();
    xcore::FileLoader &fileLoader = FileLoaderSingleton::Get();
    mAsyncOp = fileLoader.ASyncLoad(fullPath.c_str(), EA::Allocator::MEM_PERM, 16, NULL, &xallocator.GetCoreAllocator(kMemCategory_Scene), 0);
}

/// Frees the loaded animation database.
#line 114
// 0x82F5D088
void SceneCharacterAnimLoader::Unload()
{
    if (mData != NULL)
    {
        xcore::Allocator *allocator = &XAllocatorSingleton::Get().GetCoreAllocator(kMemCategory_Scene);
        XCORE_ASSERT(allocator);
        allocator->Free(mData, 0);
        mData = NULL;
        mAsyncOp = NULL;
        mComplete = false;
        XCORE_PRINT("Scene", "[Scene] Scene character anim %s unloaded\n", mAnimDBName.c_str());
    }
}

/// Polls the asynchronous load: once it has finished (loaded, failed or cancelled) the loader
/// counts as loaded; only a successful load keeps the data.
#line 128
// 0x82F59508
void SceneCharacterAnimLoader::Update()
{
    if (mAsyncOp != NULL)
    {
        switch (mAsyncOp->GetStatus())
        {
            case xcore::kASyncLoadStatus_Failed:







                XCORE_PRINT("Scene", "[Scene] Scene character anim %s load failed\n", mAnimDBName.c_str());
                mAsyncOp->Release(NULL, NULL);
                mAsyncOp = NULL;
                mComplete = true;
                break;

            case xcore::kASyncLoadStatus_Complete:
                mAsyncOp->Release(&mData, &mDataSize);

                XCORE_PRINT("Scene", "[Scene] Scene character anim %s load complete 0x%08x %d\n", mAnimDBName.c_str(), mData, mDataSize);
                XCORE_ASSERT(mData != NULL);
                XCORE_ASSERT(mDataSize != 0);
                mAsyncOp = NULL;
                mComplete = true;
                break;

            case xcore::kASyncLoadStatus_Cancelled:

                XCORE_PRINT("Scene", "[Scene] Scene character anim %s load cancelled\n", mAnimDBName.c_str());
                mAsyncOp->Release(NULL, NULL);
                mAsyncOp = NULL;
                mComplete = true;
                break;

            default:
                break;
        }
    }
}

enum
{
    /// Number of animation databases the animation pool keeps loaded.
    kAnimPoolMaxItems = 8
};

// 0x82F6B440
AnimPoolLoader::AnimPoolLoader()
: mMaxPoolItems(kAnimPoolMaxItems), mIsRunning(false), mCurLoading(NULL), mCurViewing(NULL)
{
}

// 0x82F67508
AnimPoolLoader::~AnimPoolLoader()
{
}

// 0x82F56D20
bool AnimPoolLoader::IsRunning()
{
    return mIsRunning;
}

/// The data of the animation database being viewed, if it is animDBName (else NULL).
// 0x82F596A8
void *AnimPoolLoader::GetData(const char *animDBName)
{
    void *data = NULL;
    if (mCurViewing != NULL && rw::core::stdc::StringCompare(mCurViewing->GetAnimDBName(), animDBName) == 0)
    {
        data = mCurViewing->GetDataPtr();
    }
    return data;
}









// 0x82F56D30
void AnimPoolLoader::Init()
{
    XCORE_PRINT("Scene", "[Scene] AnimPoolLoader::Init\n");
    mCurLoading = NULL;
    mCurViewing = NULL;
    mIsRunning = true;
}

/// Unloads and deletes every pooled animation database and forgets the request and the viewed
/// animation. A load in progress (mCurLoading) is deleted by Update once it finishes.
#line 224
// 0x82F6B558
void AnimPoolLoader::Purge()
{
    mIsRunning = false;
    XCORE_PRINT("Scene", "[Scene] AnimPoolLoader::Purge\n");
    for (LoadedPoolItems_t::iterator iter = mLoadedPoolItems.begin(); iter != mLoadedPoolItems.end(); ++iter)
    {
        SceneCharacterAnimLoader *loader = *iter;
        loader->Unload();
        delete loader;
    }
    mLoadedPoolItems.erase(mLoadedPoolItems.begin(), mLoadedPoolItems.end());
    mCurRequestName.clear();
    mCurViewingName.clear();
    if (mCurViewing != NULL)
    {
        mCurViewing = NULL;
    }
}





/// The animation database file of a trickbook animation: "scene/anim/<animName>" with the 'A' of
/// the animation's take suffix ("A01_0") turned into 'S', plus "1.abin".
// 0x82F6B6A0
eastl::basic_string<char, xcore::eastl_alloc<39> > AnimPoolLoader::MakeAnimDBName(const char *animName)
{
    eastl::basic_string<char, xcore::eastl_alloc<39> > animDBName;
    if (animName != NULL && animName[0] > 0)
    {
        animDBName = "scene/anim/";
        animDBName += animName;
        animDBName[animDBName.length() - 5] = 'S';
        animDBName += "1.abin";
        return animDBName;
    }
    else
    {
        animDBName = "invalid_anim_name";
        return animDBName;
    }
}

/// Adds a loaded animation database to the pool. A full pool first drops the first database that
/// is not the one being viewed; when every pooled database is the viewed one, the new one is
/// unloaded and deleted instead.
#line 269
// 0x82F6DF60
void AnimPoolLoader::AddToLoadedPool(SceneCharacterAnimLoader *loader)
{
    if (mLoadedPoolItems.size() >= mMaxPoolItems)
    {
        const eastl::basic_string<char, xcore::eastl_alloc<39> > viewingAnimDBName = MakeAnimDBName(mCurViewingName.c_str());
        bool found = false;
        SceneCharacterAnimLoader *oldLoader = NULL;
        LoadedPoolItems_t::iterator iter;
        for (iter = mLoadedPoolItems.begin(); iter != mLoadedPoolItems.end(); ++iter)
        {
            oldLoader = *iter;
            if (!(viewingAnimDBName == oldLoader->GetAnimDBName()))
            {
                found = true;
                break;
            }
        }

        if (found)
        {
            XCORE_PRINT("Scene", "[Scene] AnimPoolLoader - loaded pool removed %s\n", oldLoader->GetAnimDBName());
            mLoadedPoolItems.erase(iter);
            oldLoader->Unload();
            delete oldLoader;

            XCORE_PRINT("Scene", "[Scene] AnimPoolLoader - loaded pool added %s\n", loader->GetAnimDBName());
            mLoadedPoolItems.push_back(loader);
        }
        else
        {
            XCORE_PRINT("Scene", "[Scene] AnimPoolLoader - loaded pool could not do removal to add %s\n", loader->GetAnimDBName());
            loader->Unload();
            delete loader;
        }
    }
    else
    {
        XCORE_PRINT("Scene", "[Scene] AnimPoolLoader - loaded pool added %s\n", loader->GetAnimDBName());
        mLoadedPoolItems.push_back(loader);
    }
}

/// Creates the loader of animName's animation database and starts loading it (one load at a time).
#line 311
// 0x82F6E300
void AnimPoolLoader::StartLoading(const char *animName)
{
    if (animName != NULL)
    {
        XCORE_ASSERT_MSG(mCurLoading == NULL, "AnimPoolLoader - if we are already loading we can't start loading %s\n", animName);
        if (mCurLoading == NULL)
        {
            XCORE_PRINT("Scene", "[Scene] AnimPoolLoader - starting load for %s\n", animName);
            const eastl::basic_string<char, xcore::eastl_alloc<39> > animDBName = MakeAnimDBName(animName);
            mCurLoading = new (kMemCategory_Scene, "SceneCharacterAnim", EA::Allocator::MEM_PERM) SceneCharacterAnimLoader(animDBName.c_str());
            mCurLoading->Load();
        }
    }
}

#line 326
// 0x82F6B890
void AnimPoolLoader::SetViewing(const char *animName, SceneCharacterAnimLoader *loader)
{
    XCORE_PRINT("Scene", "[Scene] AnimPoolLoader::SetViewing %s\n", animName);
    mCurViewingName = animName;
    mCurViewing = loader;
}

/// Makes animName the latest request; Update loads it once nothing else is loading.
#line 333
// 0x82F6E448
void AnimPoolLoader::RequestAnim(const char *animName)
{
    if (animName == NULL)
    {
        XCORE_PRINT("Scene", "[Scene] AnimPoolLoader::RequestAnim was passed null pointer\n");
        return;
    }

    if (eastl::basic_string<char, xcore::eastl_alloc<39> >("") == animName)
    {
        XCORE_PRINT("Scene", "[Scene] AnimPoolLoader::RequestAnim was passed empty string\n");
        return;
    }

    if (mCurRequestName == animName)
    {
        XCORE_PRINT("Scene", "[Scene] AnimPoolLoader::RequestAnim already the current request\n");
        return;
    }

    XCORE_PRINT("Scene", "[Scene] AnimPoolLoader::RequestAnim %s\n", animName);
    mCurRequestName = animName;
}

/// Acts on a request that is not the viewed animation yet: a pooled database becomes the viewed
/// one at once, any other starts loading.
// 0x82F6E638
void AnimPoolLoader::ProcessLatestRequest()
{
    if (mCurRequestName != mCurViewingName)
    {
        const eastl::basic_string<char, xcore::eastl_alloc<39> > animDBName = MakeAnimDBName(mCurRequestName.c_str());
        bool found = false;
        SceneCharacterAnimLoader *loader = NULL;
        for (LoadedPoolItems_t::iterator iter = mLoadedPoolItems.begin(); iter != mLoadedPoolItems.end(); ++iter)
        {
            loader = *iter;
            if (animDBName == loader->GetAnimDBName())
            {
                found = true;
                break;
            }
        }

        if (found)
        {










            XCORE_PRINT("Scene", "[Scene] AnimPoolLoader - loaded pool has request, so it is set to viewing %s\n", mCurRequestName.c_str());
            SetViewing(mCurRequestName.c_str(), loader);
        }
        else
        {



            XCORE_PRINT("Scene", "[Scene] AnimPoolLoader - load started for request %s\n", mCurRequestName.c_str());
            StartLoading(mCurRequestName.c_str());
        }
    }
}

/// Copies the viewed animation's name and its animation database name (false: nothing viewed).
// 0x82F6B938
bool AnimPoolLoader::GetViewingAnimName(char *viewAnimDBName, char *viewAnimPlayName, unsigned int maxNameLength)
{
    bool result = false;
    if (mCurViewing != NULL)
    {
        rw::core::stdc::StringnCopy(viewAnimPlayName, mCurViewingName.c_str(), maxNameLength);
        rw::core::stdc::StringnCopy(viewAnimDBName, MakeAnimDBName(mCurViewingName.c_str()).c_str(), maxNameLength);
        result = true;
    }
    return result;
}

/// Updates the load in progress; a finished load joins the pool (or is deleted when it failed or
/// the pool was purged meanwhile). Without a load in progress, processes the latest request.
#line 415
// 0x82F6E9E0
void AnimPoolLoader::Update()
{
    if (mCurLoading != NULL)
    {
        if (mCurLoading->IsLoaded())
        {
            if (mIsRunning && mCurLoading->GetDataPtr() != NULL)
            {


                XCORE_PRINT("Scene", "[Scene] AnimPoolLoader - load success for %s\n", mCurLoading->GetAnimDBName());
                AddToLoadedPool(mCurLoading);
                mCurLoading = NULL;
            }
            else
            {
                if (mIsRunning)
                {
                    XCORE_PRINT("Scene", "[Scene] AnimPoolLoader - load failure for %s\n", mCurLoading->GetAnimDBName());
                }
                else
                {
                    XCORE_PRINT("Scene", "[Scene] AnimPoolLoader - not running so deleting last load for %s\n", mCurLoading->GetAnimDBName());
                }
                delete mCurLoading;
                mCurLoading = NULL;
            }
        }
        else
        {
            mCurLoading->Update();
        }
    }
    else
    {
        ProcessLatestRequest();
    }
}

/// Registers the loaders of every scene of the scene directory (Init).
// 0x82F7C588
SceneLoader::SceneLoader()
{
    mCurrentSceneLoad.mInProgress = false;
    mCurrentSceneLoad.mSceneHash = 0;
    mCurrentSceneLoad.mCurrentIndex = 0;
    mCurrentCallback = NULL;
    Init();
}

// 0x82F6EBE8
SceneLoader::~SceneLoader()
{
    Purge();
}

/// Whether every loader of the scene has loaded (a scene without loaders is loaded; the scene
/// being loaded is not).
// 0x82F67640
bool SceneLoader::IsLoaded(unsigned int sceneHash)
{
    bool loaded = false;
    if (!mCurrentSceneLoad.mInProgress || mCurrentSceneLoad.mSceneHash != sceneHash)
    {
        IDToLoadersMap_t::iterator iter;
        iter = mIDToLoadersMap.find(sceneHash);
        if (iter != mIDToLoadersMap.end())
        {
            Loaders_t *loaders = iter->second;
            for (Loaders_t::iterator loaderIter = loaders->begin(); loaderIter != loaders->end(); ++loaderIter)
            {
                loaded = (*loaderIter)->IsLoaded();
                if (!loaded)
                {
                    break;
                }
            }
        }
        else
        {
            loaded = true;
        }
    }
    return loaded;
}

/// Starts loading a scene: its loaders load one after the other (Update), each once the one
/// before it has loaded. Fails while another scene is loading.
// 0x82F67740
SceneError SceneLoader::Load(unsigned int sceneHash)
{
    SceneError error = SceneError::SCENE_ERROR_INVALID_STATE;
    if (!mCurrentSceneLoad.mInProgress)
    {
        mCurrentSceneLoad.mSceneHash = sceneHash;
        mCurrentSceneLoad.mInProgress = true;
        mCurrentSceneLoad.mCurrentIndex = 0;
        IDToLoadersMap_t::iterator iter;
        iter = mIDToLoadersMap.find(sceneHash);
        if (iter != mIDToLoadersMap.end())
        {
            iter->second->at(0)->Load();
        }
        error = SceneError::SCENE_ERROR_NONE;
    }
    else
    {
        error = SceneError::SCENE_ERROR_INVALID_STATE;












        XCORE_PRINT("Scene", "[Scene] Scene Load attempted while load already in progress 0x%08x\n", sceneHash);
    }
    return error;
}

/// Load, then calls callback with the scene hash once the scene has loaded.
// 0x82F56DB0
SceneError SceneLoader::LoadAndCallback(unsigned int sceneHash, void (*callbackFuncPtr)(unsigned int))
{
    SceneError error = Load(sceneHash);
    if (error.IsSuccess())
    {
        mCurrentCallback = callbackFuncPtr;
    }
    return error;
}

/// Unloads every loaded loader of a scene (not the scene being loaded).
// 0x82F67860
SceneError SceneLoader::Unload(unsigned int sceneHash)
{
    SceneError error = SceneError::SCENE_ERROR_INVALID_STATE;
    if (!mCurrentSceneLoad.mInProgress || mCurrentSceneLoad.mSceneHash != sceneHash)
    {
        IDToLoadersMap_t::iterator iter;
        iter = mIDToLoadersMap.find(sceneHash);
        if (iter != mIDToLoadersMap.end())
        {
            Loaders_t *loaders = iter->second;
            for (Loaders_t::iterator loaderIter = loaders->begin(); loaderIter != loaders->end(); ++loaderIter)
            {
                ILoader *loader = *loaderIter;
                if (loader->IsLoaded())
                {
                    loader->Unload();
                }
            }
        }
        error = SceneError::SCENE_ERROR_NONE;
    }
    return error;
}


/// Advances the scene load: updates the current loader until it has loaded, then starts the next;
/// after the last one the load completes. Without a scene load, updates the animation pool.
// 0x82F6ECD0
void SceneLoader::Update()
{
    if (mCurrentSceneLoad.mInProgress)
    {
        IDToLoadersMap_t::iterator iter;
        iter = mIDToLoadersMap.find(mCurrentSceneLoad.mSceneHash);
        if (iter != mIDToLoadersMap.end())
        {
            Loaders_t *loaders = iter->second;
            if (mCurrentSceneLoad.mCurrentIndex < loaders->size())
            {
                ILoader *loader = loaders->at(mCurrentSceneLoad.mCurrentIndex);
                if (loader->IsLoaded())
                {
                    ++mCurrentSceneLoad.mCurrentIndex;
                    if (mCurrentSceneLoad.mCurrentIndex < loaders->size())
                    {
                        loaders->at(mCurrentSceneLoad.mCurrentIndex)->Load();
                    }
                    else
                    {
                        LoadComplete();
                    }
                }
                else
                {
                    loader->Update();
                }
            }
        }
        else
        {
            LoadComplete();
        }
    }
    else
    {
        mAnimPoolLoader.Update();
    }
}


/// Ends the scene load and calls the LoadAndCallback callback, once.
// 0x82F56E08
void SceneLoader::LoadComplete()
{
    mCurrentSceneLoad.mInProgress = false;
    if (mCurrentCallback != NULL)
    {
        mCurrentCallback(mCurrentSceneLoad.mSceneHash);
        mCurrentCallback = NULL;
    }
}

/// Purges, then has the scene directory add the loaders of every scene (AddSceneCharacterLoader,
/// AddSceneCharacterAnimLoader).
// 0x82F6EE40
void SceneLoader::Init()
{
    Purge();
    mCurrentSceneLoad.mInProgress = false;
    mCurrentSceneLoad.mSceneHash = 0;
    mCurrentSceneLoad.mCurrentIndex = 0;
    mCurrentCallback = NULL;
    SceneBinDirectory *sceneDirectory = SceneManagerSingleton::Get().GetImpl()->Directory();
    const unsigned int sceneCount = sceneDirectory->GetSceneCount();
    for (unsigned int sceneIndex = 0; sceneIndex < sceneCount; ++sceneIndex)
    {
        sceneDirectory->AddLoaders(sceneDirectory->GetSceneHashFromIndex(sceneIndex), this);
    }
}

/// Deletes every scene's loaders and loader list.
// 0x82F6B9F0
void SceneLoader::Purge()
{
    XCORE_ASSERT(!mCurrentSceneLoad.mInProgress);
    IDToLoadersMap_t::iterator iter;
    for (iter = mIDToLoadersMap.begin(); iter != mIDToLoadersMap.end(); ++iter)
    {
        Loaders_t *loaders = iter->second;
        for (Loaders_t::iterator loaderIter = loaders->begin(); loaderIter != loaders->end(); ++loaderIter)
        {
            delete *loaderIter;
        }
        delete loaders;
    }
    mIDToLoadersMap.erase(mIDToLoadersMap.begin(), mIDToLoadersMap.end());
}


/// The data of an animation database: from the scenes' animation loaders, else from the
/// animation pool's viewed animation (NULL when neither has it).
// 0x82F6EF70
void *SceneLoader::GetAnimLoaderData(const char *animDBName)
{
    void *data = NULL;
    const eastl::basic_string<char, xcore::eastl_alloc<39> > strToCompare(animDBName);
    IDToLoadersMap_t::iterator iter;
    for (iter = mIDToLoadersMap.begin(); iter != mIDToLoadersMap.end(); ++iter)
    {
        Loaders_t *loaders = iter->second;
        for (Loaders_t::iterator loaderIter = loaders->begin(); loaderIter != loaders->end(); ++loaderIter)
        {
            ILoader *loader = *loaderIter;
            if (loader->GetType() == LOADER_TYPE_SCENE_CHARACTER_ANIM
                && static_cast<SceneCharacterAnimLoader *>(loader)->GetAnimDBName() == strToCompare)
            {
                data = static_cast<SceneCharacterAnimLoader *>(loader)->GetDataPtr();
                break;
            }
        }
    }

    if (data == NULL && mAnimPoolLoader.IsRunning())
    {
        data = mAnimPoolLoader.GetData(animDBName);
    }
    return data;
}





/// The asset ID of a scene character's schema (schema names compare without case), or
/// kInvalidAssetID.
// 0x82F7C6D8
assman::cAssetID SceneLoader::GetSchemaAssetID(unsigned int sceneHash, const char *schemaName)
{
    assman::cAssetID assetID = assman::kInvalidAssetID;
    Loaders_t *loaders = GetLoadersForScene(sceneHash);
    for (Loaders_t::iterator loaderIter = loaders->begin(); loaderIter != loaders->end(); ++loaderIter)
    {
        ILoader *loader = *loaderIter;
        if (loader->GetType() == LOADER_TYPE_SCENE_CHARACTER
            && rw::core::stdc::StringNoCaseCompare(static_cast<SceneCharacterLoader *>(loader)->GetSchemaName(), schemaName) == 0)
        {
            assetID = static_cast<SceneCharacterLoader *>(loader)->GetSchemaAssetID();
            break;
        }
    }
    return assetID;
}






// 0x82F56E78
IAnimPoolLoader *SceneLoader::GetAnimPoolLoader()
{
    return &mAnimPoolLoader;
}

/// The loader list of a scene, created (empty) on first use.
// 0x82F6F278
eastl::vector<ILoader *, xcore::eastl_alloc<39> > *SceneLoader::GetLoadersForScene(unsigned int sceneHash)
{
    IDToLoadersMap_t::iterator iter;
    iter = mIDToLoadersMap.find(sceneHash);
    if (iter != mIDToLoadersMap.end())
    {
        return iter->second;
    }

    Loaders_t *loaders = new (kMemCategory_Scene, "SceneCharacterLoader", EA::Allocator::MEM_PERM) Loaders_t;
    mIDToLoadersMap.insert(IDToLoadersMap_t::value_type(sceneHash, loaders));
    return loaders;
}

// 0x82F7D9A8
void SceneLoader::AddSceneCharacterLoader(unsigned int sceneHash, const char *schemaName, const Schema::CharacterSchema::Category category)
{
    Loaders_t *loaders = GetLoadersForScene(sceneHash);
    loaders->push_back(new (kMemCategory_Scene, "SceneCharacterLoader", EA::Allocator::MEM_PERM) SceneCharacterLoader(schemaName, category));
}

// 0x82F7DA70
void SceneLoader::AddSceneCharacterAnimLoader(unsigned int sceneHash, const char *animDBName)
{
    Loaders_t *loaders = GetLoadersForScene(sceneHash);
    loaders->push_back(new (kMemCategory_Scene, "SceneCharacterAnimLoader", EA::Allocator::MEM_PERM) SceneCharacterAnimLoader(animDBName));
}

} // namespace Scene
} // namespace Sk8
