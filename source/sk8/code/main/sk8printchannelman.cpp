// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PrintChannelMan (the game's print manager: named print channels switched by cvars) and
/// Sk8::PrintLogFile (a time-stamped log of the console output under d:\logs).

#include "sk8printchannelman.h"

#include "debug/manager.h"
#include "rw/core/filesys/directory.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/confman/consolevarman.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/util/fixfilepath.h"
#include "scaffold/util/singletonholder.h"

#include <stdio.h>
#include <time.h>

#if defined(SK8_PC)
#include "sk8pc/options.h"
#include "sk8pc/paths.h"
#endif

namespace Sk8 {

const char *kLogPath = "d:\\logs";

typedef SingletonHolder<cVarMan, DynamicMemorySingletonTypeTraits<cVarMan> > CVarManHolder;

/// \brief Writes out the buffered text and closes the log file.
// 0x82BFA160
#line 29
PrintLogFile::~PrintLogFile()
{
    Flush();

    fclose(mFile);
}

/**
  \brief Creates a log file <kLogPath>\<month>-<day>-<year>\<hour>_<minute>_<second>.log.
  \return  The log file, or NULL when it could not be created.
*/
// 0x82C00DC0
#line 36
PrintLogFile *PrintLogFile::OpenLogFile()
{
    __time64_t now = _time64(NULL);
    tm *local = _localtime64(&now);

    XCORE_ASSERT(local != NULL);

#if defined(SK8_PC)
    // PC port: the console log goes beside the port's log file (sk8pc::GetGameLogDir: default
    // %LOCALAPPDATA%\Skate\logs; --log <file>: that file's folder), not into d:\logs = the install folder.
    if (const char *dir = sk8pc::GetGameLogDir())
    {
        if (dir[0])
        {
            char hostName[sk8pc::kMaxPath + 64];
            snprintf(hostName, sizeof(hostName), "%s\\%02d-%02d-%04d\\%02d_%02d_%02d.log", dir, local->tm_mon, local->tm_mday,
                     local->tm_year + 1900, local->tm_hour, local->tm_min, local->tm_sec);   // month: the binary's bug, below
            sk8pc::CreateParentDirectories(hostName);
            wchar_t wide[sk8pc::kMaxPath + 64];
            _iobuf *hostFile = sk8pc::Utf8ToWide(hostName, wide, sizeof(wide) / sizeof(wide[0])) ? _wfopen(wide, L"wb") : NULL;
            if (hostFile == NULL)
            {
                return NULL;
            }
            return new (kMemCategory_Debug, "PrintLogFile", 1) PrintLogFile(hostFile);
        }
    }
#endif

    rw::core::filesys::CreateDirectory(kLogPath);

    // Binary bug, kept: tm_mon is 0-based, so the folder's month is one less than the date's.
    char path[256];
    rw::core::stdc::Snprintf(path, sizeof(path), "%s\\%02d-%02d-%04d", kLogPath, local->tm_mon, local->tm_mday, local->tm_year + 1900);
    rw::core::filesys::CreateDirectory(path);

    char filename[256];
    rw::core::stdc::Snprintf(filename, sizeof(filename), "%s\\%02d_%02d_%02d.log", path, local->tm_hour, local->tm_min, local->tm_sec);

    char fixedFilename[256];
    FixFopenPath(filename, fixedFilename);
    _iobuf *file = fopen(fixedFilename, "wb");
    if (file == NULL)
    {
        return NULL;
    }

    return new (kMemCategory_Debug, "PrintLogFile", 1) PrintLogFile(file);
}

/**
  \brief Adds text to the log: each line is written out (Flush) at its newline.
  \param buf  The text.
*/
// 0x82BFA1B0
#line 70
void PrintLogFile::Print(const char *buf)
{
    const int length = strlen(buf);
    mMutex.Lock();

    for (int i = 0; i < length; ++i)
    {
        // Binary bug, kept: a character that meets a full buffer is dropped (the buffer is
        // written out instead).
        if (buf[i] == '\n' || mIt == mEnd)
        {
            Flush();
        }
        else
        {
            *mIt = buf[i];
            ++mIt;
        }
    }

    mMutex.Unlock();
}

/**
  \brief Writes the buffered line to the file with a time stamp ("hh:mm:ss - ") and a CR/LF, then
         empties the buffer.
*/
// 0x82BF45D0
#line 91
void PrintLogFile::Flush()
{
    mMutex.Lock();

    __time64_t now = _time64(NULL);
    tm *local = _localtime64(&now);
    XCORE_ASSERT(local != NULL);

    char timeStamp[256];
    rw::core::stdc::Snprintf(timeStamp, sizeof(timeStamp), "%02d:%02d:%02d - ", local->tm_hour, local->tm_min, local->tm_sec);
    Write(timeStamp);

    *mIt = '\0';
    Write(mBuffer);

    mIt = mBuffer;
    Write("\r\n");
    fflush(mFile);

    mMutex.Unlock();
}

/**
  \brief Starts a log in an open file with the game version.
  \param file  The open file.
*/
// 0x82BFA2A0
#line 119
PrintLogFile::PrintLogFile(_iobuf *file) : mFile(file), mMutex(NULL, true), mEnd(&mBuffer[sizeof(mBuffer) - 1]), mIt(mBuffer)
{
    XCORE_ASSERT(file != NULL);
    rw::core::stdc::MemClear(mBuffer, sizeof(mBuffer));

    Print("Sk8 Log: Game Version: ");
    Print(GetGameVersionString());
    Print("\n");
}

/// \brief Writes a string to the file (unbuffered).
// 0x82BED2F8
#line 129
void PrintLogFile::Write(const char *data)
{
    fwrite(data, strlen(data), 1, mFile);
}

/**
  \brief Creates a channel and its cvar (Debug_Print\kbDebugPrint_<name>, "<name> Channel").
  \param channel_name  The name (1 to 31 characters).
  \param bEnabled      Whether the channel starts enabled.
*/
// 0x82BED340
#line 196
PrintChannelMan::Internal::tChannel::tChannel(const char *channel_name, bool bEnabled)
{
    // The name is not passed to the message's %s (as in the binary).
    XCORE_ASSERT_MSG(channel_name != NULL && rw::core::stdc::StringLength(channel_name) <= sizeof(mChannelName) - 1, "Invalid channel name (%s) mus be >0 and <=%d characters long", sizeof(mChannelName) - 1);

    rw::core::stdc::StringCopy(mChannelName, channel_name);

    rw::core::stdc::Snprintf(mLabelString, sizeof(mLabelString) - 1, "kbDebugPrint_%s", channel_name);
    rw::core::stdc::Snprintf(mCaptionString, sizeof(mCaptionString) - 1, "%s Channel", channel_name);
    mpbEnabled = new (kMemCategory_Debug, "cVarBoolRef", 1) cVarBoolRef("Debug_Print", mLabelString, mCaptionString, bEnabled, NULL);
}

/// \brief Destroys the channel and its cvar.
// 0x82BED478
#line 212
PrintChannelMan::Internal::tChannel::~tChannel()
{
    delete mpbEnabled;
}

/// \brief Whether the channel's cvar is on.
// 0x82BED4A8
#line 219
bool PrintChannelMan::Internal::tChannel::IsEnabled()
{
    return *mpbEnabled;
}

/**
  \brief Switches the channel's cvar (the cvar manager must exist).
  \param bVal  On or off.
*/
// 0x82BF4758
#line 228
void PrintChannelMan::Internal::tChannel::Enable(bool bVal)
{

    XCORE_ASSERT_MSG(CVarManHolder::IsValid(), "TheCVarMan mus be created before a channel's acivation state can be modifed. You can enable a channel by default using AddChannel\n");
    mpbEnabled->Set(bVal);
}

/// \brief Constructs the implementation with no channels and opens the log file.
// 0x82C0B9A8
#line 241
PrintChannelMan::Internal::Internal() : mLogFile(NULL)
{
    setupLogFile();
}

/// \brief Deletes the channels and the log file.
// 0x82C091F8
#line 246
PrintChannelMan::Internal::~Internal()
{
    for (unsigned int i = 0; i < mChannelVector.size(); ++i)
    {
        delete mChannelVector[i];
        mChannelVector[i] = NULL;
    }
    mChannelVector.clear();

    delete mLogFile;
    mLogFile = NULL;
}

/**
  \brief Adds a channel (before the cvar manager exists; at most 50); an existing name is ignored.
  \param channel_name  The name (1 to 31 characters; case is ignored).
  \param bEnabled      Whether the channel starts enabled.
*/
// 0x82C182F0
#line 260
void PrintChannelMan::Internal::AddChannel(const char *channel_name, bool bEnabled)
{
    // The name is not passed to the message's %s (as in the binary).
    XCORE_ASSERT_MSG(channel_name != NULL && rw::core::stdc::StringLength(channel_name) <= sizeof(((tChannel *)0)->mChannelName) - 1, "Invalid channel name (%s) mus be >0 and <=%d characters long", sizeof(((tChannel *)0)->mChannelName) - 1);

    if (findChannel(channel_name) == NULL)
    {
        // The channel's cvar is registered when the cvar manager is created.

        XCORE_ASSERT_MSG(!CVarManHolder::IsValid(), "Print Channels Must be added before TheCVarMan is Created\n");

        // Channel cvars live in debug memory.

        tChannel *channel = new (kMemCategory_Debug, "PrintChannel", 1) tChannel(channel_name, bEnabled);

        XCORE_ASSERT_MSG(mChannelVector.size() < 50, "Max Print Channels %d Exceeded", 50);
        mChannelVector.push_back(channel);


        mChannelMap[channel_name] = channel;
    }
}

/**
  \brief Turns a channel on (unknown names are ignored).
  \param channel_name  The channel.
*/
// 0x82C00F40
#line 282
void PrintChannelMan::Internal::EnableChannel(const char *channel_name)
{
    tChannel *channel = findChannel(channel_name);
    if (channel != NULL)
    {

        channel->Enable(true);
    }
}

/**
  \brief Turns a channel off (unknown names are ignored).
  \param channel_name  The channel.
*/
// 0x82C01010
#line 291
void PrintChannelMan::Internal::DisableChannel(const char *channel_name)
{
    tChannel *channel = findChannel(channel_name);
    if (channel != NULL)
    {

        channel->Enable(false);
    }
}

/**
  \brief Whether a channel is on.
  \param channel_name  The channel.
  \return              false for an unknown channel.
*/
// 0x82C010E0
#line 300
bool PrintChannelMan::Internal::IsChannelEnabled(const char *channel_name)
{
    tChannel *channel = findChannel(channel_name);
    if (channel != NULL)
    {
        return channel->IsEnabled();
    }

    return false;
}

/**
  \brief Prints to a channel when it is on; an unknown channel is reported.
  \param channelName  The channel.
  \param file         Source file of the print.
  \param line         Source line of the print.
  \param format       printf format.
  \param args         Format arguments.
*/
// 0x82C01180
#line 310
void PrintChannelMan::Internal::PrintChannel(const char *channelName, const char *file, unsigned int line, const char *format, char *args)
{
    tChannel *channel = findChannel(channelName);
    if (channel == NULL)
    {
        XCORE_SPAM("xPrint ERROR. %s channel is not defined\n", channelName);
        return;
    }

    if (channel->IsEnabled())
    {
        IPrintManger::Print(file, line, format, args);
    }
}

/**
  \brief Prints a string to the console and the log file.
  \param buf  The text.
*/
// 0x82BFA408
#line 325
void PrintChannelMan::Internal::Print(const char *buf)
{
    IPrintManger::Print(buf);

    if (mLogFile != NULL)
    {
        mLogFile->Print(buf);
    }
}

/// \brief Writes out the log file's buffered text.
// 0x82BF47D0
#line 336
void PrintChannelMan::Internal::Flush()
{
    if (mLogFile != NULL)
    {
        mLogFile->Flush();
    }
}

/**
  \brief Finds a channel by name (ignoring case).
  \param channel_name  The name.
  \return              The channel, or NULL.
*/
// 0x82BFA468
#line 344
PrintChannelMan::Internal::tChannel *PrintChannelMan::Internal::findChannel(const char *channel_name)
{

    tChannelMap::iterator it = mChannelMap.find(channel_name);
    if (it != mChannelMap.end())
    {
        return it->second;
    }

    return NULL;
}

/// \brief Opens the log file.
// 0x82C01270
#line 355
void PrintChannelMan::Internal::setupLogFile()
{
    mLogFile = PrintLogFile::OpenLogFile();
}

/// \brief Constructs the print manager (its implementation in debug memory).
// 0x82C0BAD0
#line 361
PrintChannelMan::PrintChannelMan()
{
    mpImpl = new (kMemCategory_Debug, "PrintChannelMan::Internal", 1) Internal();
}

/// \brief Destroys the print manager and its implementation.
// 0x82BED548
#line 366
PrintChannelMan::~PrintChannelMan()
{
    // Internal's destructor is private: it is reached through the print manager interface (the
    // same virtual call).
    delete static_cast<xcore::IPrintManger *>(mpImpl);
}

/**
  \brief Forwards to the implementation: see PrintChannelMan::Internal.
*/
// 0x82BED5C0
#line 371
void PrintChannelMan::AddChannel(const char *channel_name, bool bEnable)
{
    mpImpl->AddChannel(channel_name, bEnable);
}

// 0x82BED5E0
#line 376
void PrintChannelMan::EnableChannel(const char *channel_name)
{
    mpImpl->EnableChannel(channel_name);
}

// 0x82BED600
#line 381
void PrintChannelMan::DisableChannel(const char *channel_name)
{
    mpImpl->DisableChannel(channel_name);
}

// 0x82BED620
#line 387
bool PrintChannelMan::IsChannelEnabled(const char *channel_name)
{
    return mpImpl->IsChannelEnabled(channel_name);
}

// 0x82BED640
#line 393
void PrintChannelMan::PrintChannel(const char *channelName, const char *file, unsigned int line, const char *format, char *args)
{
    mpImpl->PrintChannel(channelName, file, line, format, args);
}

// 0x82BED660
#line 398
void PrintChannelMan::Print(const char *buf)
{
    mpImpl->Print(buf);
}

// 0x82BED680
#line 403
void PrintChannelMan::Flush()
{
    mpImpl->Flush();
}

} // namespace Sk8
