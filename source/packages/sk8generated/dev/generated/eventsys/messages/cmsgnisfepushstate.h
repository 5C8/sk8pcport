// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISFEPushState: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISFEPUSHSTATE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISFEPUSHSTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted by Sk8::Scene::SceneManagerImpl::StartNIS, Sk8::ICE::EditorOn and from Lua (the
/// cMsgNISFEPushState_PostMessage binding) when an NIS (non-interactive sequence) starts, for the
/// front end to push its NIS state; fLoadScreenRequired says whether a load screen is needed. No
/// C++ handler in the binary (Lua handles it).
class cMsgNISFEPushState : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 2,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        bool fLoadScreenRequired;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fLoadScreenRequired;

public:
    static unsigned int _GetSize();

    // 0x827ABFC8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xE93A2220);    // EventSys::Hash32("cMsgNISFEPushState")
    }

    // 0x827ABFE0
    cMsgNISFEPushState(bool LoadScreenRequired)
        : Hermes::Message(_GetKind(), sizeof(cMsgNISFEPushState), 0)
        , fLoadScreenRequired(LoadScreenRequired)
    {
    }

    // 0x827AC018
    bool GetLoadScreenRequired() const
    {
        return fLoadScreenRequired;
    }

    void SetLoadScreenRequired(bool);

    // 0x827AC028
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISFEPUSHSTATE_H
