// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MessageBootupDone: the bootup check task's completion message to the game.

#ifndef SOURCE_LIB_MESSAGE_BOOTUPDONE_H
#define SOURCE_LIB_MESSAGE_BOOTUPDONE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard/interface.h"
#include "realmemcard_core/message.h"

namespace RealmcIface {

/// Message from the bootup check task to the game (IGameInterface::BootupCheckDone), carrying the check results.
class MessageBootupDone : public RealmcCore::Message
{
    BootupCheckResults mResults;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A5AA68
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MessageBootupDone", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5AAB8
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5AA78
    // BootupCheckResults is empty (1 byte), so copying it emits no code.
    MessageBootupDone(const BootupCheckResults &results)
    : mResults(results)
    {
    }

    // 0x83A5AAC0
    virtual ~MessageBootupDone()
    {
    }

    // 0x83A5AAD0
    virtual void Apply(RealmcCore::IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

    // 0x83A58E68
    const BootupCheckResults &GetResults() const
    {
        return mResults;
    }

private:
    MessageBootupDone(const MessageBootupDone &);

    MessageBootupDone &operator=(const MessageBootupDone &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MESSAGE_BOOTUPDONE_H
