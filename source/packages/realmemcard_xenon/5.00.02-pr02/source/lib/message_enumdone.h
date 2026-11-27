// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MessageEnumDone: the enumeration task's completion message to the game.

#ifndef SOURCE_LIB_MESSAGE_ENUMDONE_H
#define SOURCE_LIB_MESSAGE_ENUMDONE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard/interface.h"
#include "realmemcard_core/message.h"

namespace RealmcIface {

/// Message from the enumeration task to the game (IGameInterface::FindEntriesDone): the task result and the card
/// status.
class MessageEnumDone : public RealmcCore::Message
{
    TaskResult mResult;
    CardStatus mErrCode;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A5F9A0
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MessageEnumDone", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5F9F0
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5F9B0
    MessageEnumDone(TaskResult result, CardStatus code)
    : mResult(result),
      mErrCode(code)
    {
    }

    // 0x83A5F9F8
    virtual ~MessageEnumDone()
    {
    }

    // 0x83A5FA08
    virtual void Apply(RealmcCore::IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

    // 0x83A58ED0
    TaskResult GetResult() const
    {
        return mResult;
    }

    // 0x83A58ED8
    CardStatus GetErrorCode() const
    {
        return mErrCode;
    }

private:
    MessageEnumDone(const MessageEnumDone &);

    MessageEnumDone &operator=(const MessageEnumDone &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MESSAGE_ENUMDONE_H
