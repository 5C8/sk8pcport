// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::DeleteTask: the task that deletes a saved entry from the memory card.

#ifndef SOURCE_LIB_TASK_DELETE_H
#define SOURCE_LIB_TASK_DELETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "task_xenon_runnabletask.h"

namespace RealmcIface {

/// Delete task (MemcardInterface::Delete): deletes the named entry (content) of the given title and reports the
/// result, showing the TCR system messages on errors.
class DeleteTask : public XenonRunnableTask
{
    const eastl::basic_string<char,RealmcCore::allocator> mEntryName;
    const EntryContentName mContentName;
    const TitleInfo mTitleInfo;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A54858
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("DeleteTask", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5F060
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    DeleteTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const eastl::basic_string<char,RealmcCore::allocator> &entryName, const EntryContentName &contentName, const TitleInfo &titleInfo);

    virtual ~DeleteTask();

protected:
    void DisplayTcrMessages(CardStatus &err);

private:
    DeleteTask(const DeleteTask &);
    DeleteTask &operator=(const DeleteTask &);

    virtual void Execute();

    // 0x83A5F068
    virtual int GetTaskId() const
    {
        // The shipped code returns TASK_SAVE (8), not TASK_DELETE (32).
        return TASK_SAVE;
    }
};

} // namespace RealmcIface

#endif // SOURCE_LIB_TASK_DELETE_H
