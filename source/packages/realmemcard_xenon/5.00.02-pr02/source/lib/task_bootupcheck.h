// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::BootupCheckTask: the task that checks the memory card when the game boots.

#ifndef SOURCE_LIB_TASK_BOOTUPCHECK_H
#define SOURCE_LIB_TASK_BOOTUPCHECK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "task_xenon_runnabletask.h"

namespace RealmcIface {

/// Bootup check task (MemcardInterface::BootupCheck): checks the card at boot with the given parameters (a save
/// check and the entries to load automatically) and reports the results.
class BootupCheckTask : public XenonRunnableTask
{
    const GameInfo &mGameInfo;
    BootupCheckParams mParams;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A54808
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("BootupCheckTask", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5ABA8
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    BootupCheckTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, const BootupCheckParams &parameters);

    virtual ~BootupCheckTask();

private:
    BootupCheckTask &operator=(const BootupCheckTask &);

    virtual void Execute();

    // 0x83A5ABB0
    virtual int GetTaskId() const
    {
        return TASK_BOOTUPCHECK;
    }
};

} // namespace RealmcIface

#endif // SOURCE_LIB_TASK_BOOTUPCHECK_H
