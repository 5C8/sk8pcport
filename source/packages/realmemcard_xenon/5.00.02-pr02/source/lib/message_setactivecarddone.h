// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MessageSetActiveCardDone: the set active card task's completion message to the game.

#ifndef SOURCE_LIB_MESSAGE_SETACTIVECARDDONE_H
#define SOURCE_LIB_MESSAGE_SETACTIVECARDDONE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard/interface.h"
#include "realmemcard_core/message.h"

namespace RealmcIface {

/// Message from the set active card task to the game (IGameInterface::SetActiveCardDone): the task result and the
/// card status.
class MessageSetActiveCardDone : public RealmcCore::Message
{
    TaskResult mResult;
    CardStatus mErrCode;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A5A3F0
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MessageSetActiveCardDone", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5A440
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5A400
    MessageSetActiveCardDone(const TaskResult result, CardStatus code)
    : mResult(result),
      mErrCode(code)
    {
    }

    // 0x83A5A448
    virtual ~MessageSetActiveCardDone()
    {
    }

    // 0x83A5A458
    virtual void Apply(RealmcCore::IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

    // 0x83A58F60
    TaskResult GetResult() const
    {
        return mResult;
    }

    // 0x83A58F68
    CardStatus GetErrorCode() const
    {
        return mErrCode;
    }

private:
    MessageSetActiveCardDone(const MessageSetActiveCardDone &);

    MessageSetActiveCardDone &operator=(const MessageSetActiveCardDone &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MESSAGE_SETACTIVECARDDONE_H
