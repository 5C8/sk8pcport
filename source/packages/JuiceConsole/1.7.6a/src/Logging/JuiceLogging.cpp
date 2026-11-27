// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LoggingManager: the Juice processor that sends the game's debug output to the server while the
/// server has logging enabled.

#include "juicecore/juicecom.h"
#include "logging/juicelogging.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

#include <stdio.h>
#include <string.h>

namespace Juice {

LoggingManager *(*LoggingManager::Activate)() = LoggingManager::InstanceFunction;

enum
{
    kMaxDebugOutputLength = 768,    ///< Longer debug output is cropped to this many bytes.
    kCropNoticeOffset = 700         ///< Where the crop notice overwrites the cropped output.
};

/**
  \brief Starts disabled and not initialized (the server enables it with LOGGING_ENABLE), and
         registers itself in JuiceMgrAccess.
*/
// 0x83719258
LoggingManager::LoggingManager()
{
    mEnabled = false;
    mInitialized = false;
    JuiceMgrAccess::pJuiceLoggingMgr = this;
}

/**
  \brief Returns the logging manager, constructing it on first use.
*/
// 0x837192C0
LoggingManager *LoggingManager::InstanceFunction()
{
    static LoggingManager loggingManagerInstance;

    return &loggingManagerInstance;
}

/**
  \brief Handles a message from the server: LOGGING_ENABLE and LOGGING_DISABLE switch the debug
         output on and off; anything else is reported as an invalid command.
  \param message  A Command of the logging block.
*/
// 0x83719330
void LoggingManager::ProcessMessage(const int message)
{
    switch (message)
    {
        case LOGGING_ENABLE:
            mEnabled = true;
            mInitialized = true;
            break;

        case LOGGING_DISABLE:
            mEnabled = false;
            mInitialized = true;
            break;

        default:
            // 69 is the line of this call in the original source (passed as __LINE__ there).
            DebugSystem::WarningOnMsg(69, __FUNCTION__, __FILE__, message, "Invalid command %d was sent to the Logging Manager.");
            break;
    }
}

/**
  \brief Takes the communicator and tells the server that logging is ready (LOGGING_INIT).
  \param communicator  The Juice communicator.
*/
// 0x837193D8
void LoggingManager::Initialize(cJuiceCom *communicator)
{
    Processor::Initialize(communicator);
    SendLogCommand(LOGGING_INIT);
}

/**
  \brief Does nothing.
*/
// 0x83719418
void LoggingManager::Disable()
{
}

/**
  \brief Queues a message with no payload (the communicator sends it later; no Send here).
  \param cmd  The command.
*/
// 0x83719420
void LoggingManager::SendLogCommand(Command cmd)
{
    mCom->NewMsg(cmd);
    mCom->EndMsg();
}

/**
  \brief While logging is enabled, sends a debug output string to the server
         (LOGGING_DEBUG_OUTPUT). A string longer than kMaxDebugOutputLength is cropped: its first
         kCropNoticeOffset bytes are sent, followed by a notice with its full length.
  \param msg  The string.
*/
// 0x83719460
void LoggingManager::SendLogDebugOutput(const char *msg)
{
    if (mEnabled)
    {
        if (msg != NULL && strlen(msg) > kMaxDebugOutputLength)
        {
            char buff[kMaxDebugOutputLength];
            memcpy(buff, msg, kMaxDebugOutputLength);
            sprintf(&buff[kCropNoticeOffset], " *** JUICE CROP - %d byte string.\n\n", strlen(msg));
            SendLogOutput(buff, LOGGING_DEBUG_OUTPUT);
            return;
        }
        else
        {
            SendLogOutput(msg, LOGGING_DEBUG_OUTPUT);
        }
    }
}

/**
  \brief Queues a message carrying a string (sent later by the communicator; no Send here).
  \param msg  The string.
  \param cmd  The command.
*/
// 0x83719508
void LoggingManager::SendLogOutput(const char *msg, Command cmd)
{
    mCom->NewMsg(cmd);
    mCom->PutString(msg);
    mCom->EndMsg();
}

/**
  \brief Does nothing.
*/
// 0x83719560
void LoggingManager::Update()
{
}

} // namespace Juice
