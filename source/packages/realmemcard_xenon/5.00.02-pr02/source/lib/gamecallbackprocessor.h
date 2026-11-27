// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::GameCallbackProcessor: delivers the memory card messages to the game's IGameInterface.

#ifndef SOURCE_LIB_GAMECALLBACKPROCESSOR_H
#define SOURCE_LIB_GAMECALLBACKPROCESSOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard_core/message.h"
#include "realmemcard_core/messageptr.h"

namespace RealmcCore {

class MessageQueue;

} // namespace RealmcCore

namespace RealmcIface {

class IGameInterface;
class MessageBootupDone;
class MessageCardRemoved;
class MessageCheckCardDone;
class MessageCheckLoadedData;
class MessageClearEntries;
class MessageDeleteDone;
class MessageEntryFound;
class MessageEnumDone;
class MessageLoadDone;
class MessageLoadReady;
class MessageSaveCheckDone;
class MessageSaveDone;
class MessageSaveReady;
class MessageSetActiveCardDone;
class MessageSetAutosaveDone;

/// Message processor on the game side of the message queue: turns each memory card message (task
/// results, entries found, messages to show or clear, TRC messages) into the matching IGameInterface
/// call, and keeps the message on display.
class GameCallbackProcessor : public RealmcCore::IMessageProcessor
{
    IGameInterface *mIGame;
    RealmcCore::MessageQueue *mMessageQueue;
    RealmcCore::MessagePtr mDisplayedMessage;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A547E8
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("GameCallbackProcessor", size);
    }

    static void operator delete(void *, void *);

    // 0x83A59058
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    GameCallbackProcessor(IGameInterface *igame, RealmcCore::MessageQueue *iQueue);

    virtual ~GameCallbackProcessor();

    virtual void ProcessMessage(const RealmcCore::Message *m);

    virtual void ProcessMessage(const RealmcCore::MessageString *m);

    virtual void ProcessMessage(const RealmcCore::Response *m);

    virtual void ProcessMessage(const RealmcCore::MessageTrc *m);

    virtual void ProcessMessage(const RealmcCore::MessageClear *m);

    virtual void ProcessMessage(const MessageBootupDone *m);

    virtual void ProcessMessage(const MessageSaveCheckDone *m);

    virtual void ProcessMessage(const MessageSaveDone *m);

    virtual void ProcessMessage(const MessageLoadDone *m);

    virtual void ProcessMessage(const MessageDeleteDone *m);

    virtual void ProcessMessage(const MessageEnumDone *m);

    virtual void ProcessMessage(const MessageEntryFound *m);

    virtual void ProcessMessage(const MessageCheckCardDone *m);

    virtual void ProcessMessage(const MessageLoadReady *m);

    virtual void ProcessMessage(const MessageSetAutosaveDone *m);

    virtual void ProcessMessage(const MessageClearEntries *m);

    virtual void ProcessMessage(const MessageCheckLoadedData *m);

    virtual void ProcessMessage(const MessageCardRemoved *m);

    virtual void ProcessMessage(const MessageSaveReady *m);

    virtual void ProcessMessage(const MessageSetActiveCardDone *m);
};

extern unsigned int gLastTcrMessageId;

} // namespace RealmcIface

#endif // SOURCE_LIB_GAMECALLBACKPROCESSOR_H
