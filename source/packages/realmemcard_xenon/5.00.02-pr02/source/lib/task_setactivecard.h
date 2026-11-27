// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::SetActiveCardTask: the task that selects the active memory card (storage device).

#ifndef SOURCE_LIB_TASK_SETACTIVECARD_H
#define SOURCE_LIB_TASK_SETACTIVECARD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "task_xenon_runnabletask.h"

namespace RealmcIface {

/// Set active card task (MemcardInterface::SetActiveCard): selects the card (storage device) to use for the title
/// type, showing the device selector according to the selector flag, and reports the result.
class SetActiveCardTask : public XenonRunnableTask
{
    const GameInfo &mGameInfo;
    const CardId mCardId;
    const TitleType mTitleType;
    const DeviceSelectorFlag mSelectorFlag;
    const bool mDisplayNow;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A547F8
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("SetActiveCardTask", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5A530
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    SetActiveCardTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, CardId cardId, TitleType titleType, DeviceSelectorFlag selectorFlag, bool displayNow);

    virtual ~SetActiveCardTask();

private:
    SetActiveCardTask &operator=(const SetActiveCardTask &);

    virtual void Execute();

    // 0x83A5A538
    virtual int GetTaskId() const
    {
        return TASK_SET_ACTIVE_CARD;
    }
};

} // namespace RealmcIface

#endif // SOURCE_LIB_TASK_SETACTIVECARD_H
