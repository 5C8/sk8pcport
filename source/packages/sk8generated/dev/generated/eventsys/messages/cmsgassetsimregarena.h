// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetSimRegArena: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMREGARENA_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMREGARENA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"

/// Sent by cSimAssetLoader::AssetAct, cSimPresAssetLoader::AssetAct and
/// cGameAssetManager::SendSimRegArenaMsg to Sk8::SimThreadMsgMan: registers the arena fArenaID on
/// the sim thread.
class cMsgAssetSimRegArena : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 2,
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

    // 0x827A8BC0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x401FB250);    // EventSys::Hash32("cMsgAssetSimRegArena")
    }

    // 0x827A8BD8
    cMsgAssetSimRegArena(assman::cAssetID _ArenaID)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetSimRegArena), 0)
        , fArenaID(_ArenaID)
    {
    }

    // 0x82CAD698
    assman::cAssetID GetArenaID() const
    {
        return fArenaID;
    }

    void SetArenaID(assman::cAssetID);

    // 0x827A8C10
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMREGARENA_H
