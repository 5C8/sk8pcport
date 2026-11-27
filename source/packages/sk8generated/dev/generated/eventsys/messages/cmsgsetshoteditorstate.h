// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSetShotEditorState: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSETSHOTEDITORSTATE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSETSHOTEDITORSTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by the camera debug menus (Sk8::Camera::ExitFunctionMenuItemWidget, Sk8::GameDebugMenu) and
/// Lua (the cMsgSetShotEditorState_PostMessage binding) to
/// Sk8::Presentation::ReceiveShotEditorStateMsg, which turns the camera presentation's shot editor
/// camera mode on or off and enables the debug overlay presentation only while the editor is off.
class cMsgSetShotEditorState : public Hermes::Message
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
        bool fShotEditorState;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fShotEditorState;

public:
    static unsigned int _GetSize();

    // 0x827AF288
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x485DF2A6);    // EventSys::Hash32("cMsgSetShotEditorState")
    }

    // 0x827AF2A0
    cMsgSetShotEditorState(bool ShotEditorState)
        : Hermes::Message(_GetKind(), sizeof(cMsgSetShotEditorState), 0)
        , fShotEditorState(ShotEditorState)
    {
    }

    // 0x827AF2D8
    bool GetShotEditorState() const
    {
        return fShotEditorState;
    }

    void SetShotEditorState(bool);

    // 0x827AF2E8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSETSHOTEDITORSTATE_H
