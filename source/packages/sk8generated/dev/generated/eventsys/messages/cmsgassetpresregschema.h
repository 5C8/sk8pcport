// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetPresRegSchema: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESREGSCHEMA_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESREGSCHEMA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"

/// Sent by Schema::CharacterRecipeLoader::Register to Sk8::PresThreadMsgMan::ReceiveRegSchemaMsg on
/// the presentation thread, which registers the character recipe fRecipeID of the peer fPeerID with
/// the skater presentation (SkaterPresentation::RegRecipe).
class cMsgAssetPresRegSchema : public Hermes::Message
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
        assman::cAssetID fRecipeID;
        __int64 fPeerID;

        StaticData(EventSys::Hash32, assman::cAssetID, __int64);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fRecipeID;
    __int64 fPeerID;

public:
    static unsigned int _GetSize();

    // 0x827A8718
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x7B7DD8AE);    // EventSys::Hash32("cMsgAssetPresRegSchema")
    }

    // 0x827A8730
    cMsgAssetPresRegSchema(assman::cAssetID _RecipeID, __int64 _PeerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetPresRegSchema), 0)
        , fRecipeID(_RecipeID)
        , fPeerID(_PeerID)
    {
    }

    // 0x82CAD1D8
    assman::cAssetID GetRecipeID() const
    {
        return fRecipeID;
    }

    void SetRecipeID(assman::cAssetID);

    // 0x82CAD1E8
    __int64 GetPeerID() const
    {
        return fPeerID;
    }

    void SetPeerID(__int64);

    // 0x827A8768
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESREGSCHEMA_H
