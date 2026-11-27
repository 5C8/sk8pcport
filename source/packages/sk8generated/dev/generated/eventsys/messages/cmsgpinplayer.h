// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPinPlayer: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPINPLAYER_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPINPLAYER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Lua (Lua::ModuleAI::PinAI, UnpinAI, ForceLocalPlayerStop, ForceLocalPlayerAndAIStop and
/// the cMsgPinPlayer_PostMessage binding) to Sk8::PlayerUI::ReceivePinMsg, which sends the player's
/// simulation proxy a pin command (Sk8::PlayerPinData: the player index and fPin).
class cMsgPinPlayer : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 4,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        bool fPin;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fPin;

public:
    static unsigned int _GetSize();

    // 0x827ACC48
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x7949DAC1);    // EventSys::Hash32("cMsgPinPlayer")
    }

    // 0x827ACC60
    cMsgPinPlayer(bool Pin)
        : Hermes::Message(_GetKind(), sizeof(cMsgPinPlayer), 0)
        , fPin(Pin)
    {
    }

    // 0x827ACC98
    bool GetPin() const
    {
        return fPin;
    }

    void SetPin(bool);

    // 0x827ACCA8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPINPLAYER_H
