// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MessageCardRemoved: the message telling the game that the active memory card was removed.

#ifndef SOURCE_LIB_MESSAGE_CARD_REMOVED_H
#define SOURCE_LIB_MESSAGE_CARD_REMOVED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard_core/message.h"

namespace RealmcIface {

/// Message to the game (IGameInterface::CardRemoved) sent when the active storage device goes away.
class MessageCardRemoved : public RealmcCore::Message
{
public:
    static void *operator new(unsigned int, void *);

    // 0x83A605B0
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MessageCardRemoved", size);
    }

    static void operator delete(void *, void *);

    // 0x83A548D8
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A54898
    MessageCardRemoved()
    {
    }

    // 0x83A548E0
    virtual ~MessageCardRemoved()
    {
    }

    // 0x83A548F0
    virtual void Apply(RealmcCore::IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

private:
    MessageCardRemoved(const MessageCardRemoved &);

    MessageCardRemoved &operator=(const MessageCardRemoved &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MESSAGE_CARD_REMOVED_H
