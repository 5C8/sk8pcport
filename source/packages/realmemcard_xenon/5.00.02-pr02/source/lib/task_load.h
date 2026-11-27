// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::LoadTask: the task that loads a save entry from the active card and verifies it.

#ifndef SOURCE_LIB_TASK_LOAD_H
#define SOURCE_LIB_TASK_LOAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "task_xenon_runnabletask.h"

namespace RealmcCore {

struct FileHeader;

} // namespace RealmcCore

namespace RealmcIface {

/// Load task (MemcardInterface::Load): reads a save entry from the active card into the game's
/// buffers (LoadReady), checks its file header and data signatures and reports the result.
class LoadTask : public XenonRunnableTask
{
    LoadEntryInfo mLoadInfo;
    const GameInfo &mGameInfo;
    const unsigned int mLoadFlags;
    const TitleInfo mTitleInfo;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A54848
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("LoadTask", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5C5C8
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    LoadTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, LoadEntryInfo &loadInfo, unsigned int loadFlags, const TitleInfo &titleInfo);

    virtual ~LoadTask();

private:
    LoadTask(const LoadTask &);

    LoadTask &operator=(const LoadTask &);

    virtual void Execute();

    // 0x83A5C5D0
    virtual int GetTaskId() const
    {
        return TASK_LOAD;
    }

    void DisplayTcrMessages(CardStatus &err);

    ICardResult ReadFileLayer2(FileInfo &fileInfo, unsigned int fileSize, TaskResult &result);

    ICardResult VerifyFileHeader(const RealmcCore::FileHeader &fileHeader, unsigned int fileSize) const;

    ICardResult VerifyDataIntegrity(const RealmcCore::FileHeader &fileHeader, unsigned int userHeaderLen, unsigned int userBodyLen, unsigned int headerSignature, unsigned int bodySignature) const;
};

} // namespace RealmcIface

#endif // SOURCE_LIB_TASK_LOAD_H
