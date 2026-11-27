// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::EnumTask: the task that enumerates the saved entries on the memory card.

#ifndef SOURCE_LIB_TASK_ENUM_H
#define SOURCE_LIB_TASK_ENUM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "task_xenon_runnabletask.h"

namespace RealmcIface {

/// Enumeration task (MemcardInterface::FindEntries): enumerates the title's saved entries (content) matching the
/// entry name and the optional content filter, optionally in fast mode, and reports each entry found.
class EnumTask : public XenonRunnableTask
{
    const GameInfo &mGameInfo;
    const eastl::basic_string<char,RealmcCore::allocator> mEntryName;
    const TitleInfo mTitleInfo;
    ContentStringFilter *mContentFilter;
    bool mFastEnum;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A54868
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("EnumTask", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5FCD8
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    EnumTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, const eastl::basic_string<char,RealmcCore::allocator> &entryName, const TitleInfo &titleInfo, ContentStringFilter *contentFilter, bool fast);

    virtual ~EnumTask();

protected:
    void DisplayTcrMessages(CardStatus &err);

private:
    EnumTask &operator=(const EnumTask &);

    virtual void Execute();

    // 0x83A5FCE0
    virtual int GetTaskId() const
    {
        return TASK_FINDENTRIES;
    }
};

} // namespace RealmcIface

#endif // SOURCE_LIB_TASK_ENUM_H
