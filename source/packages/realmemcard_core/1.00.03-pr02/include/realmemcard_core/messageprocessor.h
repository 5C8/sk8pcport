// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::IMessageProcessor: the visitor every memory-card message is applied to.
///
/// Recreated: the PDB module file lists name this header (every realmemcard_xenon unit that handles messages),
/// but the tree had no copy; the class moved here from message.h.

#ifndef REALMEMCARD_CORE_MESSAGEPROCESSOR_H
#define REALMEMCARD_CORE_MESSAGEPROCESSOR_H

#if defined _MSC_VER
    #pragma once
#endif

namespace RealmcIface {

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

} // namespace RealmcIface

namespace RealmcCore {

class Message;
class MessageClear;
class MessageString;
class MessageTrc;
class Response;

/// Interface that handles the memory-card messages: one ProcessMessage overload per message type.
class IMessageProcessor
{
public:
    // 0x83A4F2A8
    virtual ~IMessageProcessor()
    {
    }

    virtual void ProcessMessage(const Message *) = 0;

    virtual void ProcessMessage(const Response *) = 0;

    virtual void ProcessMessage(const MessageString *) = 0;

    virtual void ProcessMessage(const MessageTrc *) = 0;

    virtual void ProcessMessage(const MessageClear *) = 0;

    virtual void ProcessMessage(const RealmcIface::MessageBootupDone *) = 0;

    virtual void ProcessMessage(const RealmcIface::MessageSaveCheckDone *) = 0;

    virtual void ProcessMessage(const RealmcIface::MessageSaveDone *) = 0;

    virtual void ProcessMessage(const RealmcIface::MessageLoadDone *) = 0;

    virtual void ProcessMessage(const RealmcIface::MessageDeleteDone *) = 0;

    virtual void ProcessMessage(const RealmcIface::MessageEnumDone *) = 0;

    virtual void ProcessMessage(const RealmcIface::MessageEntryFound *) = 0;

    virtual void ProcessMessage(const RealmcIface::MessageCheckCardDone *) = 0;

    virtual void ProcessMessage(const RealmcIface::MessageLoadReady *) = 0;

    virtual void ProcessMessage(const RealmcIface::MessageSetAutosaveDone *) = 0;

    virtual void ProcessMessage(const RealmcIface::MessageClearEntries *) = 0;

    virtual void ProcessMessage(const RealmcIface::MessageCheckLoadedData *) = 0;

    virtual void ProcessMessage(const RealmcIface::MessageCardRemoved *) = 0;

    virtual void ProcessMessage(const RealmcIface::MessageSaveReady *) = 0;

    virtual void ProcessMessage(const RealmcIface::MessageSetActiveCardDone *) = 0;
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_MESSAGEPROCESSOR_H
