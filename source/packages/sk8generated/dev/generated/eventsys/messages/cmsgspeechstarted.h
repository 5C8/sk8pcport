// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSpeechStarted: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSPEECHSTARTED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSPEECHSTARTED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "audio/music/musictasks.h"

/// Sent by Sk8::Audio::Sk8SpeechSystem::UpdateMissionSpeech when the loading mission speech has
/// been queued to play (eMissionSpeechStatus_Loading and SpeechInstance::SpeechQueued), through the
/// challenge event broadcaster: the character who speaks (fCharacter, mMissionSpeechCharacter) and
/// the speech (fid, mMissionSpeechId). Handled only in Lua
/// (cMsgSpeechStarted_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua creates);
/// Lua has no binding that posts it.
class cMsgSpeechStarted : public Hermes::Message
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

    // 0x827AFC88
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xE1009EC5);    // EventSys::Hash32("cMsgSpeechStarted")
    }

    // 0x827AFCA0
    cMsgSpeechStarted(Sk8::Audio::eSk8Characters Character, int id)
        : Hermes::Message(_GetKind(), sizeof(cMsgSpeechStarted), 0)
        , fCharacter(Character)
        , fid(id)
    {
    }

    Sk8::Audio::eSk8Characters GetCharacter() const;

    void SetCharacter(Sk8::Audio::eSk8Characters);

    // 0x827AFCD8
    int Getid() const
    {
        return fid;
    }

    void Setid(int);

    // 0x827AFCE8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSPEECHSTARTED_H
