// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgRumble: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGRUMBLE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGRUMBLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Controller rumble for player fPlayerId (fLowFrequency and fHighFrequency motors, fDecayRate):
/// posted by Sk8::Behaviours::Rumble::Begin, Sk8::Input::RumbleManager::UpdateSurface
/// and Lua script (cMsgRumble_PostMessage_LuaBinding); handled by Sk8::PlayerUI.
class cMsgRumble : public Hermes::Message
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
        float fLowFrequency;
        float fHighFrequency;
        float fDecayRate;
        int fPlayerId;

        StaticData(EventSys::Hash32, float, float, float, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    float fLowFrequency;
    float fHighFrequency;
    float fDecayRate;
    int fPlayerId;

public:
    static unsigned int _GetSize();

    // 0x827AE0B0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x406C8867);    // EventSys::Hash32("cMsgRumble")
    }

    // 0x827AE0C8
    cMsgRumble(float LowFrequency, float HighFrequency, float DecayRate, int PlayerId)
        : Hermes::Message(_GetKind(), sizeof(cMsgRumble), 0)
        , fLowFrequency(LowFrequency)
        , fHighFrequency(HighFrequency)
        , fDecayRate(DecayRate)
        , fPlayerId(PlayerId)
    {
    }

    // 0x827AE110
    float GetLowFrequency() const
    {
        return fLowFrequency;
    }

    void SetLowFrequency(float);

    // 0x827AE120
    float GetHighFrequency() const
    {
        return fHighFrequency;
    }

    void SetHighFrequency(float);

    // 0x827AE130
    float GetDecayRate() const
    {
        return fDecayRate;
    }

    void SetDecayRate(float);

    // 0x827AE140
    int GetPlayerId() const
    {
        return fPlayerId;
    }

    void SetPlayerId(int);

    // 0x827AE150
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGRUMBLE_H
