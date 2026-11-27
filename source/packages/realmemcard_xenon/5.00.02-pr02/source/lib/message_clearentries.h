// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MessageClearEntries: the message telling the game to clear its list of found entries.

#ifndef SOURCE_LIB_MESSAGE_CLEARENTRIES_H
#define SOURCE_LIB_MESSAGE_CLEARENTRIES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard_core/message.h"

namespace RealmcIface {

/// Message to the game (IGameInterface::ClearEntries) sent by the enumeration task before it reports the entries
/// it finds.
class MessageClearEntries : public RealmcCore::Message
{
public:
    static void *operator new(unsigned int, void *);

    // 0x83A5FB88
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MessageClearEntries", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5FBD8
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5FB98
    MessageClearEntries()
    {
    }

    // 0x83A5FBE0
    virtual ~MessageClearEntries()
    {
    }

    // 0x83A5FBF0
    virtual void Apply(RealmcCore::IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

private:
    MessageClearEntries(const MessageClearEntries &);

    MessageClearEntries &operator=(const MessageClearEntries &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MESSAGE_CLEARENTRIES_H
