// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MessageLoadReady: the load task's message that a chunk of an entry has been read.

#ifndef SOURCE_LIB_MESSAGE_LOAD_READY_H
#define SOURCE_LIB_MESSAGE_LOAD_READY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"
#include "realmemcard/interface.h"
#include "realmemcard_core/message.h"

namespace RealmcIface {

/// Message from the load task to the game (IGameInterface::LoadReady): the entry name, which chunk of which part
/// (header or body) was read into the game's buffer, and how many bytes are left to read; the game's TaskStatus
/// answer goes back as the response.
class MessageLoadReady : public RealmcCore::Message
{
    eastl::basic_string<char,RealmcCore::allocator> mEntryName;
    int mChunkNumber;
    DataType mDataType;
    unsigned int mBytesLeftToRead;
    DataBuffer &mData;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A5C548
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MessageLoadReady", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5C838
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5C7B8
    MessageLoadReady(const eastl::basic_string<char,RealmcCore::allocator> entryName, int chunkNumber, DataType dataType, unsigned int bytesLeftToRead, DataBuffer &data)
    : mEntryName(entryName),
      mChunkNumber(chunkNumber),
      mDataType(dataType),
      mBytesLeftToRead(bytesLeftToRead),
      mData(data)
    {
    }

    // 0x83A5C860
    virtual ~MessageLoadReady()
    {
    }

    // 0x83A5C840
    virtual void Apply(RealmcCore::IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

    // 0x83A59AF8
    eastl::basic_string<char,RealmcCore::allocator> GetEntryName() const
    {
        return mEntryName;
    }

    // 0x83A58F00
    int GetChunkNumber() const
    {
        return mChunkNumber;
    }

    // 0x83A58F08
    DataType GetDataType() const
    {
        return mDataType;
    }

    // 0x83A58F10
    unsigned int GetBytesLeft() const
    {
        return mBytesLeftToRead;
    }

    // 0x83A58F18
    DataBuffer &GetData()
    {
        return mData;
    }

private:
    MessageLoadReady(const MessageLoadReady &);

    MessageLoadReady &operator=(const MessageLoadReady &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MESSAGE_LOAD_READY_H
