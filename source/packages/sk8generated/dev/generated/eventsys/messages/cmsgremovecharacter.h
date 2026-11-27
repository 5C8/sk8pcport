// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgRemoveCharacter: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGREMOVECHARACTER_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGREMOVECHARACTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"

/// Built by no code in the binary (only the handlers are created); handled by
/// Sk8::Presentation::ReceiveRemoveCharacterMsg (handler added by the Presentation constructor),
/// which is empty, and in Lua (cMsgRemoveCharacter_HandleMessage_LuaBinding). Its fields name a
/// character recipe (fRecipeID) and a command (fCommand).
class cMsgRemoveCharacter : public Hermes::Message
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
        int fCommand;

        StaticData(EventSys::Hash32, assman::cAssetID, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fRecipeID;
    int fCommand;

public:
    static unsigned int _GetSize();

    // 0x827AD998
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xE489E573);    // EventSys::Hash32("cMsgRemoveCharacter")
    }

    // 0x827AD9B0
    cMsgRemoveCharacter(assman::cAssetID _RecipeID, int _Command)
        : Hermes::Message(_GetKind(), sizeof(cMsgRemoveCharacter), 0)
        , fRecipeID(_RecipeID)
        , fCommand(_Command)
    {
    }

    assman::cAssetID GetRecipeID() const;

    void SetRecipeID(assman::cAssetID);

    // 0x827AD9E8
    int GetCommand() const
    {
        return fCommand;
    }

    void SetCommand(int);

    // 0x827AD9F8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGREMOVECHARACTER_H
