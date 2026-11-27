// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The communicator's text message interfaces: one text message and a list of them.

#ifndef FESL_COMMUNICATOR_COMMMESSAGE_H
#define FESL_COMMUNICATOR_COMMMESSAGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "communicator.h"

namespace Fesl {

class PlasmaUser;

/// A text message received from or sent to a user: its sender or recipient, subject, body, time, and whether it
/// was received, is still new and can be answered.
class CommTextMessage
{
public:
    // 0x833753A8
    virtual ~CommTextMessage()
    {
    }

    virtual CommRef GetReference() const = 0;

    virtual PlasmaUser *GetUser() const = 0;

    virtual bool IsReceived() const = 0;

    virtual const char *GetSubject() const = 0;

    virtual const char *GetBody() const = 0;

    virtual int GetTimestamp() const = 0;

    virtual bool IsNew() const = 0;

    virtual void SetNew(bool) = 0;

    virtual bool CanSendReply() = 0;
};

/// A list of text messages (all of them, the system's, or one user's): by index or by reference, removing and
/// trimming.
class CommMessageList
{
public:
    // 0x833764D8
    virtual ~CommMessageList()
    {
    }

    virtual int GetMessageCount() const = 0;

    virtual CommTextMessage *GetMessageAtIndex(int) = 0;

    virtual CommTextMessage *GetMessageByReference(CommRef) = 0;

    virtual void RemoveMessageAtIndex(int) = 0;

    virtual void RemoveMessage(CommTextMessage *) = 0;

    virtual void ClearMessages() = 0;

    virtual void Trim(int) = 0;
};

} // namespace Fesl

#endif // FESL_COMMUNICATOR_COMMMESSAGE_H
