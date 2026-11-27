// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSetSceneCharacterViewMode: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSETSCENECHARACTERVIEWMODE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSETSCENECHARACTERVIEWMODE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::BackEndState_TrickTutorial::OnEnter and OnLeave and Lua (the
/// cMsgSetSceneCharacterViewMode_PostMessage binding) to
/// Sk8::Scene::SceneManagerImpl::ReceiveSetSceneCharacterViewMode, which starts (fViewMode true) or
/// stops the scene character view mode.
class cMsgSetSceneCharacterViewMode : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 5,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        bool fViewMode;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fViewMode;

public:
    static unsigned int _GetSize();

    // 0x827AF120
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF00F5033);    // EventSys::Hash32("cMsgSetSceneCharacterViewMode")
    }

    // 0x827AF138
    cMsgSetSceneCharacterViewMode(bool ViewMode)
        : Hermes::Message(_GetKind(), sizeof(cMsgSetSceneCharacterViewMode), 0)
        , fViewMode(ViewMode)
    {
    }

    // 0x827AF170
    bool GetViewMode() const
    {
        return fViewMode;
    }

    void SetViewMode(bool);

    // 0x827AF180
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSETSCENECHARACTERVIEWMODE_H
