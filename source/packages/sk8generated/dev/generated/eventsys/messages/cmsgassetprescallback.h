// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetPresCallback: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESCALLBACK_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESCALLBACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"
#include "assman/assetloader.h"
#include "generated/eventsys/messages/cmsgassetdeferpresregarena.h"
/// Sent by the asset loaders (cPresAssetLoader, cSimPresAssetLoader, cGameAssetManager) to
/// Sk8::PresThreadMsgMan: the asset request callback fCallback for the asset fAssetID, handed to
/// the presentation thread.
class cMsgAssetPresCallback : public Hermes::Message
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
        assman::cAssetID fAssetID;
        assman::cAssetRequestCallback *fCallback;

        StaticData(EventSys::Hash32, assman::cAssetID, assman::cAssetRequestCallback *);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fAssetID;
    assman::cAssetRequestCallback *fCallback;

public:
    static unsigned int _GetSize();

    // 0x827A8110
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x03058D83);    // EventSys::Hash32("cMsgAssetPresCallback")
    }

    // 0x827A8128
    cMsgAssetPresCallback(assman::cAssetID _AssetID, assman::cAssetRequestCallback *_Callback)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetPresCallback), 0)
        , fAssetID(_AssetID)
        , fCallback(_Callback)
    {
    }

    // 0x82CAD218
    assman::cAssetID GetAssetID() const
    {
        return fAssetID;
    }

    void SetAssetID(assman::cAssetID);

    // 0x827A8160
    assman::cAssetRequestCallback *GetCallback() const
    {
        return fCallback;
    }

    void SetCallback(assman::cAssetRequestCallback *);

    // 0x827A8170
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESCALLBACK_H
