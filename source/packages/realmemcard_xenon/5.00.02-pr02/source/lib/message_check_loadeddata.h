// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MessageCheckLoadedData: the load task's request to the game to validate loaded data.

#ifndef SOURCE_LIB_MESSAGE_CHECK_LOADEDDATA_H
#define SOURCE_LIB_MESSAGE_CHECK_LOADEDDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"
#include "realmemcard_core/message.h"

namespace RealmcIface {

struct DataBuffer;

/// Message from the load task to the game (IGameInterface::CheckLoadedData): the entry name and the loaded
/// header and body data, for the game to say whether the data is valid.
class MessageCheckLoadedData : public RealmcCore::Message
{
    const eastl::basic_string<char,RealmcCore::allocator> mEntryName;
    const DataBuffer &mHeaderData;
    const DataBuffer &mBodyData;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A5C558
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MessageCheckLoadedData", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5C9C8
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5C958
    MessageCheckLoadedData(const eastl::basic_string<char,RealmcCore::allocator> entryName, const DataBuffer &headerData, const DataBuffer &bodyData)
    : mEntryName(entryName),
      mHeaderData(headerData),
      mBodyData(bodyData)
    {
    }

    // 0x83A5C9F0
    virtual ~MessageCheckLoadedData()
    {
    }

    // 0x83A5C9D0
    virtual void Apply(RealmcCore::IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

    // 0x83A59B30
    eastl::basic_string<char,RealmcCore::allocator> GetEntryName() const
    {
        return mEntryName;
    }

    // 0x83A58F38
    const DataBuffer &HeaderData() const
    {
        return mHeaderData;
    }

    // 0x83A58F40
    const DataBuffer &BodyData() const
    {
        return mBodyData;
    }

private:
    MessageCheckLoadedData(const MessageCheckLoadedData &);

    MessageCheckLoadedData &operator=(const MessageCheckLoadedData &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MESSAGE_CHECK_LOADEDDATA_H
