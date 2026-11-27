// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSwitchAsset: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSWITCHASSET_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSWITCHASSET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"
#include "command/commanddata.h"

/// Built by no code in the binary (only the handlers are created); handled by
/// Sk8::Presentation::ReceiveSwitchCACAssetMsg (handler added by the Presentation constructor),
/// which is empty, and in Lua (cMsgSwitchAsset_HandleMessage_LuaBinding). Its fields name a
/// character recipe (fRecipeID) and the part switch to make on it (fSwitchInfo: the slot, the parts
/// recipe to remove and the one to add).
class cMsgSwitchAsset : public Hermes::Message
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
        Sk8::tSwitchInfo fSwitchInfo;

        StaticData(EventSys::Hash32, assman::cAssetID, Sk8::tSwitchInfo);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fRecipeID;
    Sk8::tSwitchInfo fSwitchInfo;

public:
    static unsigned int _GetSize();

    // 0x827AFEF8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x6E6D20DF);    // EventSys::Hash32("cMsgSwitchAsset")
    }

    // 0x827AFF10
    cMsgSwitchAsset(assman::cAssetID _RecipeID, Sk8::tSwitchInfo _SwitchInfo)
        : Hermes::Message(_GetKind(), sizeof(cMsgSwitchAsset), 0)
        , fRecipeID(_RecipeID)
        , fSwitchInfo(_SwitchInfo)    // the 32-byte switch info, copied a word at a time
    {
    }

    assman::cAssetID GetRecipeID() const;

    void SetRecipeID(assman::cAssetID);

    Sk8::tSwitchInfo GetSwitchInfo() const;

    void SetSwitchInfo(Sk8::tSwitchInfo);

    // 0x827AFF88
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSWITCHASSET_H
