// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MessageSaveDone: the save task's completion message to the game.

#ifndef SOURCE_LIB_MESSAGE_SAVEDONE_H
#define SOURCE_LIB_MESSAGE_SAVEDONE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard/interface.h"
#include "realmemcard_core/message_string.h"

namespace RealmcIface {

/// Message from the save task to the game (IGameInterface::SaveDone): the task result (kept as the message string's
/// id), the card status and, as the message string, the name of the saved entry.
class MessageSaveDone : public RealmcCore::MessageString
{
    CardStatus mErrCode;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A5D890
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MessageSaveDone", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5D8F0
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5D8A0
    MessageSaveDone(const TaskResult result, CardStatus code, const eastl::basic_string<char,RealmcCore::allocator> &entryName)
    : RealmcCore::MessageString(result, entryName),
      mErrCode(code)
    {
    }

    // 0x83A5D8F8
    virtual ~MessageSaveDone()
    {
    }

    // 0x83A5D908
    virtual void Apply(RealmcCore::IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

    // 0x83A58E98
    TaskResult GetResult() const
    {
        return static_cast<TaskResult>(GetStringId());
    }

    // 0x83A58EA0
    CardStatus GetErrorCode() const
    {
        return mErrCode;
    }

private:
    MessageSaveDone(const MessageSaveDone &);

    MessageSaveDone &operator=(const MessageSaveDone &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MESSAGE_SAVEDONE_H
