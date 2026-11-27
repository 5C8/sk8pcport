// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgCallSpeechEnded: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGCALLSPEECHENDED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGCALLSPEECHENDED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "audio/music/musictasks.h"

/// Sent by Sk8::Audio::Sk8SpeechSystem (EventFinished, UpdateMissionSpeech) to
/// Sk8::FE::IncomingCallManager::ReceiveSpeechEndedMessage, which, when fCharacter and fid match
/// one of the incoming call templates (caller and audio id), marks the call as no longer playing
/// and calls the front end's IncomingCallEnded ActionScript function.
class cMsgCallSpeechEnded : public Hermes::Message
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

    // 0x827A90C8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xA0EE8C11);    // EventSys::Hash32("cMsgCallSpeechEnded")
    }

    // 0x827A90E0
    cMsgCallSpeechEnded(Sk8::Audio::eSk8Characters Character, int id)
        : Hermes::Message(_GetKind(), sizeof(cMsgCallSpeechEnded), 0)
        , fCharacter(Character)
        , fid(id)
    {
    }

    // 0x83837CF0
    Sk8::Audio::eSk8Characters GetCharacter() const
    {
        return fCharacter;
    }

    void SetCharacter(Sk8::Audio::eSk8Characters);

    // 0x827A9118
    int Getid() const
    {
        return fid;
    }

    void Setid(int);

    // 0x827A9128
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGCALLSPEECHENDED_H
