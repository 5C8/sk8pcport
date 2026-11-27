// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSetSceneCharacterViewAnim: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSETSCENECHARACTERVIEWANIM_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSETSCENECHARACTERVIEWANIM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::BackEndState_TrickTutorial::OnUpdate and Lua (the
/// cMsgSetSceneCharacterViewAnim_PostMessage binding) to
/// Sk8::Scene::SceneManagerImpl::ReceiveSetSceneCharacterViewAnim, which logs fAnimName and
/// requests it as the animation of the scene character view (RequestSceneCharacterViewAnim).
class cMsgSetSceneCharacterViewAnim : public Hermes::Message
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
        const char *fAnimName;

        StaticData(EventSys::Hash32, const char *);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    const char *fAnimName;

public:
    static unsigned int _GetSize();

    // 0x827AF080
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x58B0BD5C);    // EventSys::Hash32("cMsgSetSceneCharacterViewAnim")
    }

    // 0x827AF098
    cMsgSetSceneCharacterViewAnim(const char *AnimName)
        : Hermes::Message(_GetKind(), sizeof(cMsgSetSceneCharacterViewAnim), 0)
        , fAnimName(AnimName)
    {
    }

    // 0x827AF0D0
    const char *GetAnimName() const
    {
        return fAnimName;
    }

    void SetAnimName(const char *);

    // 0x827AF0E0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSETSCENECHARACTERVIEWANIM_H
