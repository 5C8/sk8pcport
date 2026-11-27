// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetSimDRegLWSchema: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMDREGLWSCHEMA_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMDREGLWSCHEMA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"
#include "generated/eventsys/messages/cmsgwaypointgroupremoved.h"
#include "interfaces/isecurityguard.h"
#include "trigger/triggervolumeocttree.h"
/// Posted by Sk8::LivingWorld::LivingWorldRecipeManager::UnloadLivingWorldModel to the simulation
/// side (Sk8::LivingWorld::ModelMan, Sk8::Challenge::cChallengeCharacterManager): deregisters the
/// Living World schema (character recipe) fRecipeID.
class cMsgAssetSimDRegLWSchema : public Hermes::Message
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

        StaticData(EventSys::Hash32, assman::cAssetID);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fRecipeID;

public:
    static unsigned int _GetSize();

    // 0x827A8968
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xA6CDE33C);    // EventSys::Hash32("cMsgAssetSimDRegLWSchema")
    }

    // 0x827A8980
    cMsgAssetSimDRegLWSchema(assman::cAssetID _RecipeID)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetSimDRegLWSchema), 0)
        , fRecipeID(_RecipeID)
    {
    }

    // 0x829B3538
    assman::cAssetID GetRecipeID() const
    {
        return fRecipeID;
    }

    void SetRecipeID(assman::cAssetID);

    // 0x827A89B8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMDREGLWSCHEMA_H
