// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetPresRegLWSchema: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESREGLWSCHEMA_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESREGLWSCHEMA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"

/// Posted by Sk8::LivingWorld::LivingWorldRecipeManager once a Living World schema has loaded (on
/// cMsgAssetSimLWSchemaLoadComplete) to the presentation thread (Sk8::PresThreadMsgMan,
/// Sk8::cLivingWorldPresEntityManager): registers the Living World schema (character recipe)
/// fRecipeID, with the attribute key fModelAttribKey of its Living World model, on the
/// presentation side.
class cMsgAssetPresRegLWSchema : public Hermes::Message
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
        unsigned __int64 fModelAttribKey;

        StaticData(EventSys::Hash32, assman::cAssetID, unsigned __int64);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fRecipeID;
    unsigned __int64 fModelAttribKey;

public:
    static unsigned int _GetSize();

    // 0x827A8678
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF77D73C2);    // EventSys::Hash32("cMsgAssetPresRegLWSchema")
    }

    // 0x827A8690
    cMsgAssetPresRegLWSchema(assman::cAssetID _RecipeID, unsigned __int64 _ModelAttribKey)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetPresRegLWSchema), 0)
        , fRecipeID(_RecipeID)
        , fModelAttribKey(_ModelAttribKey)
    {
    }

    // 0x82E8CCD0
    assman::cAssetID GetRecipeID() const
    {
        return fRecipeID;
    }

    void SetRecipeID(assman::cAssetID);

    // 0x827A86C8
    unsigned __int64 GetModelAttribKey() const
    {
        return fModelAttribKey;
    }

    void SetModelAttribKey(unsigned __int64);

    // 0x827A86D8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESREGLWSCHEMA_H
