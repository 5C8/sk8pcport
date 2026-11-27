// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgCallSpeechStarted: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGCALLSPEECHSTARTED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGCALLSPEECHSTARTED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "audio/music/musictasks.h"

/// Sent by Sk8::Audio::Sk8SpeechSystem::UpdateMissionSpeech to
/// Sk8::FE::IncomingCallManager::ReceiveSpeechStartedMessage, which, when fCharacter and fid match
/// one of the incoming call templates (caller and audio id), marks the call as playing and calls
/// the front end's IncomingCallStarted ActionScript function.
class cMsgCallSpeechStarted : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 8,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        Sk8::Audio::eSk8Characters fCharacter;
        int fid;

        StaticData(EventSys::Hash32, Sk8::Audio::eSk8Characters, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Sk8::Audio::eSk8Characters fCharacter;
    int fid;

public:
    static unsigned int _GetSize();

    // 0x827A9168
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x3F14984E);    // EventSys::Hash32("cMsgCallSpeechStarted")
    }

    // 0x827A9180
    cMsgCallSpeechStarted(Sk8::Audio::eSk8Characters Character, int id)
        : Hermes::Message(_GetKind(), sizeof(cMsgCallSpeechStarted), 0)
        , fCharacter(Character)
        , fid(id)
    {
    }

    // 0x83837CE0
    Sk8::Audio::eSk8Characters GetCharacter() const
    {
        return fCharacter;
    }

    void SetCharacter(Sk8::Audio::eSk8Characters);

    // 0x827A91B8
    int Getid() const
    {
        return fid;
    }

    void Setid(int);

    // 0x827A91C8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGCALLSPEECHSTARTED_H
