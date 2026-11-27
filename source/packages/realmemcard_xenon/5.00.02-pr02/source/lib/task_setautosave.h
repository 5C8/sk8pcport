// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::SetAutosaveTask: the task that turns autosave on or off.

#ifndef SOURCE_LIB_TASK_SETAUTOSAVE_H
#define SOURCE_LIB_TASK_SETAUTOSAVE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "task_xenon_runnabletask.h"

namespace RealmcIface {

/// Set autosave task (MemcardInterface::SetAutosave): sets the autosave state (with the save check
/// parameters the autosave must fit) and reports the result.
class SetAutosaveTask : public XenonRunnableTask
{
    const GameInfo &mGameInfo;
    const AutosaveState mAutosaveState;
    const SaveCheckParams mSaveCheckData;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A54838
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("SetAutosaveTask", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5C2B8
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    SetAutosaveTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, AutosaveState state, const SaveCheckParams &saveCheckData);

    virtual ~SetAutosaveTask();

private:
    SetAutosaveTask &operator=(const SetAutosaveTask &);

    virtual void Execute();

    // 0x83A5C2C0
    virtual int GetTaskId() const
    {
        return TASK_SETAUTOSAVE;
    }
};

} // namespace RealmcIface

#endif // SOURCE_LIB_TASK_SETAUTOSAVE_H
