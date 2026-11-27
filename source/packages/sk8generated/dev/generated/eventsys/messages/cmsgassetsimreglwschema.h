// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetSimRegLWSchema: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMREGLWSCHEMA_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMREGLWSCHEMA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"

/// Sent by Sk8::LivingWorld::LivingWorldRecipeManager::ReceiveLWSchemaCompleteMsg to
/// Sk8::LivingWorld::ModelMan::ReceiveRegLWSchemaMsg, which, once the character schema fRecipeID is
/// loaded, adds it to the Living World models as the recipe of the model fModelAttribKey
/// (ModelMan::AddRecipe).
class cMsgAssetSimRegLWSchema : public Hermes::Message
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

    // 0x827A8CE0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x904CE89D);    // EventSys::Hash32("cMsgAssetSimRegLWSchema")
    }

    // 0x827A8CF8
    cMsgAssetSimRegLWSchema(assman::cAssetID _RecipeID, unsigned __int64 _ModelAttribKey)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetSimRegLWSchema), 0)
        , fRecipeID(_RecipeID)
        , fModelAttribKey(_ModelAttribKey)
    {
    }

    // 0x82AC6FB0
    assman::cAssetID GetRecipeID() const
    {
        return fRecipeID;
    }

    void SetRecipeID(assman::cAssetID);

    // 0x827A8D30
    unsigned __int64 GetModelAttribKey() const
    {
        return fModelAttribKey;
    }

    void SetModelAttribKey(unsigned __int64);

    // 0x827A8D40
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMREGLWSCHEMA_H
