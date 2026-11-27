// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SimThreadMsgMan: receives the messages addressed to the simulation thread (asset
/// registration and pause requests).

#include "simthreadmsgs.h"

#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "generated/eventsys/messages/cmsgassetsimcallback.h"
#include "generated/eventsys/messages/cmsgassetsimdregarena.h"
#include "generated/eventsys/messages/cmsgassetsimdregcollection.h"
#include "generated/eventsys/messages/cmsgassetsimdregschema.h"
#include "generated/eventsys/messages/cmsgassetsimregarena.h"
#include "generated/eventsys/messages/cmsgassetsimregcollection.h"
#include "generated/eventsys/messages/cmsgassetsimregschema.h"
#include "generated/eventsys/messages/cmsgpausesim.h"
#include "main/pauseman.h"
#include "sim/sim.h"

namespace Sk8 {

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;
typedef SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > > TheSimulation;
typedef SingletonHolder<PauseMan, DynamicMemorySingletonTypeTraits<PauseMan> > PauseManSingleton;

/**
  \brief Registers the handlers of the simulation thread's messages on its broadcaster.
*/
// 0x82CB8A78
SimThreadMsgMan::SimThreadMsgMan()
{
    mRegArenaHandle = mBroadcaster.AddHandler(this, &SimThreadMsgMan::ReceiveRegArenaMsg, 0);
    mDRegArenaHandle = mBroadcaster.AddHandler(this, &SimThreadMsgMan::ReceiveDRegArenaMsg, 0);
    mRegCollectionHandle = mBroadcaster.AddHandler(this, &SimThreadMsgMan::ReceiveRegCollectionMsg, 0);
    mDRegCollectionHandle = mBroadcaster.AddHandler(this, &SimThreadMsgMan::ReceiveDRegCollectionMsg, 0);
    mRegSchemaHandle = mBroadcaster.AddHandler(this, &SimThreadMsgMan::ReceiveRegSchemaMsg, 0);
    mDRegSchemaHandle = mBroadcaster.AddHandler(this, &SimThreadMsgMan::ReceiveDRegSchemaMsg, 0);
    mPauseSimHandle = mBroadcaster.AddHandler(this, &SimThreadMsgMan::ReceivePauseSimMsg, 0);
    mCallbackHandle = mBroadcaster.AddHandler(this, &SimThreadMsgMan::ReceiveCallbackMsg, 0);
}

/**
  \brief Unregisters the asset and pause handlers first; the members' destructors release the
         callback handler and the broadcaster.
*/
// 0x82CAF818
SimThreadMsgMan::~SimThreadMsgMan()
{
    mDRegCollectionHandle.Release();
    mRegCollectionHandle.Release();
    mDRegArenaHandle.Release();
    mRegArenaHandle.Release();
    mRegSchemaHandle.Release();
    mDRegSchemaHandle.Release();
    mPauseSimHandle.Release();
}

/**
  \brief Registers an arena with the simulation, when both exist.
  \param msg  The arena.
*/
// 0x82CB2CF8
void SimThreadMsgMan::ReceiveRegArenaMsg(const cMsgAssetSimRegArena &msg)
{
    cArena *arena = GameAssetManagerSingleton::Get().GetRegistryObject<cArena>(msg.GetArenaID());
    if (arena != NULL && TheSimulation::IsValid())
    {
        TheSimulation::Get().RegArena(arena);
    }
}

/**
  \brief Unregisters an arena from the simulation, when both exist.
  \param msg  The arena.
*/
// 0x82CB2DA8
void SimThreadMsgMan::ReceiveDRegArenaMsg(const cMsgAssetSimDRegArena &msg)
{
    cArena *arena = GameAssetManagerSingleton::Get().GetRegistryObject<cArena>(msg.GetArenaID());
    if (arena != NULL && TheSimulation::IsValid())
    {
        TheSimulation::Get().DRegArena(arena);
    }
}

/**
  \brief Registers every arena of a collection with the simulation.
  \param msg  The collection.
*/
// 0x82CB2E58
void SimThreadMsgMan::ReceiveRegCollectionMsg(const cMsgAssetSimRegCollection &msg)
{
    cCollection *collection = GameAssetManagerSingleton::Get().GetRegistryObject<cCollection>(msg.GetCollectionID());
    if (collection != NULL)
    {
        for (cAssetList::cTypeIterator it = collection->Begin(assman::kInvalidAssetType); it.Asset() != NULL; it.Next(assman::kInvalidAssetType))
        {
            cArena *arena = static_cast<cArena *>(it.Asset()->AssetDataPtr());
            if (arena != NULL && TheSimulation::IsValid())
            {
                TheSimulation::Get().RegArena(arena);
            }
        }
    }
}

/**
  \brief Unregisters every arena of a collection from the simulation.
  \param msg  The collection.
*/
// 0x82CB2F68
void SimThreadMsgMan::ReceiveDRegCollectionMsg(const cMsgAssetSimDRegCollection &msg)
{
    cCollection *collection = GameAssetManagerSingleton::Get().GetRegistryObject<cCollection>(msg.GetCollectionID());
    if (collection != NULL)
    {
        for (cAssetList::cTypeIterator it = collection->Begin(assman::kInvalidAssetType); it.Asset() != NULL; it.Next(assman::kInvalidAssetType))
        {
            cArena *arena = static_cast<cArena *>(it.Asset()->AssetDataPtr());
            if (arena != NULL && TheSimulation::IsValid())
            {
                TheSimulation::Get().DRegArena(arena);
            }
        }
    }
}

// 0x82CAD718
void SimThreadMsgMan::ReceiveCallbackMsg(const cMsgAssetSimCallback &msg)
{
    if (msg.GetCallback() != NULL)
    {
        msg.GetCallback()->OnComplete(msg.GetAssetID());
    }
}

/**
  \brief Registers a character recipe (schema) with the simulation.
  \param msg  The recipe.
*/
// 0x82CB3078
void SimThreadMsgMan::ReceiveRegSchemaMsg(const cMsgAssetSimRegSchema &msg)
{
    Schema::CharacterSchema *recipe = GameAssetManagerSingleton::Get().GetRegistryObject<Schema::CharacterSchema>(msg.GetRecipeID());
    if (recipe != NULL)
    {
        TheSimulation::Get().RegRecipe(recipe);
    }
}

/**
  \brief Unregisters a character recipe (schema) from the simulation.
  \param msg  The recipe.
*/
// 0x82CB3138
void SimThreadMsgMan::ReceiveDRegSchemaMsg(const cMsgAssetSimDRegSchema &msg)
{
    Schema::CharacterSchema *recipe = GameAssetManagerSingleton::Get().GetRegistryObject<Schema::CharacterSchema>(msg.GetRecipeID());
    if (recipe != NULL)
    {
        TheSimulation::Get().DRegRecipe(recipe);
    }
}

/**
  \brief Pushes or pulls a pause state of the simulation.
  \param msg  Whether to pause, and the pause state.
*/
// 0x82CB31F8
void SimThreadMsgMan::ReceivePauseSimMsg(const cMsgPauseSim &msg)
{
    if (msg.GetPauseOn())
    {
        PauseManSingleton::Get().Push(msg.GetPauseState());
    }
    else
    {
        PauseManSingleton::Get().Pull(msg.GetPauseState());
    }
}

} // namespace Sk8
