// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetPresDRegCollection: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESDREGCOLLECTION_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESDREGCOLLECTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"
#include "generated/eventsys/messages/cmsgassetpresdregarena.h"
/// Sent by Sk8::PresThreadMsgMan::ReceiveCollectionMsg to
/// Sk8::Net::Massive::ReceiveDRegCollectionMsg, which deregisters every arena of the collection
/// fCollectionID from the Massive in-game advertising client (Massive::DRegArena).
class cMsgAssetPresDRegCollection : public Hermes::Message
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
        assman::cAssetID fCollectionID;

        StaticData(EventSys::Hash32, assman::cAssetID);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fCollectionID;

public:
    static unsigned int _GetSize();

    // 0x827A8390
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x4158EE18);    // EventSys::Hash32("cMsgAssetPresDRegCollection")
    }

    // 0x827A83A8
    cMsgAssetPresDRegCollection(assman::cAssetID _CollectionID)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetPresDRegCollection), 0)
        , fCollectionID(_CollectionID)
    {
    }

    // 0x82CBCF68
    assman::cAssetID GetCollectionID() const
    {
        return fCollectionID;
    }

    void SetCollectionID(assman::cAssetID);

    // 0x827A83E0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESDREGCOLLECTION_H
