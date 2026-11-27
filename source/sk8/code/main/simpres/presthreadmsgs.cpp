// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PresThreadMsgMan: receives the messages addressed to the presentation thread (time
/// controller switches, game load/unload, asset registration, skater presentation flushes and
/// display settings). The #line directives put each assert on the line the binary passes.

#include "presthreadmsgs.h"

#include "cactimecontroller.h"
#include "encodertimecontroller.h"
#include "manualtimecontroller.h"
#include "realtimecontroller.h"
#include "streamercontroller.h"
#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "assman/asset.h"
#include "generated/eventsys/messages/cmsgassetdeferpresregarena.h"
#include "generated/eventsys/messages/cmsgassetprescallback.h"
#include "generated/eventsys/messages/cmsgassetprescollection.h"
#include "generated/eventsys/messages/cmsgassetpresdregarena.h"
#include "generated/eventsys/messages/cmsgassetpresdregcollection.h"
#include "generated/eventsys/messages/cmsgassetpresdreglwschema.h"
#include "generated/eventsys/messages/cmsgassetpresdregschema.h"
#include "generated/eventsys/messages/cmsgassetpresregarena.h"
#include "generated/eventsys/messages/cmsgassetpresregcollection.h"
#include "generated/eventsys/messages/cmsgassetpresreglwschema.h"
#include "generated/eventsys/messages/cmsgassetpresregschema.h"
#include "generated/eventsys/messages/cmsgbrightnessvalue.h"
#include "generated/eventsys/messages/cmsgcheatstate.h"
#include "generated/eventsys/messages/cmsgentercactime.h"
#include "generated/eventsys/messages/cmsgenterencodertime.h"
#include "generated/eventsys/messages/cmsgentermanualtime.h"
#include "generated/eventsys/messages/cmsgenterrealtime.h"
#include "generated/eventsys/messages/cmsgflushdefaultskaterpres.h"
#include "generated/eventsys/messages/cmsgflushskaterpres.h"
#include "generated/eventsys/messages/cmsgfunmetertoggle.h"
#include "generated/eventsys/messages/cmsgpresgameload.h"
#include "generated/eventsys/messages/cmsgpresgameunload.h"
#include "generated/eventsys/messages/cmsgproxyupdate.h"
#include "main/simpres/interfaces/idatasysclient.h"
#include "main/sk8appman.h"
#include "presentation/presentation.h"
#include "render/renderman.h"

namespace Sk8 {

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;

/// What cMsgAssetPresCollection asks for each of its collections.
enum
{
    kCollectionState_Unchanged = -1,    ///< Leave the collection alone.
    kCollectionState_Unregister = 0,    ///< Unregister the collection's arenas.
    kCollectionState_Register = 1,      ///< Register the collection's arenas.
};

/**
  \brief Registers the handlers of the presentation thread's messages on its broadcaster.
*/
// 0x82CBB420
PresThreadMsgMan::PresThreadMsgMan()
{
    mEnterRealTimeHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveEnterRealTimeMsg, 0);
    mEnterManualTimeHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveEnterManualTimeMsg, 0);
    mEnterEncoderTimeHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveEnterEncoderTimeMsg, 0);
    mEnterCaCTimeHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveEnterCaCTimeMsg, 0);
    mGameLoadHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveGameLoadMsg, 0);
    mGameUnloadHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveGameUnloadMsg, 0);
    mDeferRegArenaHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveDeferRegArenaMsg, 0);
    mRegArenaHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveRegArenaMsg, 0);
    mDRegArenaHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveDRegArenaMsg, 0);
    mCollectionHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveCollectionMsg, 0);
    mProxyUpdateHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveProxyUpdateMsg, 0);
    mRegSchemaHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveRegSchemaMsg, 0);
    mDRegSchemaHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveDRegSchemaMsg, 0);
    mRegLWSchemaHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveRegLWSchemaMsg, 0);
    mDRegLWSchemaHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveDRegLWSchemaMsg, 0);
    mFlushSkaterPresHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveFlushSkaterPresMsg, 0);
    mFlushDefaultSkaterPresHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveFlushDefaultSkaterPresMsg, 0);
    mReceiveCheatStateHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveCheatStateMsg, 0);
    mScreenBrightnessStateHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveScreenBrightnessMsg, 0);
    mFunMeterHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveFunMeterToggleMsg, 0);
    mCallbackHandle = mBroadcaster.AddHandler(this, &PresThreadMsgMan::ReceiveCallbackMsg, 0);
}

/**
  \brief Unregisters the time controller, game, asset and skater handlers first; the members'
         destructors release the rest.
*/
// 0x82CBBF48
PresThreadMsgMan::~PresThreadMsgMan()
{
    mEnterRealTimeHandle.Release();
    mEnterManualTimeHandle.Release();
    mEnterEncoderTimeHandle.Release();
    mEnterCaCTimeHandle.Release();
    mGameUnloadHandle.Release();
    mGameLoadHandle.Release();
    mCollectionHandle.Release();
    mDRegCollectionHandle.Release();
    mRegCollectionHandle.Release();
    mDRegArenaHandle.Release();
    mRegArenaHandle.Release();
    mDeferRegArenaHandle.Release();
    mRegSchemaHandle.Release();
    mDRegSchemaHandle.Release();
    mRegLWSchemaHandle.Release();
    mDRegLWSchemaHandle.Release();
    mFlushSkaterPresHandle.Release();
    mReceiveCheatStateHandle.Release();
}

/**
  \brief Switches the presentation to live play: a real-time controller and the game's streamer
         controller.
*/
// 0x82CB52C0
void PresThreadMsgMan::ReceiveEnterRealTimeMsg(const cMsgEnterRealTime &msg)
{
    Presentation::Get()->GetDataSys().SetTimeController(new RealTimeController(Presentation::Get()->GetDataSys()));
    Presentation::Get()->GetDataSys().SetStreamerController(CreateGameStreamerController());
}

/**
  \brief Switches the presentation to the replay editor: a manual time controller and the game's
         streamer controller.
*/
// 0x82CBB2A8
void PresThreadMsgMan::ReceiveEnterManualTimeMsg(const cMsgEnterManualTime &msg)
{
    Presentation::Get()->GetDataSys().SetTimeController(new ManualTimeController(Presentation::Get()->GetDataSys()));
    Presentation::Get()->GetDataSys().SetStreamerController(CreateGameStreamerController());
}

/**
  \brief Switches the presentation to replay video encoding over the message's frame range: an
         encoder time controller and the game's streamer controller.
*/
// 0x82CB9FC0
void PresThreadMsgMan::ReceiveEnterEncoderTimeMsg(const cMsgEnterEncoderTime &msg)
{
    Presentation::Get()->GetDataSys().SetTimeController(new EncoderTimeController(Presentation::Get()->GetDataSys(), msg.GetStartFrameNumber(), msg.GetEndFrameNumber(), msg.GetVideoFrameStride()));
    Presentation::Get()->GetDataSys().SetStreamerController(CreateGameStreamerController());
}

/**
  \brief Switches the presentation to create-a-skater: the CaC time controller (the streamer
         controller stays).
*/
// 0x82CB2C80
void PresThreadMsgMan::ReceiveEnterCaCTimeMsg(const cMsgEnterCaCTime &msg)
{
    Presentation::Get()->GetDataSys().SetTimeController(new CAC_TimeController());
}

// 0x82CAD528
void PresThreadMsgMan::ReceiveGameLoadMsg(const cMsgPresGameLoad &msg)
{
    Presentation::Get()->GameLoad();
}

// 0x82CAD538
void PresThreadMsgMan::ReceiveGameUnloadMsg(const cMsgPresGameUnload &msg)
{
    Presentation::Get()->GameUnload();
}

/**
  \brief Counts a reference to an arena and, for the first one, queues its registration with the
         presentation, which calls the callback once done; a further reference completes at once.
  \param msg  The arena and the callback to complete.
*/
// 0x82CBA098
void PresThreadMsgMan::ReceiveDeferRegArenaMsg(const cMsgAssetDeferPresRegArena &msg)
{
    Presentation *pPresentation = Presentation::Get();
#line 129
    XCORE_ASSERT(pPresentation);

    if (mAssetRefCounter.AddAsset(msg.GetArenaID()))
    {
        cArena *arena = GameAssetManagerSingleton::Get().GetRegistryObject<cArena>(msg.GetArenaID());
#line 134
        XCORE_ASSERT(arena);
        pPresentation->RegDeferredArena(msg.GetArenaID(), arena, msg.GetCallback());
    }
    else
    {
        msg.GetCallback()->OnComplete(assman::kInvalidAssetID);
    }
}

/**
  \brief Counts a reference to an arena and registers it with the presentation on the first one.
  \param msg  The arena.
*/
// 0x82CBA1D8
void PresThreadMsgMan::ReceiveRegArenaMsg(const cMsgAssetPresRegArena &msg)
{
    if (mAssetRefCounter.AddAsset(msg.GetArenaID()))
    {
        cArena *arena = GameAssetManagerSingleton::Get().GetRegistryObject<cArena>(msg.GetArenaID());
        if (arena != NULL && Presentation::Get() != NULL)
        {
            Presentation::Get()->RegArena(msg.GetArenaID(), arena);
        }
    }
}

/**
  \brief Drops a reference to an arena and unregisters it from the presentation with the last one.
  \param msg  The arena.
*/
// 0x82CB89A8
void PresThreadMsgMan::ReceiveDRegArenaMsg(const cMsgAssetPresDRegArena &msg)
{
    if (mAssetRefCounter.RemAsset(msg.GetArenaID()))
    {
        cArena *arena = GameAssetManagerSingleton::Get().GetRegistryObject<cArena>(msg.GetArenaID());
        if (arena != NULL && Presentation::Get() != NULL)
        {
            Presentation::Get()->DRegArena(arena);
        }
    }
}

/**
  \brief Registers or unregisters the arenas of a collection with the presentation, counting
         references per arena (an arena is registered with its first reference and unregistered
         with its last). A deferred registration only flushes the arenas queued by
         ReceiveDeferRegArenaMsg.
  \param assetID   The collection.
  \param state     kCollectionState_Unregister or kCollectionState_Register.
  \param deferred  Whether the collection's arenas were registered deferred.
*/
// 0x82CBA290
void PresThreadMsgMan::ProcessCollection(assman::cAssetID assetID, int state, bool deferred)
{
    Presentation *pPresentation = Presentation::Get();
#line 179
    XCORE_ASSERT(pPresentation);

    cCollection *collection = GameAssetManagerSingleton::Get().GetRegistryObject<cCollection>(assetID);
#line 182
    XCORE_ASSERT(collection);

    switch (state)
    {
        case kCollectionState_Unregister:
        {
            for (cAssetList::cTypeIterator it = collection->Begin(assman::kInvalidAssetType); it.Asset() != NULL; it.Next(assman::kInvalidAssetType))
            {
                if (mAssetRefCounter.RemAsset(it.Asset()->AssetID()))
                {
                    cArena *arena = static_cast<cArena *>(it.Asset()->AssetDataPtr());
#line 192
                    XCORE_ASSERT(arena);
                    pPresentation->DRegArena(arena);
                }
            }
            break;
        }

        case kCollectionState_Register:
        {
            if (deferred)
            {
                pPresentation->FlushDeferredArenas();
            }
            else
            {
                for (cAssetList::cTypeIterator it = collection->Begin(assman::kInvalidAssetType); it.Asset() != NULL; it.Next(assman::kInvalidAssetType))
                {
                    if (mAssetRefCounter.AddAsset(it.Asset()->AssetID()))
                    {
                        cArena *arena = static_cast<cArena *>(it.Asset()->AssetDataPtr());
#line 211
                        XCORE_ASSERT(arena);
                        pPresentation->RegArena(it.Asset()->AssetID(), arena);
                    }
                }
            }
            break;
        }

        default:
#line 220
            XCORE_ASSERT(0);
            break;
    }
}

/**
  \brief Applies the collection changes of a streaming step (high, low and proxy level of detail),
         reports each change to the presentation thread's listeners (cMsgAssetPresRegCollection or
         cMsgAssetPresDRegCollection) and posts each level's callback.
  \param msg  The state, collection and callback of each level; whether the high level is deferred.
*/
// 0x82CBA580
void PresThreadMsgMan::ReceiveCollectionMsg(const cMsgAssetPresCollection &msg)
{
    if (msg.GetHighState() != kCollectionState_Unchanged)
    {
        ProcessCollection(msg.GetHighID(), msg.GetHighState(), msg.GetDeferred());

        if (msg.GetHighState() == kCollectionState_Unregister)
        {
            cMsgAssetPresDRegCollection pmsg(msg.GetHighID());
            SK8App->GetPresThreadBroadcaster().SendMsg(pmsg);
        }
        else
        {
            cMsgAssetPresRegCollection pmsg(msg.GetHighID());
            SK8App->GetPresThreadBroadcaster().SendMsg(pmsg);
        }

        if (msg.GetHighCallback() != NULL)
        {
            cMsgAssetPresCallback pcmsg(msg.GetHighID(), msg.GetHighCallback());
            SK8App->GetPresThreadBroadcaster().SendMsg(pcmsg);
        }
    }

    if (msg.GetLowState() != kCollectionState_Unchanged)
    {
        ProcessCollection(msg.GetLowID(), msg.GetLowState(), false);

        if (msg.GetLowState() == kCollectionState_Unregister)
        {
            cMsgAssetPresDRegCollection pmsg(msg.GetLowID());
            SK8App->GetPresThreadBroadcaster().SendMsg(pmsg);
        }
        else
        {
            cMsgAssetPresRegCollection pmsg(msg.GetLowID());
            SK8App->GetPresThreadBroadcaster().SendMsg(pmsg);
        }

        if (msg.GetLowCallback() != NULL)
        {
            cMsgAssetPresCallback pcmsg(msg.GetLowID(), msg.GetLowCallback());
            SK8App->GetPresThreadBroadcaster().SendMsg(pcmsg);
        }
    }

    if (msg.GetProxyState() != kCollectionState_Unchanged)
    {
        ProcessCollection(msg.GetProxyID(), msg.GetProxyState(), false);

        if (msg.GetProxyState() == kCollectionState_Unregister)
        {
            cMsgAssetPresDRegCollection pmsg(msg.GetProxyID());
            SK8App->GetPresThreadBroadcaster().SendMsg(pmsg);
        }
        else
        {
            cMsgAssetPresRegCollection pmsg(msg.GetProxyID());
            SK8App->GetPresThreadBroadcaster().SendMsg(pmsg);
        }

        if (msg.GetProxyCallback() != NULL)
        {
            cMsgAssetPresCallback pcmsg(msg.GetProxyID(), msg.GetProxyCallback());
            SK8App->GetPresThreadBroadcaster().SendMsg(pcmsg);
        }
    }
}

/**
  \brief Moves the world's proxy area (x and z extent) to the message's rectangle.
*/
// 0x82CAF5D0
void PresThreadMsgMan::ReceiveProxyUpdateMsg(const cMsgProxyUpdate &msg)
{
    if (Presentation::Get() != NULL)
    {
        Presentation::Get()->GetWorldPresentation().ProxyUpdate(rw::math::vpu::Vector4(msg.GetX1(), msg.GetX2(), msg.GetZ1(), msg.GetZ2()));
    }
}

// 0x82CAD548
void PresThreadMsgMan::ReceiveCallbackMsg(const cMsgAssetPresCallback &msg)
{
    if (msg.GetCallback() != NULL)
    {
        msg.GetCallback()->OnComplete(msg.GetAssetID());
    }
}

// 0x82CAF658
void PresThreadMsgMan::ReceiveRegSchemaMsg(const cMsgAssetPresRegSchema &msg)
{
    Presentation::Get()->GetSkaterPresentation().RegRecipe(msg.GetRecipeID(), msg.GetPeerID());
}

// 0x82CAF680
void PresThreadMsgMan::ReceiveDRegSchemaMsg(const cMsgAssetPresDRegSchema &msg)
{
    Presentation::Get()->GetSkaterPresentation().DRegRecipe(msg.GetRecipeID(), msg.GetPeerID());

    if (msg.GetCallback() != NULL)
    {
        msg.GetCallback()->OnComplete(msg.GetRecipeID());
    }
}

// 0x82CAD578
void PresThreadMsgMan::ReceiveRegLWSchemaMsg(const cMsgAssetPresRegLWSchema &msg)
{
}

// 0x82CAD580
void PresThreadMsgMan::ReceiveDRegLWSchemaMsg(const cMsgAssetPresDRegLWSchema &msg)
{
}

// 0x82CAF6F8
void PresThreadMsgMan::ReceiveFlushSkaterPresMsg(const cMsgFlushSkaterPres &msg)
{
    Presentation::Get()->GetSkaterPresentation().Flush(msg.GetFlushRecipes());
}

// 0x82CAF718
void PresThreadMsgMan::ReceiveFlushDefaultSkaterPresMsg(const cMsgFlushDefaultSkaterPres &msg)
{
    Presentation::Get()->GetSkaterPresentation().FlushDefault();
}

// 0x82CAD588
void PresThreadMsgMan::ReceiveCheatStateMsg(const cMsgCheatState &msg)
{
    Presentation::Get()->GetPostfxPresentation().SetCheatState(msg.GetCheatState());
}

// 0x82CAD5A8
void PresThreadMsgMan::ReceiveScreenBrightnessMsg(const cMsgBrightnessValue &msg)
{
    Render::RenderMan::Get()->GetPostFX().SetBrightnessContrast(msg.GetBrightnessValue(), 0.0f);
}

// 0x82CAD5F8
void PresThreadMsgMan::ReceiveFunMeterToggleMsg(const cMsgFunMeterToggle &msg)
{
    Render::RenderMan::Get()->GetPostFX().SetFunMeter(msg.GetFunMeterValue());
}

} // namespace Sk8
