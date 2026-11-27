// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPhotoReplayComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPHOTOREPLAYCOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPHOTOREPLAYCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Challenge::PhotoReplayController::Update, once per replay (mSentCompleteMessage),
/// when the replay reaches five frames before its end frame (mCurrentReplayFrame >= mEndFrame - 5),
/// and by Lua (the cMsgPhotoReplayComplete_PostMessage binding), through the challenge event
/// broadcaster: fPhotoReplayID is the controller's mID. Handled only in Lua
/// (cMsgPhotoReplayComplete_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgPhotoReplayComplete : public Hermes::Message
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
        int fPhotoReplayID;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPhotoReplayID;

public:
    static unsigned int _GetSize();

    // 0x827ACBA8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x65E65C20);    // EventSys::Hash32("cMsgPhotoReplayComplete")
    }

    // 0x827ACBC0
    cMsgPhotoReplayComplete(int PhotoReplayID)
        : Hermes::Message(_GetKind(), sizeof(cMsgPhotoReplayComplete), 0)
        , fPhotoReplayID(PhotoReplayID)
    {
    }

    // 0x827ACBF8
    int GetPhotoReplayID() const
    {
        return fPhotoReplayID;
    }

    void SetPhotoReplayID(int);

    // 0x827ACC08
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPHOTOREPLAYCOMPLETE_H
