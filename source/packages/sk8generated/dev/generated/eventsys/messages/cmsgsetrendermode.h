// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSetRenderMode: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSETRENDERMODE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSETRENDERMODE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "render/RenderView.h"

/// Sent by the create-a-character and trick tutorial back-end states (Sk8::BackEndState_CaC,
/// Sk8::BackEndState_TrickTutorial) on enter and on leave to
/// Sk8::Presentation::ReceiveSetRenderModeMsg, which makes fRenderMode the current render mode of
/// Sk8::Render::RenderMan (3D scene or full-screen front end).
class cMsgSetRenderMode : public Hermes::Message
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
        Sk8::Render::eRenderModeFlags fRenderMode;

        StaticData(EventSys::Hash32, Sk8::Render::eRenderModeFlags);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Sk8::Render::eRenderModeFlags fRenderMode;

public:
    static unsigned int _GetSize();

    // 0x827AEFF0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xDE564A22);    // EventSys::Hash32("cMsgSetRenderMode")
    }

    // 0x827AF008
    cMsgSetRenderMode(Sk8::Render::eRenderModeFlags RenderMode)
        : Hermes::Message(_GetKind(), sizeof(cMsgSetRenderMode), 0)
        , fRenderMode(RenderMode)
    {
    }

    // 0x82E47FA0
    Sk8::Render::eRenderModeFlags GetRenderMode() const
    {
        return fRenderMode;
    }

    // 0x838ED870
    void SetRenderMode(Sk8::Render::eRenderModeFlags RenderMode)
    {
        fRenderMode = RenderMode;
    }

    // 0x827AF040
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSETRENDERMODE_H
