// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MessageSaveCheckDone: the save check task's completion message to the game.

#ifndef SOURCE_LIB_MESSAGE_SAVECHECKDONE_H
#define SOURCE_LIB_MESSAGE_SAVECHECKDONE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard/interface.h"
#include "realmemcard_core/message.h"
#include "EASTL/vector.h"

namespace RealmcIface {

struct SaveCheckInfo;

/// Message from the save check task to the game (IGameInterface::SaveCheckDone): the task result, the card status,
/// the per-entry save checks and the free and required byte counts.
class MessageSaveCheckDone : public RealmcCore::Message
{
    TaskResult mResult;
    CardStatus mErrCode;
    eastl::vector<SaveCheckInfo *,RealmcCore::allocator> mSaveInfos;
    unsigned int mFreeBytes;
    unsigned int mRequiredBytes;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A5AFA0
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MessageSaveCheckDone", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5BB70
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5BB10
    MessageSaveCheckDone(const TaskResult result, CardStatus code, const eastl::vector<SaveCheckInfo *,RealmcCore::allocator> &saveInfos, unsigned int freeBytes, unsigned int requiredBytes)
    : mResult(result),
      mErrCode(code),
      mSaveInfos(saveInfos),
      mFreeBytes(freeBytes),
      mRequiredBytes(requiredBytes)
    {
    }

    // 0x83A5BB98
    virtual ~MessageSaveCheckDone()
    {
    }

    // 0x83A5BB78
    virtual void Apply(RealmcCore::IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

    // 0x83A58E70
    TaskResult GetResult() const
    {
        return mResult;
    }

    // 0x83A58E78
    CardStatus GetErrorCode() const
    {
        return mErrCode;
    }

    // 0x83A58E80
    unsigned int GetFreeBytes() const
    {
        return mFreeBytes;
    }

    // 0x83A58E88
    unsigned int GetRequiredBytes() const
    {
        return mRequiredBytes;
    }

    // 0x83A58E90
    const eastl::vector<SaveCheckInfo *,RealmcCore::allocator> &GetSaveInfos() const
    {
        return mSaveInfos;
    }

private:
    MessageSaveCheckDone(const MessageSaveCheckDone &);

    MessageSaveCheckDone &operator=(const MessageSaveCheckDone &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MESSAGE_SAVECHECKDONE_H
