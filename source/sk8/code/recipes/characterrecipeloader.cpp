// (c) Electronic Arts. All Rights Reserved.
/// \file
/// CharacterRecipeLoader: loads, registers and unloads a character recipe; saves and restores them all.
#include "characterrecipeloader.h"

#include "schemamanager.h"
#include "serializedrecipeloader.h"
#include "assets/gameassetmanager.h"
#include "be/cac/be_cac_defines.h"
#include "generated/eventsys/messages/cmsgassetpresdregschema.h"
#include "generated/eventsys/messages/cmsgassetpresregschema.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "Util/ByteStream.h"
static const int kSerializedRecipeVersion = 1;    // Version of the SaveRecipes data (LoadRecipes rejects any other).

namespace Schema {
eastl::fixed_vector<CharacterRecipeLoader *,14,1,eastl::allocator> gRecipeLoaders;
EA::Thread::Mutex gRecipeLoadersMutex(NULL, true);

/// Sizes of the SaveRecipes buffers.
enum
{
    kMaxPackedRecipeSize = 0x2000,  ///< Packing buffer of one recipe; each recipe gets this much room.
    kSaveHeaderSize = 0x400         ///< Room for the version, the count and the per-recipe headers.
};

/**
  \brief Saves every loaded and registered recipe (peer ID and packed recipe) into a buffer.
  \param serialized      Receives the buffer (allocated from allocator), or NULL when there is none.
  \param serializedSize  Receives the bytes written, or 0.
  \param allocator       Allocates the buffer.
*/
// 0x82ECCCC8
#line 23
void CharacterRecipeLoader::SaveRecipes(void **serialized, unsigned int *serializedSize, EA::Allocator::ICoreAllocator *allocator)
{
    EA::Thread::AutoMutex lock(gRecipeLoadersMutex);

    *serialized = NULL;
    *serializedSize = 0;


    eastl::fixed_vector<CharacterRecipeLoader *,14,1,eastl::allocator> serializedList;

    for (eastl::fixed_vector<CharacterRecipeLoader *,14,1,eastl::allocator>::iterator it = gRecipeLoaders.begin(), itEnd = gRecipeLoaders.end();
         it != itEnd; ++it)
    {
        CharacterRecipeLoader *loader = *it;
        if (loader->IsLoaded() && loader->mIsRegistered)
        {
            serializedList.push_back(loader);
        }
    }


    if (!serializedList.empty())
    {
        // Every recipe gets a full packing buffer of room.

        const unsigned int dataSize = serializedList.size() * kMaxPackedRecipeSize + kSaveHeaderSize;

        *serialized = allocator->Alloc(dataSize, "SaveRecipes", 0);

        char *packBuffer = (char *)allocator->Alloc(kMaxPackedRecipeSize, "SaveRecipes", 0);

        Sk8::ByteStream bs;
        bs.Attach((char *)*serialized, dataSize);

        Sk8::ByteStream tempBs;
        tempBs.Attach(packBuffer, kMaxPackedRecipeSize);

        // Header: version and recipe count.
        bs.Write(kSerializedRecipeVersion);

        // The count is written as an int.
        bs.Write(int(serializedList.size()));

        // Per recipe: peer ID, packed size, packed recipe.
        for (eastl::fixed_vector<CharacterRecipeLoader *,14,1,eastl::allocator>::iterator it = serializedList.begin(), itEnd = serializedList.end();
             it != itEnd; ++it)
        {
            CharacterRecipeLoader *loader = *it;

            // The peer ID first, so LoadRecipes can register the recipe under it again.
            bs.Write(loader->mRegisteredId);

            // The recipe is shared with the presentation thread: pack it under its lock.

            loader->mRecipe->Lock(__FILE__, __LINE__);
            tempBs.SetPos(0);

            loader->mRecipe->Pack(tempBs);
            // CharacterSchema::Unlock (characterschema.cpp) is inlined here in the binary.
            loader->mRecipe->Unlock();

            // The packed size, then the packed recipe.

            bs.Write(tempBs.GetPos());

            // The packing buffer has room for the largest recipe, so the bytes always fit.
            bs.WriteBytes(packBuffer, tempBs.GetPos());
        }


        *serializedSize = bs.GetPos();

        // Allocated from allocator but freed with delete[]: binary bug, kept.
        delete[] packBuffer;

    }

}

/**
  \brief Restores the recipes SaveRecipes saved: one SerializedRecipeLoader per recipe, named
         "schema-<peer ID>" and not yet loaded.
  \param serialized      The saved data.
  \param serializedSize  Its size in bytes.
  \param loaded          Receives each new loader under its peer ID.
  \return                false when the data has another version (nothing is restored).
*/
// 0x82ECE700
#line 104
bool CharacterRecipeLoader::LoadRecipes(const void *serialized, unsigned int serializedSize, eastl::fixed_map<__int64,CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &loaded)
{
    Sk8::ByteStream bs;
    bs.Attach((char *)serialized, serializedSize);

    int version = 0;
    bs.Read(version);

    if (version != kSerializedRecipeVersion)
    {
        return false;
    }


    unsigned int count = 0;
    bs.Read(count);


    for (unsigned int i = 0; i < count; ++i)
    {
        __int64 peerId;

        bs.Read(peerId);


        unsigned int dataSize = 0;
        bs.Read(dataSize);

        // The loader copies the packed recipe; skip it in the stream.
        const char *data = bs.GetCurrentDataPtr();


        bs.SetPos(bs.GetPos() + dataSize);


        eastl::fixed_string<char,128,1,eastl::allocator> name;
        name.sprintf("schema-%I64d", peerId);


        CharacterRecipeLoader *loader = new (kMemCategory_Recipe, "SerializedRecipeLoader", 0) SerializedRecipeLoader(name.c_str(), data, dataSize);


        XCORE_ASSERT(loaded.find(peerId) == loaded.end());
        loaded.insert(eastl::make_pair(peerId, loader));

    }

    return true;
}

/**
  \brief Lists the loaders whose recipe is loaded and registered.
  \param loaded  Receives each loader under its peer ID.
*/
// 0x82ECEA38
#line 156
void CharacterRecipeLoader::GetLoadedRecipes(eastl::fixed_map<__int64,CharacterRecipeLoader *,14,1,eastl::less<__int64>,eastl::allocator> &loaded)
{
    EA::Thread::AutoMutex lock(gRecipeLoadersMutex);
    for (eastl::fixed_vector<CharacterRecipeLoader *,14,1,eastl::allocator>::iterator it = gRecipeLoaders.begin(), itEnd = gRecipeLoaders.end();
         it != itEnd; ++it)
    {
        CharacterRecipeLoader *loader = *it;
        if (loader->IsLoaded() && loader->mIsRegistered)
        {
            loaded[loader->mRegisteredId] = loader;
        }
    }
}

/// Adds the loader to gRecipeLoaders (asserts there is room).
// 0x82ECD028
#line 179
CharacterRecipeLoader::CharacterRecipeLoader()
    : mState(State_Unloaded), mAssetID(assman::kNullAssetID), mRecipe(NULL), mRegisteredId(-1)
    , mIsRegistered(false), mRegisterOnComplete(false), mUnloadNotification(NULL)
{

    gRecipeLoadersMutex.Lock();
    XCORE_ASSERT_MSG(gRecipeLoaders.size() < gRecipeLoaders.capacity(), "Too many recipe loaders!\n");
    gRecipeLoaders.push_back(this);
    gRecipeLoadersMutex.Unlock();

}

/// Removes the loader from gRecipeLoaders, then waits for a load to finish and unloads the recipe,
/// waiting for the unload.
// 0x82ECC030
#line 193
CharacterRecipeLoader::~CharacterRecipeLoader()
{


    gRecipeLoadersMutex.Lock();
    eastl::fixed_vector<CharacterRecipeLoader *,14,1,eastl::allocator>::iterator it = eastl::find(gRecipeLoaders.begin(), gRecipeLoaders.end(), this);
    XCORE_ASSERT_MSG(it != gRecipeLoaders.end(), "Unknown or corrupted recipe loader list!!!\n");
    xcore::vector_eraseback(gRecipeLoaders, it);
    gRecipeLoadersMutex.Unlock();


    if (IsLoading())
    {
        XCORE_SPAM("CharacterRecipeLoader: Warning deleting loading character loader\n");
        BlockOnLoad();
    }


    if (IsLoaded())
    {
        Unload(NULL);
    }

    if (IsUnloading())
    {
        XCORE_SPAM("CharacterRecipeLoader: Warning sync unload in loader destructor!\n");
        BlockOnUnload();
    }
}

/// Loads the recipe (LoadImpl); the loader must be unloaded.
// 0x82EB72D8
void CharacterRecipeLoader::Load()
{
    EA::Thread::AutoMutex lock(gRecipeLoadersMutex);
    XCORE_ASSERT(GetState() == State_Unloaded);
    LoadImpl();
    XCORE_ASSERT(GetState() != State_Unloaded);
}

/**
  \brief Loads the recipe and registers it under a peer ID once it is loaded (OnComplete).
  \param registerId  The peer the recipe belongs to.
*/
// 0x82EB7398
#line 236
void CharacterRecipeLoader::LoadAndRegister(__int64 registerId)
{
    mRegisteredId = registerId;
    mRegisterOnComplete = true;
    Load();
}

/**
  \brief Starts unloading the loaded recipe: a registered recipe is first deregistered from the
         presentation (OnComplete then unloads it), any other is unloaded at once.
  \param unloadNotification  Called once the recipe is unloaded (may be NULL).
*/
// 0x82ECA630
#line 244
void CharacterRecipeLoader::Unload(void (*unloadNotification)())
{
    EA::Thread::AutoMutex lock(gRecipeLoadersMutex);
    XCORE_ASSERT(GetState() == State_Loaded);
    if (IsLoaded())
    {
        SetState(State_UnloadingPres);

        mUnloadNotification = unloadNotification;

        if (mIsRegistered)
        {
            // The presentation calls back (OnComplete) once it has let go of the recipe.
            cMsgAssetPresDRegSchema msg(mAssetID, mRegisteredId, this);
            Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(msg);
        }
        else
        {

            UnloadRecipe();
        }
    }
}

/**
  \brief Registers the loaded recipe under a peer ID with the presentation.
  \param peerId  The peer the recipe belongs to.
*/
// 0x82EC0E70
#line 270
void CharacterRecipeLoader::Register(__int64 peerId)
{
    XCORE_ASSERT(mAssetID != assman::kNullAssetID);
    XCORE_ASSERT(GetState() == State_Loaded);


    mIsRegistered = true;
    mRegisteredId = peerId;
    cMsgAssetPresRegSchema msg(mAssetID, peerId);
    Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(msg);
}

/**
  \brief Applies the loaded recipe's attributes to a player (ApplyAttributesImpl).
  \param playerId  The player.
*/
// 0x82EB73B0
#line 284
void CharacterRecipeLoader::ApplyAttributes(int playerId)
{
    XCORE_ASSERT(GetState() == State_Loaded);
    ApplyAttributesImpl(playerId);
}

/// Waits (1 ms sleeps) until the recipe is no longer loading; not from the render thread.
// 0x82EBADC0
void CharacterRecipeLoader::BlockOnLoad()
{
    void *threadId = EA::Thread::GetThreadId(); XCORE_ASSERT_MSG(threadId != Sk8::SK8App->GetRenderThreadId(), "Error: Recipe loaded from render thread, lockup will occur!\n");
    while (IsLoading())
    {
        EA::Thread::ThreadSleep(1);
    }
}

/// Waits (1 ms sleeps) until the recipe is no longer unloading; not from the render thread.
// 0x82EBAEA0
void CharacterRecipeLoader::BlockOnUnload()
{
    void *threadId = EA::Thread::GetThreadId(); XCORE_ASSERT_MSG(threadId != Sk8::SK8App->GetRenderThreadId(), "Error: Recipe unloaded from render thread, lockup will occur!\n");
    while (IsUnloading())
    {
        EA::Thread::ThreadSleep(1);
    }
}

/**
  \brief Asset request callback of the loader's own requests: a load finished (the recipe is
         registered as an asset), the presentation released the recipe, or the recipe was unloaded.
  \param assetId  The recipe's asset.
*/
// 0x82ECA788
#line 314
void CharacterRecipeLoader::OnComplete(assman::cAssetID assetId)
{
    switch (GetState())
    {
        case State_UnloadingPres:

            XCORE_SPAM("CharacterRecipeLoader: Unload presentation complete for %s, asset id %#I64x\n", mRecipe->GetSchemaName(), GetAssetID());
            // The presentation let go: unload the recipe itself.
            UnloadRecipe();
            break;

        case State_UnloadingRecipe:

            XCORE_SPAM("CharacterRecipeLoader: Unload completed for asset with id %#I64x\n", assetId);
            SetState(State_Unloaded);
            if (mUnloadNotification != NULL)
            {
                mUnloadNotification();
            }
            break;

        case State_Loading:


            mAssetID = assetId;
            mRecipe = SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryObject<CharacterSchema>(mAssetID);
            XCORE_ASSERT_MSG(mRecipe != NULL, "Registed a NULL recipe!\n");
            XCORE_SPAM("CharacterRecipeLoader: Load complete for %s\n", mRecipe->GetSchemaName());


            LoadCompleteImpl();


            SetState(State_Loaded);

            if (mRegisterOnComplete)
            {
                Register(mRegisteredId);
            }
            break;

        default:
            XCORE_ASSERT_MSG(false, "Unknown recipe state %d in callback! PANIC\n", mState);
    }
}

/// Unloads the recipe after the presentation released it; OnComplete is told when it is unloaded.
// 0x82EC8C48
void CharacterRecipeLoader::UnloadRecipe()
{
    XCORE_ASSERT(GetState() == State_UnloadingPres);
    XCORE_ASSERT(mRecipe != NULL);

    SetState(State_UnloadingRecipe);

    SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> >::Get().RequestUnload(mRecipe, this);

    mRecipe = NULL;
    mAssetID = assman::kNullAssetID;
}

/**
  \brief Loads the recipe from a schema file; OnComplete is told when its assets are loaded.
  \param schemaName   The schema.
  \param category     Its category.
  \param memCategory  Memory category of the loaded schema.
*/
// 0x82EC8D58
#line 377
void CharacterRecipeLoader::LoadSchemaFromFile(const char *schemaName, const CharacterSchema::Category category, xcore::MemCategoryID memCategory)
{
    XCORE_ASSERT(GetState() == State_Unloaded);
    SetState(State_Loading);
    SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> >::Get().LoadSchemaFromFile(schemaName, category, NULL, this, memCategory, NULL, CharacterSchema::CloneType_NoClone);
}

/**
  \brief Loads the recipe from a packed schema; OnComplete is told when its assets are loaded.
  \param schemaName   Name of the schema.
  \param bs           The packed schema.
  \param memCategory  Memory category of the loaded schema.
*/
// 0x82EDA8A0
#line 386
void CharacterRecipeLoader::LoadSchemaFromByteStream(const char *schemaName, Sk8::ByteStream &bs, xcore::MemCategoryID memCategory)
{
    XCORE_ASSERT(GetState() == State_Unloaded);
    SetState(State_Loading);
    SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> >::Get().LoadSchemaFromByteStream(schemaName, bs, this, memCategory);
}

/**
  \brief Creates the recipe from a base schema with a model and material variant per component;
         OnComplete is told when its assets are loaded.
  \param baseSchema  The schema the recipe is made from (locked meanwhile).
  \param name        Name of the recipe.
  \param assets      Component name -> (model, material variant).
  \param cloneType   How the recipe clones the base schema's instances.
*/
// 0x82ED78F0
#line 395
void CharacterRecipeLoader::CreateRecipeByComponentModelAndMaterialVariant(CharacterSchema *baseSchema, const char *name, const xcore::xmap<Util::PooledString,eastl::pair<assman::cAssetID,assman::cAssetID>,38,0,eastl::less<Util::PooledString> > &assets, CharacterSchema::tInstanceCloneType cloneType)
{
    XCORE_ASSERT(GetState() == State_Unloaded);
    SetState(State_Loading);
    baseSchema->Lock(__FILE__, __LINE__);
    baseSchema->CreateRecipeByComponentModelAndMaterialVariant(name, assets, this, cloneType);
    baseSchema->Unlock();
}

} // namespace Schema
