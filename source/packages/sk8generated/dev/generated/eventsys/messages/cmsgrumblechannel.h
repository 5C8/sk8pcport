// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgRumbleChannel: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGRUMBLECHANNEL_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGRUMBLECHANNEL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "camera/cameramanager.h"
/// Posted only by Lua (the cMsgRumbleChannel_PostMessage binding). Handled by
/// Sk8::PlayerUI::ReceiveRumbleChannelMsg (handler added by the PlayerUI constructor): the PlayerUI
/// of player fPlayerId (of player 6 while its ghost mode is on) sets rumble channel fChannel of its
/// controller's vibration to fLowFrequency and fHighFrequency, fading at fDecayRate
/// (Sk8::Input::Vibration::SetRumble); also handled in Lua
/// (cMsgRumbleChannel_HandleMessage_LuaBinding).
class cMsgRumbleChannel : public Hermes::Message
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
        int fChannel;
        int fPlayerId;

        StaticData(EventSys::Hash32, float, float, float, int, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    float fLowFrequency;
    float fHighFrequency;
    float fDecayRate;
    int fChannel;
    int fPlayerId;

public:
    static unsigned int _GetSize();

    // 0x827AE190
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF59B596F);    // EventSys::Hash32("cMsgRumbleChannel")
    }

    // 0x827AE1A8
    cMsgRumbleChannel(float LowFrequency, float HighFrequency, float DecayRate, int Channel, int PlayerId)
        : Hermes::Message(_GetKind(), sizeof(cMsgRumbleChannel), 0)
        , fLowFrequency(LowFrequency)
        , fHighFrequency(HighFrequency)
        , fDecayRate(DecayRate)
        , fChannel(Channel)
        , fPlayerId(PlayerId)
    {
    }

    // 0x827AE1F0
    float GetLowFrequency() const
    {
        return fLowFrequency;
    }

    void SetLowFrequency(float);

    // 0x827AE200
    float GetHighFrequency() const
    {
        return fHighFrequency;
    }

    void SetHighFrequency(float);

    // 0x827AE210
    float GetDecayRate() const
    {
        return fDecayRate;
    }

    void SetDecayRate(float);

    // 0x827AE220
    int GetChannel() const
    {
        return fChannel;
    }

    void SetChannel(int);

    // 0x827AE230
    int GetPlayerId() const
    {
        return fPlayerId;
    }

    void SetPlayerId(int);

    // 0x827AE240
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGRUMBLECHANNEL_H
