// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgUseCaCAsSkater: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGUSECACASSKATER_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGUSECACASSKATER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"

/// Sent by Schema::SerializedRecipeLoader::LoadCompleteImpl when a skater recipe has loaded, to
/// Sk8::Presentation::ReceiveUseCaCAsSkaterMsg, which finalizes and flushes the create-a-character
/// presentation (CACPresentation::FinalizeCAC, Flush) and registers recipe fRecipeID for the skater
/// of peer fPeerID (SkaterPresentation::RegRecipe).
class cMsgUseCaCAsSkater : public Hermes::Message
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

    // 0x827B07A0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x7637653F);    // EventSys::Hash32("cMsgUseCaCAsSkater")
    }

    // 0x827B07B8
    cMsgUseCaCAsSkater(assman::cAssetID _RecipeID, __int64 _PeerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgUseCaCAsSkater), 0)
        , fRecipeID(_RecipeID)
        , fPeerID(_PeerID)
    {
    }

    // 0x82E47F80
    assman::cAssetID GetRecipeID() const
    {
        return fRecipeID;
    }

    void SetRecipeID(assman::cAssetID);

    // 0x82E47F90
    __int64 GetPeerID() const
    {
        return fPeerID;
    }

    void SetPeerID(__int64);

    // 0x827B07F0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGUSECACASSKATER_H
