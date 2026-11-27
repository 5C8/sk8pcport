// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetPresDRegArena: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESDREGARENA_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESDREGARENA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"
#include "generated/eventsys/messages/cmsgassetpresregarena.h"
/// Sent by cPresAssetLoader::AssetDAct, cSimPresAssetLoader::AssetDAct and
/// cGameAssetManager::SendPresDRegArenaMsg to Sk8::PresThreadMsgMan: deregisters the arena fArenaID
/// on the presentation thread.
class cMsgAssetPresDRegArena : public Hermes::Message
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

    // 0x827A8300
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xDBEFFA66);    // EventSys::Hash32("cMsgAssetPresDRegArena")
    }

    // 0x827A8318
    cMsgAssetPresDRegArena(assman::cAssetID _ArenaID)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetPresDRegArena), 0)
        , fArenaID(_ArenaID)
    {
    }

    // 0x82CAD198
    assman::cAssetID GetArenaID() const
    {
        return fArenaID;
    }

    void SetArenaID(assman::cAssetID);

    // 0x827A8350
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESDREGARENA_H
