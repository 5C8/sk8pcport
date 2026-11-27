// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MessageSetAutosaveDone: the set autosave task's completion message to the game.

#ifndef SOURCE_LIB_MESSAGE_SETAUTOSAVEDONE_H
#define SOURCE_LIB_MESSAGE_SETAUTOSAVEDONE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard/interface.h"
#include "realmemcard_core/message.h"

namespace RealmcIface {

/// Message from the set autosave task to the game (IGameInterface::SetAutosaveDone): the task result, the card
/// status and the resulting autosave state.
class MessageSetAutosaveDone : public RealmcCore::Message
{
    TaskResult mResult;
    CardStatus mErrCode;
    AutosaveState mAutosaveState;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A5C178
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MessageSetAutosaveDone", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5C1D0
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5C188
    MessageSetAutosaveDone(TaskResult result, CardStatus code, AutosaveState state)
    : mResult(result),
      mErrCode(code),
      mAutosaveState(state)
    {
    }

    // 0x83A5C1D8
    virtual ~MessageSetAutosaveDone()
    {
    }

    // 0x83A5C1E8
    virtual void Apply(RealmcCore::IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

    // 0x83A58F20
    TaskResult GetResult() const
    {
        return mResult;
    }

    // 0x83A58F28
    CardStatus GetErrorCode() const
    {
        return mErrCode;
    }

    // 0x83A58F30
    AutosaveState GetAutosaveState() const
    {
        return mAutosaveState;
    }

private:
    MessageSetAutosaveDone(const MessageSetAutosaveDone &);

    MessageSetAutosaveDone &operator=(const MessageSetAutosaveDone &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MESSAGE_SETAUTOSAVEDONE_H
