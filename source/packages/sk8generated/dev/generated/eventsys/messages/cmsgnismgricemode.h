// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISMgrICEMode: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISMGRICEMODE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISMGRICEMODE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::ICE::EditorOn and EditorOff (the ICE scene editor) and Lua (the
/// cMsgNISMgrICEMode_PostMessage binding) to Sk8::NISManager::ReceiveNISMgrICEModeMsg, which, for
/// fState true, enters ICE mode (mIsInICE, the simulation paused, replay pause state pushed) and
/// otherwise leaves it (pause state pulled, simulation resumed).
class cMsgNISMgrICEMode : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 4,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        bool fState;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fState;

public:
    static unsigned int _GetSize();

    // 0x827AC360
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xA3088244);    // EventSys::Hash32("cMsgNISMgrICEMode")
    }

    // 0x827AC378
    cMsgNISMgrICEMode(bool State)
        : Hermes::Message(_GetKind(), sizeof(cMsgNISMgrICEMode), 0)
        , fState(State)
    {
    }

    // 0x827AC3B0
    bool GetState() const
    {
        return fState;
    }

    void SetState(bool);

    // 0x827AC3C0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISMGRICEMODE_H
