// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSpeechEnded: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSPEECHENDED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSPEECHENDED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "audio/music/musictasks.h"

/// Sent by Sk8::Audio::Sk8SpeechSystem::EventFinished and Sk8SpeechSystem::UpdateMissionSpeech when
/// the playing mission speech has finished, through the challenge event broadcaster: the character
/// who spoke (fCharacter, mMissionSpeechCharacter) and the speech (fid, mMissionSpeechId). Handled
/// only in Lua (cMsgSpeechEnded_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates); Lua has no binding that posts it.
class cMsgSpeechEnded : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 7,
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

    // 0x827AFBE8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x157EF735);    // EventSys::Hash32("cMsgSpeechEnded")
    }

    // 0x827AFC00
    cMsgSpeechEnded(Sk8::Audio::eSk8Characters Character, int id)
        : Hermes::Message(_GetKind(), sizeof(cMsgSpeechEnded), 0)
        , fCharacter(Character)
        , fid(id)
    {
    }

    Sk8::Audio::eSk8Characters GetCharacter() const;

    void SetCharacter(Sk8::Audio::eSk8Characters);

    // 0x827AFC38
    int Getid() const
    {
        return fid;
    }

    void Setid(int);

    // 0x827AFC48
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSPEECHENDED_H
