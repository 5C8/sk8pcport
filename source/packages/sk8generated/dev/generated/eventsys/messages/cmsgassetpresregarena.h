// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetPresRegArena: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESREGARENA_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESREGARENA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"

/// Sent by cPresAssetLoader::AssetAct, cSimPresAssetLoader::AssetAct and
/// cGameAssetManager::SendPresRegArenaMsg to Sk8::PresThreadMsgMan: registers the arena fArenaID on
/// the presentation thread.
class cMsgAssetPresRegArena : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 3,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        assman::cAssetID fArenaID;

        StaticData(EventSys::Hash32, assman::cAssetID);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fArenaID;

public:
    static unsigned int _GetSize();

    // 0x827A8558
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x4A4E732E);    // EventSys::Hash32("cMsgAssetPresRegArena")
    }

    // 0x827A8570
    cMsgAssetPresRegArena(assman::cAssetID _ArenaID)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetPresRegArena), 0)
        , fArenaID(_ArenaID)
    {
    }

    // 0x82CAD188
    assman::cAssetID GetArenaID() const
    {
        return fArenaID;
    }

    void SetArenaID(assman::cAssetID);

    // 0x827A85A8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESREGARENA_H
