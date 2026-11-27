// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPlayMissionSFX: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPLAYMISSIONSFX_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPLAYMISSIONSFX_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Audio::AudioSystem::PlayMissionSFX (which first caches the crowd pods around the
/// skater for eSk8MissionSFX_ContestStart) and by Lua (the cMsgPlayMissionSFX_PostMessage binding),
/// through the audio system's AudioEventBroadcaster: fSFX is the Sk8::Audio::eSk8MissionSFX, fID
/// the contest it belongs to. Handled by Sk8::Audio::AudioSystem::PlayMissionSFXMsg (handler added
/// by the AudioSystem constructor), which plays it (AudioSystem::PlayMissionSFXImp stores fID as
/// mContestId, then per effect plays the photo sound, flags own-the-spot, or loads, starts or stops
/// the contest crowd), and in Lua (cMsgPlayMissionSFX_HandleMessage_LuaBinding).
class cMsgPlayMissionSFX : public Hermes::Message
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
        int fSFX;
        unsigned __int64 fID;

        StaticData(EventSys::Hash32, int, unsigned __int64);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fSFX;
    unsigned __int64 fID;

public:
    static unsigned int _GetSize();

    // 0x827ACF88
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xE6170A35);    // EventSys::Hash32("cMsgPlayMissionSFX")
    }

    // 0x827ACFA0
    cMsgPlayMissionSFX(int _SFX, unsigned __int64 _ID)
        : Hermes::Message(_GetKind(), sizeof(cMsgPlayMissionSFX), 0)
        , fSFX(_SFX)
        , fID(_ID)
    {
    }

    // 0x827ACFD8
    int GetSFX() const
    {
        return fSFX;
    }

    void SetSFX(int);

    // 0x827ACFE8
    unsigned __int64 GetID() const
    {
        return fID;
    }

    void SetID(unsigned __int64);

    // 0x827ACFF8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPLAYMISSIONSFX_H
