// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MessageLoadDone: the load task's completion message to the game.

#ifndef SOURCE_LIB_MESSAGE_LOADDONE_H
#define SOURCE_LIB_MESSAGE_LOADDONE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard/interface.h"
#include "realmemcard_core/message_string.h"

namespace RealmcIface {

/// Message from the load task to the game (IGameInterface::LoadDone): the task result (kept as the message id), the
/// card status and the load request; the message string is the entry name.
class MessageLoadDone : public RealmcCore::MessageString
{
    const LoadEntryInfo &mLoadInfo;
    CardStatus mErrCode;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A5C538
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MessageLoadDone", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5CB90
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5CAE8
    MessageLoadDone(const TaskResult result, CardStatus code, const LoadEntryInfo &loadInfo)
    : RealmcCore::MessageString(result, loadInfo.GetEntryName()),
      mLoadInfo(loadInfo),
      mErrCode(code)
    {
    }

    // 0x83A5CB98
    virtual ~MessageLoadDone()
    {
    }

    // 0x83A5CBA8
    virtual void Apply(RealmcCore::IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

    // 0x83A58EA8
    TaskResult GetResult() const
    {
        return (TaskResult)GetStringId();
    }

    // 0x83A58EB0
    CardStatus GetErrorCode() const
    {
        return mErrCode;
    }

    // 0x83A58EB8
    const LoadEntryInfo &GetLoadInfo() const
    {
        return mLoadInfo;
    }

private:
    MessageLoadDone(const MessageLoadDone &);

    MessageLoadDone &operator=(const MessageLoadDone &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MESSAGE_LOADDONE_H
