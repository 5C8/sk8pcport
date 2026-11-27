// (c) Electronic Arts. All Rights Reserved.
/// \file
/// SchemaManager: queues and runs the schema load, replace and unload requests, parses schemas on a background thread.
#include "schemamanager.h"
#include "rw/core/xml/parser.h"
#include "schemareader.h"
#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "assman/asset.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgrecipeloaded.h"
#include "render/font/font.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "Util/ByteStream.h"
#include "xcore/impl/fileloader.h"
static assman::cAssetType kAssetType_Schema("Schema");


static cVarBoolRef kSchemaRenderStats("Debug_SchemaManager", "kSchemaRenderStats", "Render Schema Manager Stats", false, NULL);
static cVarBoolRef kSchemaLoadFromBinary("Debug_SchemaManager", "kSchemaLoadFromBinary", "Load Binary Schema Files", true, NULL);

/// The singleton's debug name (allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x8446DE74
template <>
const char *SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> >::sName = "Sk8::TheSchemaManager";

unsigned int SchemaManager::Request::currentRequestID;   // the ID the next request gets

namespace Sk8 {
// The game asset manager singleton, as the asserts below spell it.
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
} // namespace Sk8

typedef SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> > SchemaManagerSingleton;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorSingleton;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > FileLoaderSingleton;
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > FrontEndManagerSingleton;

/// Starts the background thread that parses schemas and stamps textures; the missing model's arena and
/// tInstance stand in for geometry that fails to load.
// 0x82EDAA28
#line 34
SchemaManager::SchemaManager()
    : mRequests(), mRequestsMutex(), mBackgroundThreadRequestVector(), mBackgroundThreadRequestMutex(), mBackgroundThreadSemaphore(), mBackgroundThread(), mArenaLoader(), missingModelArenaAssetId(), missingModelTInstanceAssetId(), mLoadedSchemas()
{


    missingModelArenaAssetId = assman::cAssetID("content/missing_model");
    missingModelTInstanceAssetId = assman::cAssetID(0xF62A2C7346FD7DB1ull);


    EA::Thread::ThreadParameters threadParms;
    threadParms.mpName = "schemamanager_thread";
    threadParms.mnPriority = 0;
    threadParms.mnProcessor = 5;
    mBackgroundThread.Begin(SchemaManager::BackgroundThread, this, &threadParms);
}

/// Stops the background thread (no request may be pending) and waits for it to finish.
// 0x82ECC978
#line 55
SchemaManager::~SchemaManager()
{
    XCORE_ASSERT(IsPendingRequests() == false);

    mTerminateThread.SetValue(1);
    mBackgroundThreadSemaphore.Post();
    while (mTerminateThread.GetValue() == 1)
        EA::Thread::ThreadSleep(1);    // the thread sets it back to 0 when it exits
}

/// Loads the missing model's arena (debug).
// 0x82EBFE00
#line 66
void SchemaManager::DEBUG_LoadMissingModel()
{

    LoadArena("data\\content/missing_model" ASSMANEX_ARENA_EXT, missingModelArenaAssetId, kMemCategory_CharUnknown);
}

/// Unloads the missing model's arena (debug).
// 0x82EBAA28
#line 75
void SchemaManager::DEBUG_UnloadMissingModel()
{
    UnloadArena(missingModelArenaAssetId);
}

/**
  \brief Runs the front request one step, then the next one too while it is still loading its file (the
         loads overlap the parsing of the front one); updates the arena loader.
*/
// 0x82EDC0F8
#line 88
void SchemaManager::Update()
{
    PROFILE_FUNCTION();

    mRequestsMutex.Lock();

    if (!mRequests.empty())
    {

        Request *frontRequest = mRequests.front();

        bool isUnloading = false;

        switch (frontRequest->state)
        {
            case RequestState_UnloadRequested:
            case RequestState_UnloadWaitingAfterNotification:
            case RequestState_Unload:
            case RequestState_UnloadWaitingOnArenaUnload:
            case RequestState_UnloadArenaUnloaded:
            case RequestState_UnloadWaitingOnGarbageCollection:
            case RequestState_UnloadComplete:
            case RequestState_Done:
                isUnloading = true;
                break;
            default:
                break;
        }

        UpdateRequest(frontRequest);

        // An unload must finish before anything else starts.
        if (!isUnloading && mRequests.size() >= 2)
        {
            // The request after the front one may start reading its file.
            Requests::iterator it = mRequests.begin();
            ++it;
            Request *nextRequest = *it;

            if (nextRequest->schemaAssetID != frontRequest->schemaAssetID)
            {
                switch (nextRequest->state)
                {
                    case RequestState_LoadSchemaFromFile:
                    case RequestState_BinaryLoading:
                    case RequestState_BinaryLoaded:
                    case RequestState_XMLLoading:
                    case RequestState_XMLGraveyardLoading:
                    case RequestState_XMLLoaded:
                        UpdateRequest(nextRequest);
                        break;
                    default:
                        break;
                }
            }
        }
    }

    mArenaLoader.Update();
    mRequestsMutex.Unlock();
}

/**
  \brief Runs one step of a request's state machine: reads the schema file (binary, else XML, else from the
         graveyard), has it parsed on the background thread, registers the schema, loads its assets, stamps
         its textures, and replaces or unloads schemas.
  \param request  The request.
*/
// 0x82EDAC38
#line 149
void SchemaManager::UpdateRequest(SchemaManager::Request *request)
{
    switch (request->state)
    {
        case RequestState_LoadSchemaFromFile:

            if (bobhack.GetValue() == 0)
            {

                XCORE_PRINT("Schema", "----- Loading schema from file: name : %s\n", request->schemaName.c_str());

                assman::cAsset *asset = Sk8::TheGameAssetManager::Get().GetRegistryAsset(request->schemaAssetID);

                if (asset != NULL)
                {
                    // Already loaded: share it.
                    request->state = RequestState_SchemaLoaded;
                    request->schema = asset->AssetObject<Schema::CharacterSchema>();
                    request->schema->IncRef();
                }
                else
                {
                    char fileName[xcore::kMaxFilenameSize];
                    char fixedFileName[xcore::kMaxFilenameSize];


                    for (LoadedSchemas::const_iterator it = mLoadedSchemas.begin(), itEnd = mLoadedSchemas.end(); it != itEnd; ++it)
                    {
                        XCORE_ASSERT((*it)->GetAssetID() != request->schemaAssetID);
                    }





                    rw::core::stdc::Snprintf(fileName, sizeof(fileName), "data\\content/recipe/%s/%s.recipe", Schema::CharacterSchema::categoryMapping[request->category], request->schemaName.c_str());
                    FixPathForBigFile(fileName, fixedFileName);


                    if (kSchemaLoadFromBinary)
                    {
                        XCORE_PRINT("Schema", "Schema Manager: Loading recipe %s from FAST binary format (%s)\n", request->schemaName.c_str(), fixedFileName);
                        XCORE_ASSERT(request->XMLAsyncLoadOp == NULL);
                        request->XMLAsyncLoadOp = FileLoaderSingleton::Get().ASyncLoad(fixedFileName, 0, 16, NULL, &XAllocatorSingleton::Get().GetResourceAllocator(kMemCategory_Recipe), 0);

                        request->state = RequestState_BinaryLoading;
                    }
                    else
                    {
                        XCORE_PRINT("Schema", "Schema Manager: Warning loading recipe %s from SLOW xml format (%s)\n", request->schemaName.c_str(), fixedFileName);
                        rw::core::stdc::Snprintf(fileName, sizeof(fileName), "data\\content/recipe/%s/%s.xml", Schema::CharacterSchema::categoryMapping[request->category], request->schemaName.c_str());
                        FixPathForBigFile(fileName, fixedFileName);

                        XCORE_ASSERT(request->XMLAsyncLoadOp == NULL);
                        request->XMLAsyncLoadOp = FileLoaderSingleton::Get().ASyncLoad(fixedFileName, 0, 16, NULL, &XAllocatorSingleton::Get().GetResourceAllocator(kMemCategory_Recipe), 0);

                        request->state = RequestState_XMLLoading;
                    }
                }
            }
            break;

        case RequestState_BinaryLoading:
        case RequestState_XMLLoading:


            switch (request->XMLAsyncLoadOp->GetStatus())
            {
                case xcore::kASyncLoadStatus_Busy:
                    break;

                case xcore::kASyncLoadStatus_Complete:
                    XCORE_ASSERT(request->XMLData == NULL);
                    request->XMLAsyncLoadOp->Release(reinterpret_cast<void **>(&request->XMLData), &request->XMLDataSize);
                    request->state = request->state == RequestState_XMLLoading ? RequestState_XMLLoaded : RequestState_BinaryLoaded;
                    break;
                case xcore::kASyncLoadStatus_Failed:
                {
                    // Not found: try the graveyard (old recipes, XML only).
                    request->XMLAsyncLoadOp->Release(NULL, NULL);
                    char fileName[xcore::kMaxFilenameSize];
                    char fixedFileName[xcore::kMaxFilenameSize];


                    sprintf(fileName, "data\\content/recipe/graveyard/%s.xml", request->schemaName.c_str());
                    FixPathForBigFile(fileName, fixedFileName);

                    request->XMLAsyncLoadOp = FileLoaderSingleton::Get().ASyncLoad(fixedFileName, 0, 16, NULL, &XAllocatorSingleton::Get().GetResourceAllocator(kMemCategory_Recipe), 0);

                    request->state = RequestState_XMLGraveyardLoading;
                    break;
                }
                default:
                    XCORE_ASSERT(0);
                    break;
            }
            break;

        case RequestState_XMLGraveyardLoading:

            switch (request->XMLAsyncLoadOp->GetStatus())
            {
                case xcore::kASyncLoadStatus_Busy:
                    break;

                case xcore::kASyncLoadStatus_Complete:
                    XCORE_ASSERT(request->XMLData == NULL);
                    request->XMLAsyncLoadOp->Release(reinterpret_cast<void **>(&request->XMLData), &request->XMLDataSize);
                    request->state = RequestState_XMLLoaded;
                    break;

                case xcore::kASyncLoadStatus_Failed:
                    // Nowhere to be found: report the load as complete with nothing loaded.
                    request->XMLAsyncLoadOp->Release(NULL, NULL);

                    XCORE_SPAM("LoadSchema: ERROR: %s does not exist. Skipping load.\n", request->schemaName.c_str());

                    if (request->schemaLoadedCallback != NULL)
                    {
                        request->schemaLoadedCallback->OnComplete(assman::kNullAssetID);
                    }
                    if (request->assetsLoadedCallback != NULL)
                    {
                        request->assetsLoadedCallback->OnComplete(assman::kNullAssetID);
                    }

                    request->state = RequestState_Done;
                    break;

                default:
                    XCORE_ASSERT(0);
                    break;
            }
            break;

        case RequestState_BinaryLoaded:
        {
            XCORE_ASSERT(!request->schema);
            tBackgroundThreadRequest backgroundThreadRequest;
            backgroundThreadRequest.type = tBackgroundThreadRequest::BackgroundThreadRequestType_ParseBinary;
            backgroundThreadRequest.correspondingSchemaManagerRequestID = request->ID;
            backgroundThreadRequest.Data = request->XMLData;
            backgroundThreadRequest.DataSize = request->XMLDataSize;
            backgroundThreadRequest.userDataCallback = request->userDataCallback;
            backgroundThreadRequest.cloneType = request->cloneType;

            request->state = RequestState_BinaryParsing;

            AddBackgroundRequest(backgroundThreadRequest);
            break;
        }
        case RequestState_XMLLoaded:
        {
            XCORE_ASSERT(!request->schema);
            tBackgroundThreadRequest backgroundThreadRequest;
            backgroundThreadRequest.type = tBackgroundThreadRequest::BackgroundThreadRequestType_ParseXML;
            backgroundThreadRequest.correspondingSchemaManagerRequestID = request->ID;
            backgroundThreadRequest.Data = request->XMLData;
            backgroundThreadRequest.DataSize = request->XMLDataSize;
            backgroundThreadRequest.userDataCallback = request->userDataCallback;
            backgroundThreadRequest.cloneType = request->cloneType;

            request->state = RequestState_XMLParsing;

            AddBackgroundRequest(backgroundThreadRequest);
            break;
        }

        case RequestState_BinaryParsed:
        case RequestState_XMLParsed:
            // Parsed on the background thread: set up and register the new schema.



            XCORE_ASSERT(request->schema);
            request->schema->Lock(__FILE__, __LINE__);
            request->schema->SetCategory(request->category);
            request->schema->SetMemCategory(request->memCategory);
            request->schema->SetAssetID(request->schemaAssetID);
            request->schema->Unlock();

            // Shipped as is: the file data is freed with scalar delete.
            delete request->XMLData;
            request->XMLData = NULL;
            XCORE_ASSERT(!Sk8::TheGameAssetManager::Get().GetRegistryAsset(request->schemaAssetID));
            Sk8::TheGameAssetManager::Get().AddRegistryAsset(request->schemaAssetID, kAssetType_Schema, request->schema);
            TrackLoadedRecipe(request->schema);

            request->state = RequestState_SchemaLoaded;
            break;

        case RequestState_SchemaLoaded:

            XCORE_ASSERT(request->schema);
            XCORE_ASSERT(request->schemaLoadedCallback || request->assetsLoadedCallback);

            if (request->schemaLoadedCallback != NULL)
            {

                request->schemaLoadedCallback->OnComplete(request->schema->GetAssetID());
            }

            request->state = request->assetsLoadedCallback != NULL ? RequestState_AssetLoadRequested : RequestState_Done;
            break;
        case RequestState_BinaryParsing:
        case RequestState_XMLParsing:
        case RequestState_AssetLoading:
        case RequestState_TextureStamping:
        case RequestState_ReplaceTextureStamping:
        case RequestState_ReplaceWaitingAfterNotification:
        case RequestState_UnloadWaitingAfterNotification:
            return;    // waiting on the background thread, the asset loads or the listeners

        case RequestState_AssetLoadRequested:
            if (bobhack.GetValue() == 0)
            {

                XCORE_ASSERT(request->schema);
                request->schema->Lock(__FILE__, __LINE__);
                if (request->schema->GetState() == Schema::CharacterSchema::schemaLoaded)
                {
                    // CharacterSchema::Load sets the request's state when the assets are in.
                    request->schema->Load();
                    request->state = RequestState_AssetLoading;
                }
                else
                {
                    request->state = RequestState_AssetLoaded;
                }
                request->schema->Unlock();
            }
            break;

        case RequestState_AssetLoaded:


            XCORE_ASSERT(request->schema);
            if (!request->schema->NeedsTextureStamp())
            {

                request->state = RequestState_FinalizeStructure;
            }
            else
            {
                tBackgroundThreadRequest backgroundThreadRequest;
                backgroundThreadRequest.type = tBackgroundThreadRequest::BackgroundThreadRequestType_StampTexturesForLoad;
                backgroundThreadRequest.correspondingSchemaManagerRequestID = request->ID;
                backgroundThreadRequest.schema = request->schema;

                request->state = RequestState_TextureStamping;

                AddBackgroundRequest(backgroundThreadRequest);
            }
            break;

        case RequestState_TextureStamped:
        case RequestState_FinalizeStructure:


            XCORE_ASSERT(request->schema);
            request->schema->RebindToMaterials();
            request->schema->BuildTInstanceArray();
            request->schema->SetState(Schema::CharacterSchema::assetsLoaded);

            request->state = RequestState_AssetsReady;
            break;

        case RequestState_AssetsReady:
        {
            XCORE_ASSERT(request->schema);
            XCORE_ASSERT(request->assetsLoadedCallback);
            XCORE_PRINT("Schema", "----- Schema Arena Load Complete! (%s::%s)\n", request->schema->GetSchemaName(), request->schema->GetInstanceName());
            request->assetsLoadedCallback->OnComplete(request->schema->GetAssetID());


            cMsgRecipeLoaded msgRecipeLoaded(request->schemaAssetID);
            FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msgRecipeLoaded);

            request->state = RequestState_Done;
            break;
        }

        case RequestState_ReplaceRequested:
            if (bobhack.GetValue() == 0)
            {

                XCORE_ASSERT(request->schema);
                XCORE_ASSERT(request->replaceWith);
                XCORE_ASSERT(request->replaceCompleteCB);

                bool requiresTextureStamp;


                request->schema->Replace(request->replaceWith, requiresTextureStamp);

                if (requiresTextureStamp)
                {
                    tBackgroundThreadRequest backgroundThreadRequest;
                    backgroundThreadRequest.type = tBackgroundThreadRequest::BackgroundThreadRequestType_StampTexturesForReplace;
                    backgroundThreadRequest.correspondingSchemaManagerRequestID = request->ID;
                    backgroundThreadRequest.schema = request->schema;



                    request->state = RequestState_ReplaceTextureStamping;
                    AddBackgroundRequest(backgroundThreadRequest);
                }
                else
                {

                    request->state = RequestState_ReplaceTextureNotifyOfChanges;
                }
            }
            break;

        case RequestState_ReplaceTextureStamped:
        case RequestState_ReplaceTextureNotifyOfChanges:


            XCORE_ASSERT(request->schema);
            request->schema->NotifyOfModelsChanging();
            request->state = RequestState_ReplaceWaitingAfterNotification;
            break;

        case RequestState_Replaced:



            XCORE_ASSERT(request->schema);
            request->schema->ReplaceCleanUp();
            XCORE_ASSERT(request->replaceCompleteCB);
            request->replaceCompleteCB();
            request->state = RequestState_Done;
            break;

        case RequestState_UnloadRequested:
        {
            XCORE_ASSERT(request->schema);
            XCORE_PRINT("Schema", "---- requesting unload of a schema : %s::%s(%#I64x)\n", request->schema->GetSchemaName(), request->schema->GetInstanceName(), request->schema->GetAssetID());

            if (request->schema->DecRef() > 0)
            {
                // Still used elsewhere: done, apart from the callback.
                request->state = request->unloadedCallback != NULL ? RequestState_UnloadComplete : RequestState_Done;
            }
            else
            {
                bool sentNotifications;
                request->schema->NotifyOfUnload(sentNotifications);
                request->state = sentNotifications ? RequestState_UnloadWaitingAfterNotification : RequestState_Unload;
            }
            break;
        }

        case RequestState_Unload:


            XCORE_ASSERT(request->schema);
            XCORE_ASSERT(Sk8::TheGameAssetManager::Get().RemRegistryAsset(request->schemaAssetID));
            TrackUnloadedRecipe(request->schema);
            delete request->schema;


            request->state = request->unloadedCallback != NULL ? RequestState_UnloadWaitingOnArenaUnload : RequestState_UnloadComplete;
            break;

        case RequestState_UnloadWaitingOnArenaUnload:
            // The schema's arenas are unloaded, then garbage collected.
            if (!mArenaLoader.IsPendingRequests())
            {
                request->garbageCollectStamp = Sk8::TheGameAssetManager::Get().GetGarbageCollectStamp();
                request->state = RequestState_UnloadWaitingOnGarbageCollection;
            }
            break;

        case RequestState_UnloadWaitingOnGarbageCollection:

            if (Sk8::TheGameAssetManager::Get().IsGargageCollected(request->garbageCollectStamp))
            {
                request->state = RequestState_UnloadComplete;
            }
            break;

        case RequestState_UnloadComplete:

            if (request->unloadedCallback != NULL)
            {
                request->unloadedCallback->OnComplete(request->schemaAssetID);
            }
            request->state = RequestState_Done;
            break;

        case RequestState_Done:
            // Finished: the request leaves the queue.
            XCORE_ASSERT(mRequests.front()->ID == request->ID);
            mRequests.pop_front();
            delete request;
            break;

        default:
            XCORE_ASSERT(0);
            break;
    }
}

/**
  \brief Queues work for the background thread and wakes it.
  \param request  The work item (copied).
*/
// 0x82EC9E00
#line 554
void SchemaManager::AddBackgroundRequest(SchemaManager::tBackgroundThreadRequest &request)
{
    mBackgroundThreadRequestMutex.Lock();
    mBackgroundThreadRequestVector.push_back(request);
    mBackgroundThreadRequestMutex.Unlock();
    mBackgroundThreadSemaphore.Post();
}

EA::Thread::AtomicInt<unsigned int> SchemaManager::mTerminateThread;

/**
  \brief The background thread: parses schema data (XML or binary) and stamps textures for the requests
         queued with AddBackgroundRequest, until the destructor sets mTerminateThread.
  \param context  The SchemaManager.
  \return         0.
*/
// 0x82ED9958
#line 564
int SchemaManager::BackgroundThread(void *context)
{
    SchemaManager *schemaManager = static_cast<SchemaManager *>(context);

    mTerminateThread.SetValue(0);

    while (mTerminateThread.GetValue() == 0)
    {
        schemaManager->mBackgroundThreadSemaphore.Wait();
        if (mTerminateThread.GetValue() != 0)
        {
            break;
        }

        // Take the oldest request.
        schemaManager->mBackgroundThreadRequestMutex.Lock();

        XCORE_ASSERT(!schemaManager->mBackgroundThreadRequestVector.empty());

        tBackgroundThreadRequest request = *schemaManager->mBackgroundThreadRequestVector.begin();
        schemaManager->mBackgroundThreadRequestVector.erase(schemaManager->mBackgroundThreadRequestVector.begin());
        schemaManager->mBackgroundThreadRequestMutex.Unlock();

        switch (request.type)
        {
            case tBackgroundThreadRequest::BackgroundThreadRequestType_ParseXML:
            {
                XCORE_ASSERT(request.Data);

                SchemaReader reader;
                reader.SetUserDataCallback(request.userDataCallback);
                reader.SetTInstanceCloneType(request.cloneType);
                rw::core::xml::Parser parser(&reader);
                parser.Parse(request.Data);

                SchemaManagerSingleton::Get().UpdateRequestSchema(request.correspondingSchemaManagerRequestID, reader.GetSchema());
                SchemaManagerSingleton::Get().UpdateRequestState(request.correspondingSchemaManagerRequestID, RequestState_XMLParsed);
            }
            break;
            case tBackgroundThreadRequest::BackgroundThreadRequestType_ParseBinary:
            {
                XCORE_ASSERT(request.Data);
                XCORE_ASSERT(request.DataSize);

                Schema::CharacterSchema *schema = new (kMemCategory_Recipe, "LoadSchemaFromByteStream", EA::Allocator::MEM_PERM) Schema::CharacterSchema(request.cloneType);

                Sk8::ByteStream bs;
                bs.Attach(request.Data, request.DataSize);

                schema->Lock(__FILE__, __LINE__);
                schema->Unpack(bs, Util::PooledString(""), assman::kInvalidAssetID);
                schema->Unlock();

                SchemaManagerSingleton::Get().UpdateRequestSchema(request.correspondingSchemaManagerRequestID, schema);
                SchemaManagerSingleton::Get().UpdateRequestState(request.correspondingSchemaManagerRequestID, RequestState_BinaryParsed);
            }
            break;

            case tBackgroundThreadRequest::BackgroundThreadRequestType_StampTexturesForLoad:
                XCORE_ASSERT(request.schema);

                request.schema->StampTextures();

                SchemaManagerSingleton::Get().UpdateRequestState(request.correspondingSchemaManagerRequestID, RequestState_TextureStamped);

                break;

            case tBackgroundThreadRequest::BackgroundThreadRequestType_StampTexturesForReplace:
                XCORE_ASSERT(request.schema);

                request.schema->StampTextures();

                SchemaManagerSingleton::Get().UpdateRequestState(request.correspondingSchemaManagerRequestID, RequestState_ReplaceTextureStamped);

                break;
            default:
                XCORE_ASSERT(0);
                break;
        }
    }
    mTerminateThread.SetValue(0);
    return 0;
}

/**
  \brief An arena of the current request's schema has loaded: registers its tInstances (living world,
         marquee and create-a-character ones) and the arena with the schema.
  \param assetID  The arena's asset id.
  \param arena    The arena.
*/
// 0x82ECB628
#line 650
void SchemaManager::RegArena(assman::cAssetID assetID, cArena *arena)
{
    // The missing model's arena is no schema's.
    if (assetID == missingModelArenaAssetId)
    {
        return;
    }

    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_LWInstance); it.Asset() != NULL; it.Next(kAssetType_LWInstance))
    {
        AddtInstance(it.Asset()->AssetID(), "livingworld");
    }



    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_MarqueeInstance); it.Asset() != NULL; it.Next(kAssetType_MarqueeInstance))
    {
        AddtInstance(it.Asset()->AssetID(), "marquee");
    }

    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_CACInstance); it.Asset() != NULL; it.Next(kAssetType_CACInstance))
    {
        AddtInstance(it.Asset()->AssetID(), "createacharacter");
    }

    mRequestsMutex.Lock();

    if (!mRequests.empty())
    {
        Request *curRequest = mRequests.front();
        XCORE_ASSERT(curRequest->schema);
        curRequest->schema->AddArena(assetID);
    }
    else
    {
        XCORE_PRINT("Schema", "------- RegArena : no current request\n");
    }
    mRequestsMutex.Unlock();
}

/**
  \brief An arena of the current request's schema failed to load: tells the schema.
  \param assetID  The arena's asset id.
*/
// 0x82EBFE28
#line 691
void SchemaManager::MissingArena(assman::cAssetID assetID)
{

    if (assetID == missingModelArenaAssetId)
    {
        XCORE_ASSERT_MSG(false, "the missing model arena is missing... *sigh*");
        return;
    }


    mRequestsMutex.Lock();

    if (!mRequests.empty())
    {
        Request *curRequest = mRequests.front();
        XCORE_ASSERT(curRequest->schema);
        curRequest->schema->MissingArena(assetID);
    }
    else
    {
        XCORE_PRINT("Schema", "------- MissingArena : no current request\n");
    }
    mRequestsMutex.Unlock();
}

/**
  \brief Queues loading the assets of a parsed schema.
  \param schema                The schema.
  \param assetsLoadedCallback  Told when the assets are in.
  \param memCategory           Memory category of the assets.
*/
// 0x82EC68C0
#line 716
void SchemaManager::LoadSchemaAssets(Schema::CharacterSchema *schema, assman::cAssetRequestCallback *assetsLoadedCallback, xcore::MemCategoryID memCategory)
{
    XCORE_ASSERT(schema);
    XCORE_ASSERT(assetsLoadedCallback);

    Request *request = new (kMemCategory_Recipe, "Request", EA::Allocator::MEM_TEMP) Request;
    request->schema = schema;
    request->state = RequestState_AssetLoadRequested;
    request->schemaName = schema->GetSchemaName();
    request->schemaAssetID = schema->GetAssetID();
    request->category = schema->GetCategory();
    request->memCategory = memCategory;
    request->assetsLoadedCallback = assetsLoadedCallback;

    AddRequest(request);
}

/**
  \brief Creates a schema from packed data, registers it and queues loading its assets.
  \param schemaName            The schema's name (its asset id is the name's hash).
  \param bs                    The packed schema.
  \param assetsLoadedCallback  Told when the assets are in; NULL: the assets are not loaded.
  \param memCategory           Memory category of the assets.
  \return                      The schema's asset id.
*/
// 0x82ED9F48
#line 739
assman::cAssetID SchemaManager::LoadSchemaFromByteStream(const char *schemaName, Sk8::ByteStream &bs, assman::cAssetRequestCallback *assetsLoadedCallback, xcore::MemCategoryID memCategory)
{
    XCORE_PRINT("Schema", "----- Loading schema from byte stream: name : %s\n", schemaName);

    const assman::cAssetID schemaAssetID(schemaName);


    assman::cAsset *existing = Sk8::TheGameAssetManager::Get().GetRegistryAsset(schemaAssetID);
    XCORE_ASSERT_MSG(existing == NULL, "LoadSchemaFromByteStream: a schema with this name is already loaded");

    Schema::CharacterSchema *schema = new (kMemCategory_Recipe, "LoadSchemaFromByteStream", EA::Allocator::MEM_PERM) Schema::CharacterSchema;
    schema->Lock(__FILE__, __LINE__);
    schema->Unpack(bs, Util::PooledString(schemaName), schemaAssetID);
    schema->SetMemCategory(memCategory);
    schema->Unlock();

    Sk8::TheGameAssetManager::Get().AddRegistryAsset(schemaAssetID, kAssetType_Schema, schema);
    TrackLoadedRecipe(schema);

    // Without a callback the request only waits for its turn in the queue.
    Request *request = new (kMemCategory_Recipe, "Request", EA::Allocator::MEM_TEMP) Request;
    request->state = assetsLoadedCallback != NULL ? RequestState_AssetLoadRequested : RequestState_Done;
    request->schemaName = schemaName;
    request->assetsLoadedCallback = assetsLoadedCallback;
    request->schema = schema;
    request->memCategory = memCategory;
    request->schemaAssetID = schemaAssetID;

    AddRequest(request);

    return schemaAssetID;
}

/**
  \brief Queues loading a schema from its recipe file (binary, else XML) and then its assets.
  \param schemaName            The recipe's name (its asset id is the lower-case name's hash).
  \param category              The schema's category (the recipe folder).
  \param schemaLoadedCallback  Told when the schema is parsed (may be NULL).
  \param assetsLoadedCallback  Told when its assets are in (may be NULL, not both).
  \param memCategory           Memory category of the assets.
  \param userDataCallback      Given the schema's user data while it is parsed.
  \param cloneType             How the schema clones its tInstances.
*/
// 0x82EC6A20
#line 779
void SchemaManager::LoadSchemaFromFile(const char *schemaName, const Schema::CharacterSchema::Category category, assman::cAssetRequestCallback *schemaLoadedCallback, assman::cAssetRequestCallback *assetsLoadedCallback, xcore::MemCategoryID memCategory, void (*userDataCallback)(SchemaManager::tUserData &), Schema::CharacterSchema::tInstanceCloneType cloneType)
{
    XCORE_ASSERT(schemaLoadedCallback||assetsLoadedCallback);

    char lowerCaseName[xcore::kMaxFilenameSize];




























    rw::core::stdc::StringToLowerCase(lowerCaseName, schemaName);

    // The name keeps its case; the asset id is the lower-case name's.
    Request *request = new Request;
    request->state = RequestState_LoadSchemaFromFile;
    request->schemaName = schemaName;
    request->schemaAssetID = assman::cAssetID(lowerCaseName);
    request->category = category;
    request->memCategory = memCategory;
    request->schemaLoadedCallback = schemaLoadedCallback;
    request->assetsLoadedCallback = assetsLoadedCallback;
    request->userDataCallback = userDataCallback;
    request->cloneType = cloneType;

    AddRequest(request);
}

/**
  \brief Queues unloading a schema (it goes when its last user unloads it).
  \param recipe            The schema.
  \param unloadedCallback  Told when it is unloaded (may be NULL).
*/
// 0x82EC6B58
#line 834
void SchemaManager::RequestUnload(Schema::CharacterSchema *recipe, assman::cAssetRequestCallback *unloadedCallback)
{
    XCORE_ASSERT_MSG(recipe != NULL, "Unload of null pointer requested");
    XCORE_ASSERT_MSG(Sk8::TheGameAssetManager::Get().GetRegistryObject<Schema::CharacterSchema>(recipe->GetAssetID()) != NULL, "An unload was requested on a recipe not in the registry - this shouldn't happen");

    Request *request = new Request;
    request->schema = recipe;
    request->state = RequestState_UnloadRequested;
    request->schemaName = recipe->GetSchemaName();
    request->schemaAssetID = recipe->GetAssetID();
    request->category = recipe->GetCategory();
    request->unloadedCallback = unloadedCallback;

    AddRequest(request);
}

/**
  \brief Queues replacing a loaded schema's models with those of another loaded schema.
  \param target       The schema to change.
  \param replaceWith  The schema whose models it takes.
  \param cb           Called when the replace is complete.
*/
// 0x82EC6CF8
#line 855
void SchemaManager::RequestReplace(Schema::CharacterSchema *target, Schema::CharacterSchema *replaceWith, void (*cb)())
{
    XCORE_PRINT("Schema", "---- requesting replace on schema %s::%s(%#I64x) with schema %s::%s(%#I64x)\n", target->GetSchemaName(), target->GetInstanceName(), target->GetAssetID(), replaceWith->GetSchemaName(), replaceWith->GetInstanceName(), replaceWith->GetAssetID());
    mRequestsMutex.Lock();



    XCORE_ASSERT(cb);


    XCORE_ASSERT(target->GetState() == Schema::CharacterSchema::assetsLoaded);
    XCORE_ASSERT(replaceWith->GetState() == Schema::CharacterSchema::assetsLoaded);

    Request *request = new (kMemCategory_Recipe, "Request", EA::Allocator::MEM_TEMP) Request;
    request->schema = target;
    request->replaceWith = replaceWith;
    request->replaceCompleteCB = cb;
    request->state = RequestState_ReplaceRequested;

    AddRequest(request);
    mRequestsMutex.Unlock();
}

/**
  \brief Tells whether anything is still to do: an arena loading or unloading, or a queued request.
  \return  true while there is.
*/
// 0x82EBAA50
#line 882
bool SchemaManager::IsPendingRequests()
{
    if (mArenaLoader.IsPendingRequests())
        return true;

    mRequestsMutex.Lock(); const bool hasRequests = !mRequests.empty();
    mRequestsMutex.Unlock();
    return hasRequests;
}

/// Runs Update until no request is pending (blocking load).
// 0x82EDC260
#line 896
void SchemaManager::SyncPendingRequests()
{
    while (IsPendingRequests())
    {
        Update();
        EA::Thread::ThreadSleep(1);
    }
}

/**
  \brief A tInstance of an arena of the current request's schema was found: adds it to the schema.
  \param assetID   The tInstance's asset id.
  \param category  Its kind ("livingworld", "marquee", "createacharacter").
*/
// 0x82EC9EC0
#line 910
void SchemaManager::AddtInstance(assman::cAssetID assetID, const char *category)
{
    XCORE_PRINT("SchemaDebug", "------- AddtInstance : %#I64x\n", assetID);




    mRequestsMutex.Lock();

    if (mRequests.empty())
    {
        XCORE_PRINT("Schema", "------- AddtInstance : no current request\n");
        mRequestsMutex.Unlock();
    }
    else
    {
        Request *curRequest = mRequests.front();
        mRequestsMutex.Unlock();
        XCORE_ASSERT(curRequest->schema);
        curRequest->schema->AddtInstance(assetID, category);
    }
}

/**
  \brief Makes a file name usable in the big files (slashes converted).
  \param in   The file name.
  \param out  Receives the converted name.
*/
// 0x82EB6DD0
#line 932
void SchemaManager::FixPathForBigFile(const char *in, char *out)
{
    xcore::ConvertSlashes(in, out);
}

/**
  \brief Queues a request (the queue takes it over).
  \param request  The request.
*/
// 0x82EC2F50
#line 946
void SchemaManager::AddRequest(SchemaManager::Request *request)
{
    mRequestsMutex.Lock();
    mRequests.push_back(request);
    mRequestsMutex.Unlock();
}

/**
  \brief Sets the state of a queued request (from the background thread).
  \param requestID  The request.
  \param state      Its new state.
*/
// 0x82EBD198
#line 952
void SchemaManager::UpdateRequestState(const unsigned int requestID, const SchemaManager::RequestState state)
{
    mRequestsMutex.Lock();
    XCORE_ASSERT(!mRequests.empty());

    for (Requests::iterator it = mRequests.begin(); it != mRequests.end(); ++it)
    {
        if ((*it)->ID == requestID)
        {
            (*it)->state = state;
            mRequestsMutex.Unlock();
            return;
        }
    }


    XCORE_ASSERT(0);
    mRequestsMutex.Unlock();
}

/**
  \brief Gives a queued request its parsed schema (from the background thread).
  \param requestID  The request.
  \param schema     The schema.
*/
// 0x82EBD278
#line 971
void SchemaManager::UpdateRequestSchema(const unsigned int requestID, Schema::CharacterSchema *schema)
{
    mRequestsMutex.Lock();
    XCORE_ASSERT(!mRequests.empty());

    for (Requests::iterator it = mRequests.begin(); it != mRequests.end(); ++it)
    {
        if ((*it)->ID == requestID)
        {
            Request *curRequest = *it;
            XCORE_ASSERT(!curRequest->schema);
            curRequest->schema = schema;
            mRequestsMutex.Unlock();
            return;
        }
    }

    XCORE_ASSERT(0);
    mRequestsMutex.Unlock();
}

/**
  \brief Sets the state of the front request.
  \param state  Its new state.
*/
// 0x82EBAAF0
#line 991
void SchemaManager::UpdateFrontRequestState(const SchemaManager::RequestState state)
{
    mRequestsMutex.Lock();
    XCORE_ASSERT(!mRequests.empty());
    mRequests.front()->state = state;

    mRequestsMutex.Unlock();
}

/**
  \brief Gives the front request its schema.
  \param schema  The schema.
*/
// 0x82EBAB78
#line 999
void SchemaManager::UpdateFrontRequestSchema(Schema::CharacterSchema *schema)
{
    mRequestsMutex.Lock();
    XCORE_ASSERT(!mRequests.empty());
    Request *curRequest = mRequests.front();
    XCORE_ASSERT(!curRequest->schema);
    curRequest->schema = schema;
    mRequestsMutex.Unlock();
}

/**
  \brief Loads an arena file (for a schema).
  \param filename     The arena file.
  \param assetID      The arena's asset id.
  \param memCategory  Memory category of its assets.
*/
// 0x82EBD380
#line 1008
void SchemaManager::LoadArena(const char *filename, assman::cAssetID assetID, const xcore::MemCategoryID memCategory)
{
    char fixedFilename[xcore::kMaxFilenameSize];
    XCORE_ASSERT(rw::core::stdc::StringLength(filename) < (uint32_t)xcore::kMaxFilenameSize);
    FixPathForBigFile(filename, fixedFilename);

    mArenaLoader.LoadArenaAsset(fixedFilename, assetID, &XAllocatorSingleton::Get().GetResourceAllocator(memCategory), NULL);
}

/**
  \brief Loads an arena by asset id (for a schema).
  \param assetID      The arena's asset id.
  \param memCategory  Memory category of its assets.
*/
// 0x82EBD458
#line 1017
void SchemaManager::LoadArena(assman::cAssetID assetID, const xcore::MemCategoryID memCategory)
{
    mArenaLoader.LoadArenaAsset(assetID, &XAllocatorSingleton::Get().GetResourceAllocator(memCategory), NULL);
}

/**
  \brief Unloads an arena (of a schema).
  \param assetID  The arena's asset id.
*/
// 0x82EB6DE0
#line 1022
void SchemaManager::UnloadArena(assman::cAssetID assetID)
{
    mArenaLoader.UnloadArenaAsset(assetID, NULL);
}

/**
  \brief An arena loaded: registers it with the schema manager.
  \param assetID  The arena's asset id.
*/
// 0x82ECB868
#line 1028
void SchemaManager::cArenaForSchemaLoader::AssetAdded(assman::cAssetID assetID)
{
    assman::cAsset *asset = Sk8::TheGameAssetManager::Get().GetRegistryAsset(assetID);
    XCORE_ASSERT(asset);
    cArena *arena = asset->AssetObject<cArena>();
    SchemaManagerSingleton::Get().RegArena(assetID, arena);
}

/**
  \brief An arena failed to load: tells the schema manager.
  \param assetID  The arena's asset id.
*/
// 0x82EBFF50
#line 1037
void SchemaManager::cArenaForSchemaLoader::AssetMissing(assman::cAssetID assetID)
{
    SchemaManagerSingleton::Get().MissingArena(assetID);
}

/**
  \brief Adds a schema to the loaded schema list (once).
  \param recipe  The schema.
*/
// 0x82ECB978
#line 1042
void SchemaManager::TrackLoadedRecipe(Schema::CharacterSchema *recipe)
{

    LoadedSchemas::iterator it = eastl::find(mLoadedSchemas.begin(), mLoadedSchemas.end(), recipe);
    if (it == mLoadedSchemas.end())
    {

        mLoadedSchemas.push_back(recipe);
    }

}

/**
  \brief Removes a schema from the loaded schema list (it must be there).
  \param recipe  The schema.
*/
// 0x82EC6F48
#line 1054
void SchemaManager::TrackUnloadedRecipe(Schema::CharacterSchema *recipe)
{

    LoadedSchemas::iterator it = eastl::find(mLoadedSchemas.begin(), mLoadedSchemas.end(), recipe);
    if (it != mLoadedSchemas.end())
    {
        mLoadedSchemas.erase(it);
    }
    else
    {
        XCORE_ASSERT(0);
    }

}

/// Draws the loaded schemas (name, asset id, category, memory category, reference count) in two columns
/// on screen when kSchemaRenderStats is set.
// 0x82EC2FC8
#line 1072
void SchemaManager::RenderStats()
{

    if (kSchemaRenderStats)
    {
        const Sk8::Render::eCAMERAIDX oldCamera = Sk8::Render::GfxMan->GetCurrentCameraIndex();
        Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_ORTHO_SCREENSPACE);

        Sk8::Render::cFont *font = Sk8::Render::GfxMan->fontMan->GetDebugFont();
        const rw::math::vpu::Vector2 origScale = font->GetScale();
        font->SetScale(rw::math::vpu::Mult(origScale, rw::math::vpu::VecFloat(0.75f)));
        font->SetDrawShadow(true);
        font->SetColor(xcore::tRGBA::kWhite);

        const unsigned int numSchemas = mLoadedSchemas.size();
        font->Printf(50.0f, 25.0f, "%d unique loaded schema(s)", numSchemas);

        // Two columns of schemas, each with its header.
        for (unsigned int column = 0; column < 2; ++column)
        {
            float x = (float)column * 610.0f + 50.0f;
            font->Text(x, 40.0f, "Name");
            x += 210.0f;
            font->Text(x, 40.0f, "AssetId");
            x += 105.0f;
            font->Text(x, 40.0f, "Category");
            x += 105.0f;
            font->Text(x, 40.0f, "Mem Category");
            x += 105.0f;
            font->Text(x, 40.0f, "Ref Count");
        }

        unsigned int column = 0;
        float y = 55.0f;
        for (unsigned int i = 0; i < numSchemas; ++i)
        {
            const Schema::CharacterSchema *schema = mLoadedSchemas[i];
            const xcore::tCategoryInfo *categoryInfo = XAllocatorSingleton::Get().GetCategoryInfo(schema->GetMemCategory());
            const unsigned __int64 assetID = schema->GetAssetID();

            // Alternate rows yellow and white.
            font->SetColor((i & 1) ? xcore::tRGBA::kWhite : xcore::tRGBA::kYellow);
            float x = (float)column * 610.0f + 50.0f;
            font->Printf(x, y, "%s::%s", schema->GetSchemaName(), schema->GetInstanceName());
            x += 210.0f;
            font->Printf(x, y, "%08x%08x", (unsigned int)(assetID >> 32), (unsigned int)assetID);
            x += 105.0f;
            font->Printf(x, y, "%s", schema->GetCategoryString());
            x += 105.0f;
            font->Printf(x, y, "%s", categoryInfo->mName);
            x += 105.0f;
            font->Printf(x, y, "%d", schema->mRefCount);

            y += 15.0f;
            if (y > 675.0f)
            {
                y = 55.0f;
                ++column;
            }
        }

        font->SetDrawShadow(false);
        font->SetScale(origScale);
        Sk8::Render::GfxMan->SetCurrentCameraIndex(oldCamera);
    }
}
