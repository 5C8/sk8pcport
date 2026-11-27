// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgMorphAssetPres: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGMORPHASSETPRES_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGMORPHASSETPRES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"
#include "eventsys/runtime/eventdef.h"

/// Morph the presentation's character recipe fRecipeID: a variant of cMsgMorphAsset without the
/// morph values. Nothing in the binary builds it (no Lua post binding either). Handled only in Lua
/// (cMsgMorphAssetPres_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua creates).
class cMsgMorphAssetPres : public Hermes::Message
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

        StaticData(EventSys::Hash32, assman::cAssetID);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[1];
private:
    assman::cAssetID fRecipeID;

public:
    static unsigned int _GetSize();

    // 0x827AB890
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x0961FE3B);    // EventSys::Hash32("cMsgMorphAssetPres")
    }

    // 0x827AB8A8
    cMsgMorphAssetPres(assman::cAssetID _RecipeID)
        : Hermes::Message(_GetKind(), sizeof(cMsgMorphAssetPres), 0)
        , fRecipeID(_RecipeID)
    {
    }

    assman::cAssetID GetRecipeID() const;

    void SetRecipeID(assman::cAssetID);

    // 0x827AB8E0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGMORPHASSETPRES_H
