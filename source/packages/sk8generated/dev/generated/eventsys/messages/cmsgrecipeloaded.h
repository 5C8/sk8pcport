// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgRecipeLoaded: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGRECIPELOADED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGRECIPELOADED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"
#include "be/cac/cacmorphparams.h"
/// Sent by SchemaManager::UpdateRequest when an asset recipe has loaded, to
/// Sk8::CACSelectionRing::ReceiveRecipeLoadedMessage (handler added by CACSelectionRing::Load),
/// which finds the ring item of fAssetID nearest the selected item and marks it loaded with that
/// asset (eRingAssetStatus_Loaded).
class cMsgRecipeLoaded : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 8,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        assman::cAssetID fAssetID;

        StaticData(EventSys::Hash32, assman::cAssetID);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fAssetID;

public:
    static unsigned int _GetSize();

    // 0x827AD880
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x7D6C6ABD);    // EventSys::Hash32("cMsgRecipeLoaded")
    }

    // 0x827AD898
    cMsgRecipeLoaded(assman::cAssetID _AssetID)
        : Hermes::Message(_GetKind(), sizeof(cMsgRecipeLoaded), 0)
        , fAssetID(_AssetID)
    {
    }

    // 0x83839330
    assman::cAssetID GetAssetID() const
    {
        return fAssetID;
    }

    void SetAssetID(assman::cAssetID);

    // 0x827AD8D0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGRECIPELOADED_H
