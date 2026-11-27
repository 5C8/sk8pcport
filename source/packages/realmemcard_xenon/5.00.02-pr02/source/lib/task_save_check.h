// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::SaveCheckTask: the task that checks whether a set of saves fits on the active card.

#ifndef SOURCE_LIB_TASK_SAVE_CHECK_H
#define SOURCE_LIB_TASK_SAVE_CHECK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "task_xenon_runnabletask.h"

namespace RealmcIface {

/// Save check task (MemcardInterface::SaveCheck): checks each save request of the SaveCheckParams
/// against the active card (existing file, free space) and reports the result and card status.
class SaveCheckTask : public XenonRunnableTask
{
    const GameInfo &mGameInfo;
    const SaveCheckParams mSaveCheckData;
    TaskResult mSaveCheckResult;
    CardStatus mCardStatus;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A54818
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("SaveCheckTask", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5B038
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    SaveCheckTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, const SaveCheckParams &saveCheckData);

    virtual ~SaveCheckTask();

    // 0x83A5AA58
    TaskResult GetSaveCheckResult() const
    {
        return mSaveCheckResult;
    }

    // 0x83A5AA60
    CardStatus GetCardStatus() const
    {
        return mCardStatus;
    }

protected:
    TaskResult CheckFileExists(TitleType titleType, const eastl::basic_string<char,RealmcCore::allocator> &entryName, CardStatus &err, unsigned int &size);

    unsigned __int64 GetTotalSaveSize() const;

private:
    SaveCheckTask &operator=(const SaveCheckTask &);

    virtual void Execute();

    // 0x83A5B040
    virtual int GetTaskId() const
    {
        return TASK_SAVECHECK;
    }
};

} // namespace RealmcIface

#endif // SOURCE_LIB_TASK_SAVE_CHECK_H
