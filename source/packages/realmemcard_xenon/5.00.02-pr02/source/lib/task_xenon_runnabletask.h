// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::XenonRunnableTask: base of the Xbox 360 memory card tasks (device selection, card
/// checks, save data signatures).

#ifndef SOURCE_LIB_TASK_XENON_RUNNABLETASK_H
#define SOURCE_LIB_TASK_XENON_RUNNABLETASK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"
#include "realmemcard/interface.h"
#include "realmemcard_core/runnable_task.h"

namespace RealmcIface {

struct XenonMemcardState;

/// Base of the Xbox 360 memory card tasks (bootup check, check card, enumerate, load, save, delete,
/// set active card, set autosave): an IRunnableTask with the shared XenonMemcardState, and the
/// helpers the tasks share (storage device selection and verification, card name, signatures of
/// the save data, operation flags and response mapping).
class XenonRunnableTask : public RealmcCore::IRunnableTask
{
    XenonMemcardState &mXenonState;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    // 0x83A60610
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    XenonRunnableTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState);

    virtual ~XenonRunnableTask();

    // 0x83A5AF98
    const XenonMemcardState &XenonState() const
    {
        return mXenonState;
    }

    // 0x83A5A3E8
    XenonMemcardState &XenonState()
    {
        return mXenonState;
    }

protected:
    CardStatus SelectDevice(TitleType titleType);

    CardStatus VerifyActiveCard();

    eastl::basic_string<wchar_t,RealmcCore::allocator> GetCardName() const;

    void ResetAutosaveOnError(CardStatus err);

    static eastl::basic_string<wchar_t,RealmcCore::allocator> StrTruncate(unsigned int newLength, const eastl::basic_string<wchar_t,RealmcCore::allocator> &str, const eastl::basic_string<wchar_t,RealmcCore::allocator> &suffix);

    static unsigned int CalcSignature(const void *buf, unsigned int size);

    static unsigned int CalcSignature(const DataBuffer &data);

    static unsigned int CalcChunkSignature(unsigned int signature, int chunkNo, const DataBuffer &data);

    static int GetSaveDataOperationType(int);

    static OperationFlags GetCheckOnlyFlag(unsigned int flags);

    static TaskStatus ResponseToTaskStatus(const RealmcCore::ResponsePtr &rsp);

private:
    XenonRunnableTask &operator=(const XenonRunnableTask &);

    virtual void Execute() = 0;

    virtual int GetTaskId() const = 0;
};

} // namespace RealmcIface

#endif // SOURCE_LIB_TASK_XENON_RUNNABLETASK_H
