// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::MessageTrc: the message that asks the game to show a TRC message.

#ifndef REALMEMCARD_CORE_MESSAGE_TRC_H
#define REALMEMCARD_CORE_MESSAGE_TRC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "trc.h"

namespace RealmcCore {

/// Message asking the game to show a TRC (certification requirement) message: the Trc texts and options and the
/// card status that led to it. Shown by GameCallbackProcessor until the game answers with a Response.
class MessageTrc : public Message
{
    const Trc mTrc;
    const int mCardStatus;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A5AFD0
    static void *operator new(unsigned int size)
    {
        return AllocateMem("MessageTrc", size);
    }

    static void operator delete(void *, void *);

    // 0x83A52990
    static void operator delete(void *ptr, unsigned int size)
    {
        FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    MessageTrc(const Trc &, int);

    virtual ~MessageTrc();

    virtual void Apply(IMessageProcessor *) const;

    // 0x83A58E58
    const Trc &GetTrc() const
    {
        return mTrc;
    }

    // 0x83A58E60
    unsigned int GetId() const
    {
        return mTrc.msgId;
    }

    // 0x83A59E80
    unsigned int GetCardStatus() const
    {
        return mCardStatus;
    }

private:
    MessageTrc &operator=(const MessageTrc &);
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_MESSAGE_TRC_H
