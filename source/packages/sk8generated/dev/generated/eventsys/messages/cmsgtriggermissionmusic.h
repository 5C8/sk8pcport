// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgTriggerMissionMusic: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGTRIGGERMISSIONMUSIC_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGTRIGGERMISSIONMUSIC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Audio::AudioSystem::TriggerMissionMusic and by Lua (the
/// cMsgTriggerMissionMusic_PostMessage binding), through the audio system's AudioEventBroadcaster:
/// the mission music cue (fTrigger, a Sk8::Audio::eSk8MissionMusicTrigger) and the challenge it is
/// for (fKey). Handled by Sk8::Audio::AudioSystem::TriggerMissionMusicMsg (handler added by the
/// AudioSystem constructor), which plays the cue (AudioSystem::TriggerMissionMusicImp), and in Lua
/// (cMsgTriggerMissionMusic_HandleMessage_LuaBinding).
class cMsgTriggerMissionMusic : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 10,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        int fTrigger;
        unsigned __int64 fKey;

        StaticData(EventSys::Hash32, int, unsigned __int64);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fTrigger;
    unsigned __int64 fKey;

public:
    static unsigned int _GetSize();

    // 0x827B05C8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xAA868679);    // EventSys::Hash32("cMsgTriggerMissionMusic")
    }

    // 0x827B05E0
    cMsgTriggerMissionMusic(int _Trigger, unsigned __int64 _Key)
        : Hermes::Message(_GetKind(), sizeof(cMsgTriggerMissionMusic), 0)
        , fTrigger(_Trigger)
        , fKey(_Key)
    {
    }

    // 0x827B0618
    int GetTrigger() const
    {
        return fTrigger;
    }

    void SetTrigger(int);

    // 0x827B0628
    unsigned __int64 GetKey() const
    {
        return fKey;
    }

    void SetKey(unsigned __int64);

    // 0x827B0638
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGTRIGGERMISSIONMUSIC_H
