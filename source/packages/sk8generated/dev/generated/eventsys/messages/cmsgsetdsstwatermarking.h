// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSetDSSTWaterMarking: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSETDSSTWATERMARKING_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSETDSSTWATERMARKING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted by Sk8::BE::ReplayBackEnd::RenderUpdate and
/// Sk8::BackEndState_PhotoChallenge::ReceiveInput to Sk8::Presentation, which turns the post-FX
/// watermark on or off (fUseWaterMark to Sk8::Render::RenderMan's m_PostFX.m_pWaterMarkEnabled).
class cMsgSetDSSTWaterMarking : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 5,
    };

    static const Hermes::MessageDef MessageDefinition;
private:
    bool fUseWaterMark;

public:
    static unsigned int _GetSize();

    // 0x82E47FE8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x819EBEF3);    // EventSys::Hash32("cMsgSetDSSTWaterMarking")
    }

    // 0x838E7590
    cMsgSetDSSTWaterMarking(bool UseWaterMark)
        : Hermes::Message(_GetKind(), sizeof(cMsgSetDSSTWaterMarking), 0)
        , fUseWaterMark(UseWaterMark)
    {
    }

    // 0x82E48000
    bool GetUseWaterMark() const
    {
        return fUseWaterMark;
    }

    void SetUseWaterMark(bool);

    // 0x839059A8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSETDSSTWATERMARKING_H
