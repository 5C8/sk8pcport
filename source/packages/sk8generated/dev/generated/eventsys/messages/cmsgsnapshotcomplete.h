// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSnapshotComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSNAPSHOTCOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSNAPSHOTCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"

/// Sent by Sk8::CACPresentation::Render when a snapshot has been rendered, to
/// Sk8::FE::CaCManager::ReceiveSnapshotCompleteMessage, which, for a non-null fSnapshotAssetID,
/// encodes the snapshot image registered under it as a JPEG (quality 80), makes that the active
/// player's create-a-character thumbnail (CACBackEnd::SetThumbnail), frees the image and removes
/// the asset from the registry; then clears mbSnapshotProcessing.
class cMsgSnapshotComplete : public Hermes::Message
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
        assman::cAssetID fSnapshotAssetID;

        StaticData(EventSys::Hash32, assman::cAssetID);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fSnapshotAssetID;

public:
    static unsigned int _GetSize();

    // 0x827AF9A0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF97C8E13);    // EventSys::Hash32("cMsgSnapshotComplete")
    }

    // 0x827AF9B8
    cMsgSnapshotComplete(assman::cAssetID _SnapshotAssetID)
        : Hermes::Message(_GetKind(), sizeof(cMsgSnapshotComplete), 0)
        , fSnapshotAssetID(_SnapshotAssetID)
    {
    }

    // 0x838380F0
    assman::cAssetID GetSnapshotAssetID() const
    {
        return fSnapshotAssetID;
    }

    void SetSnapshotAssetID(assman::cAssetID);

    // 0x827AF9F0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSNAPSHOTCOMPLETE_H
