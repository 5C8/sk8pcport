// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::CheckCardTask: the task that checks the state of a memory card.

#ifndef SOURCE_LIB_TASK_CHECKCARD_H
#define SOURCE_LIB_TASK_CHECKCARD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "task_xenon_runnabletask.h"

namespace RealmcIface {

/// Check card task (MemcardInterface::CheckCard): checks the given card (storage device) for the given title type
/// and reports the result.
class CheckCardTask : public XenonRunnableTask
{
    const GameInfo &mGameInfo;
    const CardId mCardId;
    const TitleType mTitleType;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A54878
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("CheckCardTask", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5A868
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    CheckCardTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, CardId cardId, TitleType titleType);

    virtual ~CheckCardTask();

private:
    CheckCardTask &operator=(const CheckCardTask &);

    virtual void Execute();

    // 0x83A5A870
    virtual int GetTaskId() const
    {
        return TASK_CHECKCARD;
    }
};

} // namespace RealmcIface

#endif // SOURCE_LIB_TASK_CHECKCARD_H
