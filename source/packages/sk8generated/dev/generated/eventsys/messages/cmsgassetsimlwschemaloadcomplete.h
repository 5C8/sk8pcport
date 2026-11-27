// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetSimLWSchemaLoadComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMLWSCHEMALOADCOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMLWSCHEMALOADCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetid.h"
#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::LivingWorld::LivingWorldRecipeManager::cLivingWorldSchemaRequest::OnComplete when a
/// living-world recipe schema has loaded, through the thread-safe single-port broadcaster, to
/// LivingWorldRecipeManager::ReceiveLWSchemaCompleteMsg (handler added by the
/// LivingWorldRecipeManager constructor), which stores fRecipeID in the info of recipe
/// fRecipeHashName, counts one load request finished, advances the recipe's status and
/// (conditionally) registers the schema with the simulation and presentation threads
/// (cMsgAssetSimRegLWSchema, cMsgAssetPresRegLWSchema, passing fModelKey on).
class cMsgAssetSimLWSchemaLoadComplete : public Hermes::Message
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
        unsigned int fRecipeHashName;
        unsigned __int64 fModelKey;

        StaticData(EventSys::Hash32, assman::cAssetID, unsigned int, unsigned __int64);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fRecipeID;
    unsigned int fRecipeHashName;
    unsigned __int64 fModelKey;

public:
    static unsigned int _GetSize();

    // 0x827A8A88
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x66A3A429);    // EventSys::Hash32("cMsgAssetSimLWSchemaLoadComplete")
    }

    // 0x827A8AA0
    cMsgAssetSimLWSchemaLoadComplete(assman::cAssetID _RecipeID, unsigned int _RecipeHashName, unsigned __int64 _ModelKey)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetSimLWSchemaLoadComplete), 0)
        , fRecipeID(_RecipeID)
        , fRecipeHashName(_RecipeHashName)
        , fModelKey(_ModelKey)
    {
    }

    // 0x82AC6FC0
    assman::cAssetID GetRecipeID() const
    {
        return fRecipeID;
    }

    void SetRecipeID(assman::cAssetID);

    // 0x82AC6FD0
    unsigned int GetRecipeHashName() const
    {
        return fRecipeHashName;
    }

    void SetRecipeHashName(unsigned int);

    // 0x827A8AE0
    unsigned __int64 GetModelKey() const
    {
        return fModelKey;
    }

    void SetModelKey(unsigned __int64);

    // 0x827A8AF0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMLWSCHEMALOADCOMPLETE_H
