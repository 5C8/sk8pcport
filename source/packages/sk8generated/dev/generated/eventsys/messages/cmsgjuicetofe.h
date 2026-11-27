// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgJuiceToFE: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGJUICETOFE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGJUICETOFE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "juice/skatejuicemessaging.h"
#include "rw/math/vpu/detail/matrix44affine_type_inline.h"

/// Sent by Juice::JuiceMessaging::SkateJuiceMessaging::SendFEMessage (requests of the Juice test
/// tool for the front end) to Sk8::FE::FrontEndManager::ReceiveJuiceToFEMsg, which, by fMsgType,
/// calls the matching SkateJuiceMessaging query or command (screen name, back end state, cursor
/// position, selected menu, volumes, ...) with the request id fMsgId and the value the message
/// carries (fMatrix44AffineValue, fStringValue or fIntValue).
class cMsgJuiceToFE : public Hermes::Message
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
        int fMsgId;
        Juice::JuiceMessaging::eJuiceMessageType fMsgType;
        rw::math::vpu::Matrix44Affine fMatrix44AffineValue;
        Juice::JuiceMessaging::JuiceString fStringValue;
        int fIntValue;

        StaticData(EventSys::Hash32, int, Juice::JuiceMessaging::eJuiceMessageType, rw::math::vpu::Matrix44Affine, Juice::JuiceMessaging::JuiceString, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fMsgId;
    Juice::JuiceMessaging::eJuiceMessageType fMsgType;
    rw::math::vpu::Matrix44Affine fMatrix44AffineValue;
    Juice::JuiceMessaging::JuiceString fStringValue;
    int fIntValue;

public:
    static unsigned int _GetSize();

    // 0x827AAC38
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x85073E21);    // EventSys::Hash32("cMsgJuiceToFE")
    }

    // 0x827AAC50
    cMsgJuiceToFE(int _MsgId, Juice::JuiceMessaging::eJuiceMessageType _MsgType, rw::math::vpu::Matrix44Affine _Matrix44AffineValue, Juice::JuiceMessaging::JuiceString _StringValue, int _IntValue)
        : Hermes::Message(_GetKind(), sizeof(cMsgJuiceToFE), 0)
        , fMsgId(_MsgId)
        , fMsgType(_MsgType)
        , fMatrix44AffineValue(_Matrix44AffineValue)
        , fStringValue(_StringValue)
        , fIntValue(_IntValue)
    {
    }

    // 0x827AAD10
    int GetMsgId() const
    {
        return fMsgId;
    }

    void SetMsgId(int);

    // 0x83836BA0
    Juice::JuiceMessaging::eJuiceMessageType GetMsgType() const
    {
        return fMsgType;
    }

    void SetMsgType(Juice::JuiceMessaging::eJuiceMessageType);

    // 0x83836BB0
    rw::math::vpu::Matrix44Affine GetMatrix44AffineValue() const
    {
        return fMatrix44AffineValue;
    }

    void SetMatrix44AffineValue(rw::math::vpu::Matrix44Affine);

    // 0x83836BE8
    Juice::JuiceMessaging::JuiceString GetStringValue() const
    {
        return fStringValue;
    }

    void SetStringValue(Juice::JuiceMessaging::JuiceString);

    // 0x827AAD20
    int GetIntValue() const
    {
        return fIntValue;
    }

    void SetIntValue(int);

    // 0x827AAD30
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGJUICETOFE_H
