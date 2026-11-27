// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MessageCheckCardDone: the check card task's completion message to the game.

#ifndef SOURCE_LIB_MESSAGE_CHECKCARDDONE_H
#define SOURCE_LIB_MESSAGE_CHECKCARDDONE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard/interface.h"
#include "realmemcard_core/message.h"

namespace RealmcIface {

/// Message from the check card task to the game (IGameInterface::CardChecked): the task result, the card status
/// and the card information (device type, name, free and total space).
class MessageCheckCardDone : public RealmcCore::Message
{
    TaskResult mResult;
    CardStatus mErrCode;
    CardInfo mCardInfo;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A5A710
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MessageCheckCardDone", size);
    }

    static void operator delete(void *, void *);

    // 0x83A5A788
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5A720
    MessageCheckCardDone(const TaskResult result, CardStatus code, const CardInfo &cardInfo)
    : RealmcCore::Message(),
      mResult(result),
      mErrCode(code),
      mCardInfo(cardInfo)
    {
    }

    // 0x83A5A790
    virtual ~MessageCheckCardDone()
    {
    }

    // 0x83A5A7A0
    virtual void Apply(RealmcCore::IMessageProcessor *mp) const
    {
        mp->ProcessMessage(this);
    }

    // 0x83A58EE8
    TaskResult GetResult() const
    {
        return mResult;
    }

    // 0x83A58EF0
    CardStatus GetErrorCode() const
    {
        return mErrCode;
    }

    // 0x83A58EF8
    const CardInfo &GetCardInfo() const
    {
        return mCardInfo;
    }

private:
    MessageCheckCardDone(const MessageCheckCardDone &);

    MessageCheckCardDone &operator=(const MessageCheckCardDone &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MESSAGE_CHECKCARDDONE_H
