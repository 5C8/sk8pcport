// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPlayMissionSpeech: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPLAYMISSIONSPEECH_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPLAYMISSIONSPEECH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "audio/music/musictasks.h"

/// Sent by Sk8::Audio::AudioSystem::PlayMissionSpeech through the audio system's
/// AudioEventBroadcaster: the speaking character (fCharacter), the speech (fID) and an extra
/// parameter (fAdditionalParameter, -2 for an incoming phone call). Handled by
/// Sk8::Audio::AudioSystem::PlayMissionSpeechMsg (handler added by the AudioSystem constructor),
/// which sets mbIncomingCall for -2 and plays the speech
/// (Sk8::Audio::Sk8SpeechSystem::PlayMissionSpeech), and in Lua
/// (cMsgPlayMissionSpeech_HandleMessage_LuaBinding); Lua has no binding that posts it.
class cMsgPlayMissionSpeech : public Hermes::Message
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
        Sk8::Audio::eSk8Characters fCharacter;
        int fID;
        int fAdditionalParameter;

        StaticData(EventSys::Hash32, Sk8::Audio::eSk8Characters, int, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Sk8::Audio::eSk8Characters fCharacter;
    int fID;
    int fAdditionalParameter;

public:
    static unsigned int _GetSize();

    // 0x827AD038
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x9703D2A4);    // EventSys::Hash32("cMsgPlayMissionSpeech")
    }

    // 0x827AD050
    cMsgPlayMissionSpeech(Sk8::Audio::eSk8Characters Character, int ID, int AdditionalParameter)
        : Hermes::Message(_GetKind(), sizeof(cMsgPlayMissionSpeech), 0)
        , fCharacter(Character)
        , fID(ID)
        , fAdditionalParameter(AdditionalParameter)
    {
    }

    // 0x828BCF20
    Sk8::Audio::eSk8Characters GetCharacter() const
    {
        return fCharacter;
    }

    void SetCharacter(Sk8::Audio::eSk8Characters);

    // 0x827AD090
    int GetID() const
    {
        return fID;
    }

    void SetID(int);

    // 0x827AD0A0
    int GetAdditionalParameter() const
    {
        return fAdditionalParameter;
    }

    void SetAdditionalParameter(int);

    // 0x827AD0B0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPLAYMISSIONSPEECH_H
