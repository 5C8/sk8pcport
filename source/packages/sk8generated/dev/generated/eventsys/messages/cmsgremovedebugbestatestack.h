// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgRemoveDebugBEStateStack: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGREMOVEDEBUGBESTATESTACK_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGREMOVEDEBUGBESTATESTACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "fe/fe_thumbnail.h"

/// Built by no code in the binary (only the handlers are created); handled by
/// Sk8::Presentation::ReceiveRemoveDebugBEStateStackMsg (handler added by the Presentation
/// constructor), which removes the topmost entry of state fBEStateDebug.mState from the
/// presentation's debug state stack (mHUDStates when fBEStateDebug.mIsHUD, else mBEStates), moving
/// the last entry into its place (xcore::vector_eraseback), and in Lua
/// (cMsgRemoveDebugBEStateStack_HandleMessage_LuaBinding).
class cMsgRemoveDebugBEStateStack : public Hermes::Message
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
        Sk8::FE::BEStateDebug fBEStateDebug;

        StaticData(EventSys::Hash32, Sk8::FE::BEStateDebug);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Sk8::FE::BEStateDebug fBEStateDebug;

public:
    static unsigned int _GetSize();

    // 0x827ADA38
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x02C84E73);    // EventSys::Hash32("cMsgRemoveDebugBEStateStack")
    }

    // 0x827ADA50
    cMsgRemoveDebugBEStateStack(Sk8::FE::BEStateDebug _BEStateDebug)
        : Hermes::Message(_GetKind(), sizeof(cMsgRemoveDebugBEStateStack), 0)
        , fBEStateDebug(_BEStateDebug)
    {
    }

    // 0x82E47F10
    Sk8::FE::BEStateDebug GetBEStateDebug() const
    {
        return fBEStateDebug;
    }

    void SetBEStateDebug(Sk8::FE::BEStateDebug);

    // 0x827ADAB0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGREMOVEDEBUGBESTATESTACK_H
