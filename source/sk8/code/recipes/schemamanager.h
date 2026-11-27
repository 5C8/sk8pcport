// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Schema manager: loads, replaces and unloads character schemas and their assets.

#ifndef RECIPES_SCHEMAMANAGER_H
#define RECIPES_SCHEMAMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assets/presassetloader.h"
#include "EASTL/list.h"
#include "EASTL/map.h"
#include "EASTL/vector.h"
#include "eathread/eathread_mutex.h"
#include "recipes/characterschema.h"
#include "scaffold/core/memory/memcategories.h"
#include "eathread/eathread_semaphore.h"
#include "eathread/eathread_thread.h"
#include "recipes/hat_types.h"
#include "recipes/recipedefs.h"
namespace assman {

class cAssetRequestCallback;

} // namespace assman

namespace Sk8 {

class ByteStream;

} // namespace Sk8

namespace xcore {

class ASyncLoadOp;

} // namespace xcore

class cArena;

/// Loads character schemas (Schema::CharacterSchema: a character's parts, models, materials and
/// textures, from XML or binary data), loads and texture-stamps their assets, replaces and unloads
/// them. Each operation is a Request that Update steps through RequestState; parsing and texture
/// stamping run on a background thread.
class SchemaManager
{
public:
    /// Asset loader for the arenas a schema's assets live in: AssetAdded hands the loaded arena to
    /// SchemaManager::RegArena, AssetMissing reports it to SchemaManager::MissingArena.
    class cArenaForSchemaLoader : public cPresAssetLoader
    {
    public:
        // 0x82ECC8A8
        cArenaForSchemaLoader() : cPresAssetLoader(256)
        {
        }

    protected:
        virtual void AssetAdded(assman::cAssetID assetID);

        virtual void AssetMissing(assman::cAssetID assetID);
    };

    typedef eastl::map<Util::PooledString,Util::PooledString,eastl::less<Util::PooledString>,eastl::allocator> UserDataMap;
    /// User data of one schema slot, passed to the SchemaUserDataCallback: the slot name, its model
    /// and material variant assets and the slot's key/value pairs.
    struct tUserData
    {
        Util::PooledString mSlot;
        assman::cAssetID mModel;
        assman::cAssetID mMaterialVariant;
        eastl::map<Util::PooledString,Util::PooledString,eastl::less<Util::PooledString>,eastl::allocator> mKeyVals;
    };

    typedef void (*SchemaUserDataCallback)(SchemaManager::tUserData &);
    typedef void (*OperationCompleteCallback)();
    /// Steps of a Request: loading (file, binary or XML parse, assets, texture stamping), replacing
    /// and unloading, up to RequestState_Done.
    enum RequestState
    {
        RequestState_Undefined = 0,
        RequestState_LoadSchemaFromFile = 1,
        RequestState_BinaryLoading = 2,
        RequestState_BinaryLoaded = 3,
        RequestState_BinaryParsing = 4,
        RequestState_BinaryParsed = 5,
        RequestState_XMLLoading = 6,
        RequestState_XMLGraveyardLoading = 7,
        RequestState_XMLLoaded = 8,
        RequestState_XMLParsing = 9,
        RequestState_XMLParsed = 10,
        RequestState_SchemaLoaded = 11,
        RequestState_AssetLoadRequested = 12,
        RequestState_AssetLoading = 13,
        RequestState_AssetLoaded = 14,
        RequestState_TextureStamping = 15,
        RequestState_TextureStamped = 16,
        RequestState_FinalizeStructure = 17,
        RequestState_AssetsReady = 18,
        RequestState_ReplaceRequested = 19,
        RequestState_ReplaceTextureStamping = 20,
        RequestState_ReplaceTextureStamped = 21,
        RequestState_ReplaceTextureNotifyOfChanges = 22,
        RequestState_ReplaceWaitingAfterNotification = 23,
        RequestState_Replaced = 24,
        RequestState_UnloadRequested = 25,
        RequestState_UnloadWaitingAfterNotification = 26,
        RequestState_Unload = 27,
        RequestState_UnloadWaitingOnArenaUnload = 28,
        RequestState_UnloadArenaUnloaded = 29,
        RequestState_UnloadWaitingOnGarbageCollection = 30,
        RequestState_UnloadComplete = 31,
        RequestState_Done = 32,
    };

    typedef unsigned int RequestID;
    /// One queued schema operation (load, replace or unload): its state, the schema, its asset and
    /// name, and the callbacks to run when it gets there.
    class Request
    {
    public:
        SchemaManager::RequestState state;
        const unsigned int ID;
        Schema::CharacterSchema *schema;
        assman::cAssetID schemaAssetID;
        Util::PooledString schemaName;
        Schema::CharacterSchema::Category category;
        xcore::MemCategoryID memCategory;
        assman::cAssetRequestCallback *schemaLoadedCallback;
        assman::cAssetRequestCallback *assetsLoadedCallback;
        void (*userDataCallback)(SchemaManager::tUserData &);
        char *XMLData;
        unsigned int XMLDataSize;
        xcore::ASyncLoadOp *XMLAsyncLoadOp;
        Schema::CharacterSchema::tInstanceCloneType cloneType;
        Schema::CharacterSchema *replaceWith;
        void (*replaceCompleteCB)();
        assman::cAssetRequestCallback *unloadedCallback;
        unsigned int garbageCollectStamp;
    private:
        static unsigned int currentRequestID;

    public:
        /// Takes the next request ID; everything else empty.
        // 0x82EC2CE0
        Request()
            : state(RequestState_Undefined)
            , ID(currentRequestID++)
            , schema(NULL)
            , schemaAssetID(assman::kNullAssetID)
            , schemaName("")
            , category(Schema::CharacterSchema::Category_Undefined)
            , memCategory(kMemCategory_CharUnknown)
            , schemaLoadedCallback(NULL)
            , assetsLoadedCallback(NULL)
            , userDataCallback(NULL)
            , XMLData(NULL)
            , XMLDataSize(0)
            , XMLAsyncLoadOp(NULL)
            , cloneType(Schema::CharacterSchema::CloneType_NoClone)
            , replaceWith(NULL)
            , replaceCompleteCB(NULL)
            , unloadedCallback(NULL)
            , garbageCollectStamp(0)
        {
        }

        // 0x82EC2DC8 (only schemaName's destructor: releases the pooled string)
        ~Request()
        {
        }
    };

    typedef eastl::list<SchemaManager::Request *,eastl::allocator> Requests;
    /// Work item for the background thread: parse a schema's XML or binary data, or stamp its
    /// textures for a load or a replace, on behalf of the request correspondingSchemaManagerRequestID.
    struct tBackgroundThreadRequest
    {
        enum BackgroundThreadRequestType
        {
            BackgroundThreadRequestType_ParseXML = 0,
            BackgroundThreadRequestType_ParseBinary = 1,
            BackgroundThreadRequestType_StampTexturesForLoad = 2,
            BackgroundThreadRequestType_StampTexturesForReplace = 3,
        };

        SchemaManager::tBackgroundThreadRequest::BackgroundThreadRequestType type;
        unsigned int correspondingSchemaManagerRequestID;
        char *Data;
        unsigned int DataSize;
        void (*userDataCallback)(SchemaManager::tUserData &);
        Schema::CharacterSchema::tInstanceCloneType cloneType;
        Schema::CharacterSchema *schema;
    };

    typedef eastl::vector<SchemaManager::tBackgroundThreadRequest,eastl::allocator> RequestVector;
    typedef xcore::xvector<Schema::CharacterSchema *,38,0> LoadedSchemas;
private:
    eastl::list<SchemaManager::Request *,eastl::allocator> mRequests;
    EA::Thread::Mutex mRequestsMutex;
    eastl::vector<SchemaManager::tBackgroundThreadRequest,eastl::allocator> mBackgroundThreadRequestVector;
    EA::Thread::Mutex mBackgroundThreadRequestMutex;
    EA::Thread::Semaphore mBackgroundThreadSemaphore;
    EA::Thread::Thread mBackgroundThread;
    static EA::Thread::AtomicInt<unsigned int> mTerminateThread;
    SchemaManager::cArenaForSchemaLoader mArenaLoader;
    assman::cAssetID missingModelArenaAssetId;
    assman::cAssetID missingModelTInstanceAssetId;
    xcore::xvector<Schema::CharacterSchema *,38,0> mLoadedSchemas;
    friend class Schema::CharacterSchema;  // its arena loads (LoadArena, UnloadArena) and TrackLoadedRecipe
public:
    SchemaManager();

    ~SchemaManager();

    void DEBUG_LoadMissingModel();

    void DEBUG_UnloadMissingModel();

    void LoadSchemaFromFile(const char *schemaName, const Schema::CharacterSchema::Category category, assman::cAssetRequestCallback *schemaLoadedCallback, assman::cAssetRequestCallback *assetsLoadedCallback, xcore::MemCategoryID memCategory, void (*userDataCallback)(SchemaManager::tUserData &), Schema::CharacterSchema::tInstanceCloneType cloneType);

    assman::cAssetID LoadSchemaFromByteStream(const char *schemaName, Sk8::ByteStream &bs, assman::cAssetRequestCallback *assetsLoadedCallback, xcore::MemCategoryID memCategory);

    void LoadSchemaAssets(Schema::CharacterSchema *schema, assman::cAssetRequestCallback *assetsLoadedCallback, xcore::MemCategoryID memCategory);

    void RequestReplace(Schema::CharacterSchema *target, Schema::CharacterSchema *replaceWith, void (*cb)());

    void RequestUnload(Schema::CharacterSchema *recipe, assman::cAssetRequestCallback *unloadedCallback);

    bool IsPendingRequests();

    void SyncPendingRequests();

    void Update();

    void AddtInstance(assman::cAssetID assetID, const char *category);

    void RegArena(assman::cAssetID assetID, cArena *arena);

    void MissingArena(assman::cAssetID assetID);

    void UpdateRequestState(const unsigned int requestID, const SchemaManager::RequestState state);

    void UpdateRequestSchema(const unsigned int requestID, Schema::CharacterSchema *schema);

    void UpdateFrontRequestState(const SchemaManager::RequestState state);

    void UpdateFrontRequestSchema(Schema::CharacterSchema *schema);

    void RenderStats();

    // 0x82EB68C0
    assman::cAssetID GetMissingModelTInstance()
    {
        return missingModelTInstanceAssetId;
    }

private:
    void AddRequest(SchemaManager::Request *request);

    void UpdateRequest(SchemaManager::Request *request);

    void TrackLoadedRecipe(Schema::CharacterSchema *recipe);

    void TrackUnloadedRecipe(Schema::CharacterSchema *recipe);

    void AddBackgroundRequest(SchemaManager::tBackgroundThreadRequest &request);

    static int BackgroundThread(void *context);

    void LoadArena(assman::cAssetID assetID, const xcore::MemCategoryID memCategory);

    void LoadArena(const char *filename, assman::cAssetID assetID, const xcore::MemCategoryID memCategory);

    void UnloadArena(assman::cAssetID assetID);

    void FixPathForBigFile(const char *in, char *out);
};

#endif // RECIPES_SCHEMAMANAGER_H
