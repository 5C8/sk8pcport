// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::SaveTask: the task that saves an entry to the memory card.

#ifndef SOURCE_LIB_TASK_SAVE_H
#define SOURCE_LIB_TASK_SAVE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "task_xenon_runnabletask.h"

namespace RealmcCore {

struct FileHeader;

} // namespace RealmcCore

namespace RealmcIface {

/// Save task (MemcardInterface::Save and ChunkSave): writes an entry (file header, header and body data) to the card, regular or
/// chunked, after checking for an existing file and free space, and reports the result.
class SaveTask : public XenonRunnableTask
{
public:
    static const unsigned int TOTAL_DATA_SIZE_INVALID;
private:
    const GameInfo &mGameInfo;
    const eastl::basic_string<char,RealmcCore::allocator> mEntryName;
    const DataBuffer mHeaderBuffer;
    const DataBuffer mBodyBuffer;
    const SaveInfo mSaveInfo;
    const TitleInfo mTitleInfo;
    const unsigned int mTotalDataSize;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A54828
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("SaveTask", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5DB40
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    SaveTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, const eastl::basic_string<char,RealmcCore::allocator> &entryName, const DataBuffer &header, const DataBuffer &body, const SaveInfo &saveInfo, const TitleInfo &titleInfo, unsigned int totalDataSize);

    virtual ~SaveTask();

private:
    SaveTask(const SaveTask &);
    SaveTask &operator=(const SaveTask &);

    virtual void Execute();

    // 0x83A5DB48
    virtual int GetTaskId() const
    {
        return TASK_SAVE;
    }

    TaskResult CheckFileExists(CardStatus &err, unsigned int &size);

    TaskResult VerifyFreeSpace(CardStatus &err, unsigned int savedSize);

    void ComputeFileHeader(RealmcCore::FileHeader &fileHeader);

    ICardResult SaveDataRegular(FileInfo &fileInfo);

    ICardResult SaveDataChunked(FileInfo &fileInfo);

    void DisplayTcrMessages(CardStatus &err);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_TASK_SAVE_H
