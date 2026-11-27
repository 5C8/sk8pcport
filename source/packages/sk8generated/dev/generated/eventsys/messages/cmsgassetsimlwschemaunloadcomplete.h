// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetSimLWSchemaUnloadComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMLWSCHEMAUNLOADCOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMLWSCHEMAUNLOADCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetid.h"
#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::LivingWorld::LivingWorldRecipeManager::cLivingWorldSchemaUnloadRequest::OnComplete
/// when a living-world recipe schema has unloaded, through the thread-safe single-port broadcaster,
/// to LivingWorldRecipeManager::ReceiveLWSchemaUnloadCompleteMsg (handler added by the
/// LivingWorldRecipeManager constructor), which checks that recipe fRecipeHashName is unloading
/// (eLivingWorldRecipeStatus_Unloading), counts one unload request finished and removes the recipe
/// from RecipeMapping; fRecipeID is not read.
class cMsgAssetSimLWSchemaUnloadComplete : public Hermes::Message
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

        StaticData(EventSys::Hash32, assman::cAssetID, unsigned int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fRecipeID;
    unsigned int fRecipeHashName;

public:
    static unsigned int _GetSize();

    // 0x827A8B30
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x0BD7258D);    // EventSys::Hash32("cMsgAssetSimLWSchemaUnloadComplete")
    }

    // 0x827A8B48
    cMsgAssetSimLWSchemaUnloadComplete(assman::cAssetID _RecipeID, unsigned int _RecipeHashName)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetSimLWSchemaUnloadComplete), 0)
        , fRecipeID(_RecipeID)
        , fRecipeHashName(_RecipeHashName)
    {
    }

    assman::cAssetID GetRecipeID() const;

    void SetRecipeID(assman::cAssetID);

    // 0x82AC6FE0
    unsigned int GetRecipeHashName() const
    {
        return fRecipeHashName;
    }

    void SetRecipeHashName(unsigned int);

    // 0x827A8B80
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMLWSCHEMAUNLOADCOMPLETE_H
