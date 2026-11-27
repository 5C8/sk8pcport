// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MessageSaveReady: the save task's request to the game for the data of one chunk.

#ifndef SOURCE_LIB_MESSAGE_SAVE_READY_H
#define SOURCE_LIB_MESSAGE_SAVE_READY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"
#include "realmemcard/interface.h"
#include "realmemcard_core/message.h"

namespace RealmcIface {

/// Message from the save task to the game (IGameInterface::SaveReady): asks for the data of one chunk (header or
/// body) of the named entry, to be written into the task's buffer (mData).
class MessageSaveReady : public RealmcCore::Message
{
    eastl::basic_string<char,RealmcCore::allocator> mEntryName;
    int mChunkNumber;
    DataType mDataType;
    DataBuffer &mData;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A5D988
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MessageSaveReady", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5DBC8
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5DB50
    MessageSaveReady(const eastl::basic_string<char,RealmcCore::allocator> entryName, int chunkNumber, DataType dataType, DataBuffer &data)
    : mEntryName(entryName),
      mChunkNumber(chunkNumber),
      mDataType(dataType),
      mData(data)
    {
    }

    // 0x83A5DBF0
    virtual ~MessageSaveReady()
    {
    }

    // 0x83A5DBD0
    virtual void Apply(RealmcCore::IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

    // 0x83A59B68
    eastl::basic_string<char,RealmcCore::allocator> GetEntryName() const
    {
        return mEntryName;
    }

    // 0x83A58F48
    int GetChunkNumber() const
    {
        return mChunkNumber;
    }

    // 0x83A58F50
    DataType GetDataType() const
    {
        return mDataType;
    }

    // 0x83A58F58
    DataBuffer &GetData()
    {
        return mData;
    }

private:
    MessageSaveReady(const MessageSaveReady &);

    MessageSaveReady &operator=(const MessageSaveReady &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MESSAGE_SAVE_READY_H
