// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MessageEntryFound: the enumeration task's message reporting one entry found on the card.

#ifndef SOURCE_LIB_MESSAGE_ENTRYFOUND_H
#define SOURCE_LIB_MESSAGE_ENTRYFOUND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard/game_interface.h"
#include "realmemcard_core/message.h"

namespace RealmcIface {

/// Message from the enumeration task to the game (IGameInterface::FoundEntry), carrying the found entry's
/// information.
class MessageEntryFound : public RealmcCore::Message
{
    EntryInfo mEntryInfo;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A5FA88
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MessageEntryFound", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5FAF0
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5FA98
    MessageEntryFound(const EntryInfo &entryInfo)
    : mEntryInfo(entryInfo)
    {
    }

    // 0x83A5FAF8
    virtual ~MessageEntryFound()
    {
    }

    // 0x83A5FB08
    virtual void Apply(RealmcCore::IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

    // 0x83A58EE0
    const EntryInfo &GetEntryInfo() const
    {
        return mEntryInfo;
    }

private:
    MessageEntryFound(const MessageEntryFound &);

    MessageEntryFound &operator=(const MessageEntryFound &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MESSAGE_ENTRYFOUND_H
