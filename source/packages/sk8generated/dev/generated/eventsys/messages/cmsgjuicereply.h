// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgJuiceReply: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGJUICEREPLY_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGJUICEREPLY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "juice/skatejuicemessaging.h"
#include "rw/math/vpu/matrix44affine.h"

/// The answer to a Juice (remote test tool) request: built by the
/// Juice::JuiceMessaging::SkateJuiceMessaging request functions (GetPlayerID, GetSkaterSpeed,
/// SetChallengeScore and the other Get/Set/Enable functions) with the request's fMsgId, its type
/// (fMsgType) and the result as an integer, float, string or matrix, and sent on
/// SkateJuiceMessaging's broadcaster to SkateJuiceMessaging::ReceiveJuiceReplyMsg (handler added by
/// the SkateJuiceMessaging constructor), which, when it is the expected reply (type and message
/// id), stores the values on the SkateJuiceMessaging singleton (mReturnString, mReplyMsgMatrix,
/// ...) and otherwise prints a warning on the Juice channel.
class cMsgJuiceReply : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 0,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        int fMsgId;
        Juice::JuiceMessaging::eJuiceMessageType fMsgType;
        int fIntegerValue;
        float fFloatValue;
        Juice::JuiceMessaging::JuiceString fStringValue;
        rw::math::vpu::Matrix44Affine fMatrix44AffineValue;

        StaticData(EventSys::Hash32, int, Juice::JuiceMessaging::eJuiceMessageType, int, float, Juice::JuiceMessaging::JuiceString, rw::math::vpu::Matrix44Affine);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fMsgId;
    Juice::JuiceMessaging::eJuiceMessageType fMsgType;
    int fIntegerValue;
    float fFloatValue;
    Juice::JuiceMessaging::JuiceString fStringValue;
    rw::math::vpu::Matrix44Affine fMatrix44AffineValue;

public:
    static unsigned int _GetSize();

    // 0x827AAAE8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xDF6C6592);    // EventSys::Hash32("cMsgJuiceReply")
    }

    // 0x827AAB00
    cMsgJuiceReply(int _MsgId, Juice::JuiceMessaging::eJuiceMessageType _MsgType, int _IntegerValue, float _FloatValue, Juice::JuiceMessaging::JuiceString _StringValue, rw::math::vpu::Matrix44Affine _Matrix44AffineValue)
        : Hermes::Message(_GetKind(), sizeof(cMsgJuiceReply), 0)
        , fMsgId(_MsgId)
        , fMsgType(_MsgType)
        , fIntegerValue(_IntegerValue)
        , fFloatValue(_FloatValue)
        , fStringValue(_StringValue)
        , fMatrix44AffineValue(_Matrix44AffineValue)
    {
    }

    // 0x827AABC8
    int GetMsgId() const
    {
        return fMsgId;
    }

    void SetMsgId(int);

    // 0x82A98A78
    Juice::JuiceMessaging::eJuiceMessageType GetMsgType() const
    {
        return fMsgType;
    }

    void SetMsgType(Juice::JuiceMessaging::eJuiceMessageType);

    // 0x827AABD8
    int GetIntegerValue() const
    {
        return fIntegerValue;
    }

    void SetIntegerValue(int);

    // 0x827AABE8
    float GetFloatValue() const
    {
        return fFloatValue;
    }

    void SetFloatValue(float);

    // 0x82AA4120
    // JuiceString's copy constructor is inlined here (Snprintf(dest, 255, "%s", source)).
    Juice::JuiceMessaging::JuiceString GetStringValue() const
    {
        return fStringValue;
    }

    void SetStringValue(Juice::JuiceMessaging::JuiceString);

    // 0x82A98A88
    rw::math::vpu::Matrix44Affine GetMatrix44AffineValue() const
    {
        return fMatrix44AffineValue;
    }

    void SetMatrix44AffineValue(rw::math::vpu::Matrix44Affine);

    // 0x827AABF8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGJUICEREPLY_H
