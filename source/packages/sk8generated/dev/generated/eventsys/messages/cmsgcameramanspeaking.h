// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgCameramanSpeaking: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGCAMERAMANSPEAKING_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGCAMERAMANSPEAKING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Audio::AudioSystem::SendOutGoingMessages (when mbShouldSendSpeakingMsg is set) and
/// by Lua (the cMsgCameramanSpeaking_PostMessage binding), through the challenge event broadcaster:
/// fIsPlaying tells whether one of the speech system's first two speech instances is playing.
/// Handled only in Lua (cMsgCameramanSpeaking_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgCameramanSpeaking : public Hermes::Message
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
        bool fIsPlaying;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fIsPlaying;

public:
    static unsigned int _GetSize();

    // 0x827A9208
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xCB07B310);    // EventSys::Hash32("cMsgCameramanSpeaking")
    }

    // 0x827A9220
    cMsgCameramanSpeaking(bool IsPlaying)
        : Hermes::Message(_GetKind(), sizeof(cMsgCameramanSpeaking), 0)
        , fIsPlaying(IsPlaying)
    {
    }

    // 0x827A9258
    bool GetIsPlaying() const
    {
        return fIsPlaying;
    }

    void SetIsPlaying(bool);

    // 0x827A9268
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGCAMERAMANSPEAKING_H
