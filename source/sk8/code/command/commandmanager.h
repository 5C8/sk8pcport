// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::CommandManager: registry that dispatches Commands to their ICommandReceivers.

#ifndef COMMAND_COMMANDMANAGER_H
#define COMMAND_COMMANDMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_map.h"
#include "util/synclog.h"
#include "command/commandtypes.h"

namespace Sk8 {

class Command;
class ICommandReceiver;

/// Dispatches Commands to command receivers (1636 bytes): RegisterReceiver and UnregisterReceiver keep a
/// fixed_map of up to 57 receivers by receiver id; DoCommand records the command (receiver id, type, data size and
/// CRC) in the sync log when addToCRC is set and the sync level allows, then calls OnCommand of its receiver
/// ("Warning no reciever for Id %d, command %d" when there is none); Reset clears the sync log and GetSyncLog
/// appends it to another log under a "CommandManager" table token.
class CommandManager
{
    typedef eastl::fixed_map<unsigned int,ICommandReceiver *,57,1,eastl::less<unsigned int>,eastl::allocator> ReceiverMap;
    eastl::fixed_map<unsigned int,ICommandReceiver *,57,1,eastl::less<unsigned int>,eastl::allocator> mMap;
    SyncLog mSyncLog;

public:
    CommandManager();

    ~CommandManager();

    void RegisterReceiver(ICommandReceiver *receiver);

    void UnregisterReceiver(ICommandReceiver *receiver);

    void DoCommand(const Command &command, bool addToCRC);

    void Reset();

    void GetSyncLog(SyncLog &log) const;
};

} // namespace Sk8

#endif // COMMAND_COMMANDMANAGER_H
