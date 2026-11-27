// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSceneCharacterAssetLoaded: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSCENECHARACTERASSETLOADED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSCENECHARACTERASSETLOADED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"

/// Built by no code in the binary (only the handlers are created); handled by
/// Sk8::Scene::SceneManagerImpl::ReceiveSceneCharacterAssetLoaded (handler added by
/// SceneManagerImpl::AddEventHandlers), which looks up the Schema::CharacterSchema of recipe
/// fRecipeID in the cGameAssetManager registry and, when there is one, only prints its name and
/// category on the Scene channel, and in Lua
/// (cMsgSceneCharacterAssetLoaded_HandleMessage_LuaBinding).
class cMsgSceneCharacterAssetLoaded : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 5,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        assman::cAssetID fRecipeID;

        StaticData(EventSys::Hash32, assman::cAssetID);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fRecipeID;

public:
    static unsigned int _GetSize();

    // 0x827AE3C0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xCB1245DB);    // EventSys::Hash32("cMsgSceneCharacterAssetLoaded")
    }

    // 0x827AE3D8
    cMsgSceneCharacterAssetLoaded(assman::cAssetID _RecipeID)
        : Hermes::Message(_GetKind(), sizeof(cMsgSceneCharacterAssetLoaded), 0)
        , fRecipeID(_RecipeID)
    {
    }

    // 0x82F54830
    assman::cAssetID GetRecipeID() const
    {
        return fRecipeID;
    }

    void SetRecipeID(assman::cAssetID);

    // 0x827AE410
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSCENECHARACTERASSETLOADED_H
