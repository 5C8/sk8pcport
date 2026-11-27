// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MessageDeleteDone: the delete task's completion message to the game.

#ifndef SOURCE_LIB_MESSAGE_DELETEDONE_H
#define SOURCE_LIB_MESSAGE_DELETEDONE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard/interface.h"
#include "realmemcard_core/message_string.h"

namespace RealmcIface {

/// Message from the delete task to the game (IGameInterface::DeleteDone): the task result, the card status and,
/// as the message string, the name of the deleted entry.
class MessageDeleteDone : public RealmcCore::MessageString
{
    TaskResult mResult;
    CardStatus mErrCode;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A5EEE0
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MessageDeleteDone", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5EF60
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5EEF0
    MessageDeleteDone(TaskResult result, CardStatus code, const eastl::basic_string<char,RealmcCore::allocator> entryName)
    : RealmcCore::MessageString(0, entryName),
      mResult(result),
      mErrCode(code)
    {
    }

    // 0x83A5EF68
    virtual ~MessageDeleteDone()
    {
    }

    // 0x83A5EF78
    virtual void Apply(RealmcCore::IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

    // 0x83A58EC0
    TaskResult GetResult() const
    {
        return mResult;
    }

    // 0x83A58EC8
    CardStatus GetErrorCode() const
    {
        return mErrCode;
    }

private:
    MessageDeleteDone(const MessageDeleteDone &);

    MessageDeleteDone &operator=(const MessageDeleteDone &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MESSAGE_DELETEDONE_H
