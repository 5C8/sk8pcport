// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CommandManager: registers the command receivers by id and dispatches each command to its
/// receiver, recording the commands in a sync log for networked games.

#include "commandmanager.h"

#include "be/be.h"
#include "be/be_game.h"
#include "Command/Command.h"
#include "interfaces/icommandreceiver.h"
#include "netcontent.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

// (#line: the functions sit on the lines of the original file; the asserts report lines 33, 40, 49
// and 85, the warning line 90.)

namespace Sk8 {

/// Creates the manager with no receivers and a world-scope sync log at the high sync level.
// 0x82A18C98
CommandManager::CommandManager()
    : mSyncLog(SyncLog::SL_High, SyncLog::SS_World)
#line 24
{
}

/// Every receiver must have been unregistered before.
// 0x82A18AB0
CommandManager::~CommandManager()
#line 31
{

    XCORE_ASSERT(mMap.empty());
}

/**
  \brief Registers a command receiver under its receiver id; the id must not be in use.
  \param receiver  The receiver.
*/
// 0x82A18ED8
void CommandManager::RegisterReceiver(ICommandReceiver *receiver)
#line 39
{
    XCORE_ASSERT(mMap.find(receiver->GetReceiverID()) == mMap.end());
    mMap.insert(ReceiverMap::value_type(receiver->GetReceiverID(), receiver));
}

/**
  \brief Unregisters a command receiver; it must have been registered.
  \param receiver  The receiver.
*/
// 0x82A188F0
void CommandManager::UnregisterReceiver(ICommandReceiver *receiver)
#line 47
{
    ReceiverMap::iterator it = mMap.find(receiver->GetReceiverID());
    XCORE_ASSERT(it != mMap.end());
    mMap.erase(it);
}

/// Clears the sync log.
// 0x82A15938
void CommandManager::Reset()
#line 56
{
    mSyncLog.Clear();
}

/**
  \brief Dispatches a command to the receiver registered under its receiver id, or prints a warning
         when there is none.
  \param command   The command.
  \param addToCRC  Whether to record the command in the sync log (only done from the medium sync
                   level up).
*/
// 0x82A180E8
void CommandManager::DoCommand(const Command &command, bool addToCRC)
#line 63
{
    // (GetGameInfo returns the back end's static game info: only the sGameInfo read is left of this.)
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    if (addToCRC && gameBackEnd->GetGameInfo().syncLevel >= SyncLog::SL_Med)
    {
        mSyncLog.AddToken(MakeTableToken(mSyncLog, "Command", TableSyncToken::PUSH));
        DoCRC(mSyncLog, command.GetReceiverID());
        mSyncLog.AddToken(MakeValueToken(mSyncLog, "ReceiverID", command.GetReceiverID()));
        DoCRC(mSyncLog, command.GetType());
        mSyncLog.AddToken(MakeValueToken(mSyncLog, "Type", command.GetType()));
        DoCRC(mSyncLog, command.GetDataSize());
        mSyncLog.AddToken(MakeValueToken(mSyncLog, "DataSize", command.GetDataSize()));
        DoCRC(mSyncLog, Net::GetCRC(command.GetDataPtr(), command.GetDataSize()));   // (the data's CRC is computed again for the token)
        mSyncLog.AddToken(MakeValueToken(mSyncLog, "DataCRC", Net::GetCRC(command.GetDataPtr(), command.GetDataSize())));
        mSyncLog.AddToken(MakeTableToken(mSyncLog, NULL, TableSyncToken::POP));
    }

    // Logged or not, the command is dispatched; one for an unregistered receiver id only warns.
    ReceiverMap::iterator it = mMap.find(command.GetReceiverID());
    if (it != mMap.end())
    {
        ICommandReceiver *receiver = it->second;
        XCORE_ASSERT(receiver);
        receiver->OnCommand(command);
    }
    else
    {
        XCORE_SPAM("Warning no reciever for Id %d, command %d", command.GetReceiverID(), command.GetType());
    }
}

/**
  \brief Moves the commands recorded since the last call into another log, as a "CommandManager"
         table.
  \param log  The log to append to.
*/
// 0x82A15F38
void CommandManager::GetSyncLog(SyncLog &log) const
#line 97
{
    log.AddToken(MakeTableToken(log, "CommandManager", TableSyncToken::PUSH));
    // The function is const, but the recorded tokens are handed over: the own log is emptied.
    SyncLog &syncLog = const_cast<SyncLog &>(mSyncLog);
    log.Append(syncLog);
    syncLog.Clear();
    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

} // namespace Sk8
