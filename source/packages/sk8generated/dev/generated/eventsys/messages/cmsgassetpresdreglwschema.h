// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetPresDRegLWSchema: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESDREGLWSCHEMA_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESDREGLWSCHEMA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"

/// Posted by Sk8::LivingWorld::LivingWorldRecipeManager::UnloadLivingWorldModel to the presentation
/// thread (Sk8::PresThreadMsgMan, Sk8::cLivingWorldPresEntityManager): deregisters the Living World
/// schema (character recipe) fRecipeID on the presentation side.
class cMsgAssetPresDRegLWSchema : public Hermes::Message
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
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fRecipeID;

public:
    static unsigned int _GetSize();

    // 0x827A8420
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xD4F1BDAD);    // EventSys::Hash32("cMsgAssetPresDRegLWSchema")
    }

    // 0x827A8438
    cMsgAssetPresDRegLWSchema(assman::cAssetID _RecipeID)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetPresDRegLWSchema), 0)
        , fRecipeID(_RecipeID)
    {
    }

    // 0x82E8CCE0
    assman::cAssetID GetRecipeID() const
    {
        return fRecipeID;
    }

    void SetRecipeID(assman::cAssetID);

    // 0x827A8470
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESDREGLWSCHEMA_H
