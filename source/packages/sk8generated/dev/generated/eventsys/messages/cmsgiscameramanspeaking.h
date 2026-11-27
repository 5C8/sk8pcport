// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgIsCameramanSpeaking: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGISCAMERAMANSPEAKING_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGISCAMERAMANSPEAKING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Lua (Lua::ModuleChallengeSpeech::AskIfCameramanIsSpeaking, the
/// cMsgIsCameramanSpeaking_PostMessage binding) and
/// Sk8::Audio::AudioSystem::MissionGetIsCameramanSpeaking to
/// Sk8::Audio::AudioSystem::MissionIsCameramanSpeakingMsg, which sets mbShouldSendSpeakingMsg (the
/// audio system is to send whether the cameraman is speaking).
class cMsgIsCameramanSpeaking : public Hermes::Message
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
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827AAA60
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xC62C7217);    // EventSys::Hash32("cMsgIsCameramanSpeaking")
    }

    // 0x827AAA78
    cMsgIsCameramanSpeaking()
        : Hermes::Message(_GetKind(), sizeof(cMsgIsCameramanSpeaking), 0)
    {
    }

    // 0x827AAAA8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGISCAMERAMANSPEAKING_H
