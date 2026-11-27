// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::MessageString: a message that carries an id and a string.

#ifndef REALMEMCARD_CORE_MESSAGE_STRING_H
#define REALMEMCARD_CORE_MESSAGE_STRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "message.h"
#include "EASTL/string.h"

namespace RealmcCore {

/// Message carrying an integer id and a string; the base of the Xenon tasks' done messages whose string is the
/// entry name (MessageLoadDone and MessageSaveDone put their TaskResult in the id, MessageDeleteDone passes 0). A plain MessageString reaching the
/// game's callback processor is an error (EA_FAIL there).
class MessageString : public Message
{
    int mStrMessageId;
    eastl::basic_string<char,allocator> mStrMessage;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    // 0x83A52060
    static void operator delete(void *ptr, unsigned int size)
    {
        FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    MessageString(int, const eastl::basic_string<char,allocator> &);

    virtual ~MessageString();

    virtual void Apply(IMessageProcessor *) const;

    // 0x83A58E48
    int GetStringId() const
    {
        return mStrMessageId;
    }

    // 0x83A58E50
    const eastl::basic_string<char,allocator> &GetString() const
    {
        return mStrMessage;
    }
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_MESSAGE_STRING_H
