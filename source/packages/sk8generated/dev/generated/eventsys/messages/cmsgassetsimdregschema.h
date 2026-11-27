// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetSimDRegSchema: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMDREGSCHEMA_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMDREGSCHEMA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetid.h"
#include "eventsys/runtime/hermes.h"

/// Built by no code in the binary (only the handlers are created); handled by
/// Sk8::SimThreadMsgMan::ReceiveDRegSchemaMsg (handler added by the SimThreadMsgMan constructor),
/// which looks up the Schema::CharacterSchema of recipe fRecipeID in the cGameAssetManager registry
/// and, when there is one, deregisters it from the simulation (Sk8::Simulation::DRegRecipe).
class cMsgAssetSimDRegSchema : public Hermes::Message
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

    // 0x827A89F8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xACC43E74);    // EventSys::Hash32("cMsgAssetSimDRegSchema")
    }

    // 0x827A8A10
    cMsgAssetSimDRegSchema(assman::cAssetID _RecipeID)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetSimDRegSchema), 0)
        , fRecipeID(_RecipeID)
    {
    }

    // 0x82CAD6E8
    assman::cAssetID GetRecipeID() const
    {
        return fRecipeID;
    }

    void SetRecipeID(assman::cAssetID);

    // 0x827A8A48
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETSIMDREGSCHEMA_H
