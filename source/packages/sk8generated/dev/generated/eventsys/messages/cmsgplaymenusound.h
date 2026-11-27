// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPlayMenuSound: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPLAYMENUSOUND_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPLAYMENUSOUND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Audio::AudioSystem::PlayMenuSound (fID: the Sk8::Audio::eMenuSound to play) and by
/// Lua (the cMsgPlayMenuSound_PostMessage binding), through the audio system's
/// AudioEventBroadcaster. Handled by Sk8::Audio::AudioSystem::PlayMenuSoundMsg (handler added by
/// the AudioSystem constructor), which plays the sound (AudioSystem::PlayMenuSoundImp), and in Lua
/// (cMsgPlayMenuSound_HandleMessage_LuaBinding).
class cMsgPlayMenuSound : public Hermes::Message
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
        int fID;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fID;

public:
    static unsigned int _GetSize();

    // 0x827ACEE8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x34FF4A33);    // EventSys::Hash32("cMsgPlayMenuSound")
    }

    // 0x827ACF00
    cMsgPlayMenuSound(int ID)
        : Hermes::Message(_GetKind(), sizeof(cMsgPlayMenuSound), 0)
        , fID(ID)
    {
    }

    // 0x827ACF38
    int GetID() const
    {
        return fID;
    }

    void SetID(int);

    // 0x827ACF48
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPLAYMENUSOUND_H
