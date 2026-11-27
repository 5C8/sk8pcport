// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetSimDRegCollection: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMDREGCOLLECTION_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMDREGCOLLECTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"

/// Sent by cAssetStreamManager::NotifyCollectionDReg to
/// Sk8::SimThreadMsgMan::ReceiveDRegCollectionMsg on the simulation thread, which deregisters every
/// arena of the collection fCollectionID from the simulation (Simulation::DRegArena).
class cMsgAssetSimDRegCollection : public Hermes::Message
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

    // 0x827A88D8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x84403B90);    // EventSys::Hash32("cMsgAssetSimDRegCollection")
    }

    // 0x827A88F0
    cMsgAssetSimDRegCollection(assman::cAssetID _CollectionID)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetSimDRegCollection), 0)
        , fCollectionID(_CollectionID)
    {
    }

    // 0x82CAD6C8
    assman::cAssetID GetCollectionID() const
    {
        return fCollectionID;
    }

    void SetCollectionID(assman::cAssetID);

    // 0x827A8928
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMDREGCOLLECTION_H
