// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgOpenMaxMediaPopup: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGOPENMAXMEDIAPOPUP_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGOPENMAXMEDIAPOPUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted only by Lua (the cMsgOpenMaxMediaPopup_PostMessage binding). Handled by
/// Sk8::FE::FrontEndManager::ReceiveOpenMaxMediaPopupMsg (handler added by
/// FrontEndManager::Initialize), which opens the popup saying the media storage of type fMediaType
/// is full: 0 photos, 1 replays, 2 downloaded photos, 3 downloaded videos
/// (eSk8FEPopup_Media_PhotoMediaAtMax, ..._ReplayMediaAtMax, ..._DLPhotoMediaAtMax,
/// ..._DLVideoMediaAtMax).
class cMsgOpenMaxMediaPopup : public Hermes::Message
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
        int fMediaType;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[1];
private:
    int fMediaType;

public:
    static unsigned int _GetSize();

    // 0x827AC830
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF23F0D21);    // EventSys::Hash32("cMsgOpenMaxMediaPopup")
    }

    // 0x827AC848
    cMsgOpenMaxMediaPopup(int MediaType)
        : Hermes::Message(_GetKind(), sizeof(cMsgOpenMaxMediaPopup), 0)
        , fMediaType(MediaType)
    {
    }

    // 0x827AC880
    int GetMediaType() const
    {
        return fMediaType;
    }

    void SetMediaType(int);

    // 0x827AC890
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGOPENMAXMEDIAPOPUP_H
