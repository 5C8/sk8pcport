// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ILogfile: formatted log output to a local file (FileLogFile) and to Juice (JuiceFileLog).

#include "ilogfile.h"

#include "EASTL/algorithm.h"
#include "fileio/juiceremotefilemanager.h"
#include "juicecore/juicecore.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/confman/consolevarman.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/fixfilepath.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/memory.h"

#include <stdio.h>
#include <string.h>

namespace Sk8 {

/**
  \brief Formats a message (printf style, at most 2047 characters) and hands it to LogImpl.
  \param fmt  The format string, followed by its arguments.
*/
// 0x830A49F0
void ILogfile::Log(const char *fmt, ...)
{
    char buffer[2048];
    va_list argList;

    va_start(argList, fmt);
    rw::core::stdc::Vsnprintf(buffer, sizeof(buffer), fmt, argList);
    buffer[sizeof(buffer) - 1] = '\0';
    LogImpl(buffer);
}

/**
  \brief Opens (truncates) the log file for writing.
  \param filename  The file name, made a full path with FixFopenPath.
*/
// 0x830B3DB8
FileLogFile::FileLogFile(const char *filename)
{
    char szFilename[256];

    FixFopenPath(filename, szFilename);
    mFile = fopen(szFilename, "w");
}

/**
  \brief Closes the log file, if it was opened.
*/
// 0x830A4A90
FileLogFile::~FileLogFile()
{
    if (mFile != NULL)
        fclose(mFile);
}

/**
  \brief Writes a message to the log file, if it was opened.
  \param msg  The message (written as a format string, as the binary does).
*/
// 0x830A4AF8
void FileLogFile::LogImpl(const char *msg)
{
    if (mFile != NULL)
        fprintf(mFile, msg);
}

/**
  \brief Opens the local log file and a remote Juice file of the same name (without its directory).
  \param filename  The file name.
*/
// 0x830B3E30
JuiceFileLog::JuiceFileLog(const char *filename)
    : FileLogFile(filename)
{
    char szFilename[256];

    mPos = 0;
    // The remote file gets only the name part of the full path.
    FixFopenPath(filename, szFilename);
    char *name;
    char *separator = strrchr(szFilename, '\\');
    if (separator != NULL || (separator = strrchr(szFilename, '/')) != NULL)
        name = separator + 1;
    else
        name = szFilename;
    mJuiceHandle = Juice::JuiceHook::Instance()->RemoteFileOpen(name, Juice::OVERWRITE, Juice::DATA);
}

/**
  \brief Sends what is still buffered to Juice and closes the remote file (the base class closes
         the local one).
*/
// 0x830B3FD0
JuiceFileLog::~JuiceFileLog()
{
    Flush();

    if (mJuiceHandle != 0)
        Juice::JuiceHook::Instance()->RemoteFileClose(mJuiceHandle);
}

/**
  \brief Writes a message to the local file and appends it to the Juice buffer, which is sent
         whenever it fills up.
  \param msg  The message.
*/
// 0x830B40B8
void JuiceFileLog::LogImpl(const char *msg)
{
    FileLogFile::LogImpl(msg);

    if (mJuiceHandle != 0)
    {
        const unsigned int length = strlen(msg);
        unsigned int written = 0;
        while (written < length)
        {
            unsigned int avail = MAX_BUFFER_SIZE - mPos;

            if (avail == 0)
            {
                Flush();
                avail = MAX_BUFFER_SIZE - mPos;
            }

            const unsigned int toWrite = eastl::min_alt(avail, length - written);
            XCORE_ASSERT(toWrite != 0);
            rw::core::stdc::MemCopy(&mBuffer[mPos], &msg[written], toWrite);
            written += toWrite;
            mPos += toWrite;
        }
    }
}

/**
  \brief Sends the buffered text to the remote Juice file and empties the buffer.
*/
// 0x830B3F58
void JuiceFileLog::Flush()
{
    if (mJuiceHandle != 0 && mPos != 0)
    {
        Juice::JuiceHook::Instance()->RemoteFileWrite(mJuiceHandle, mPos, mBuffer);
        mPos = 0;
    }
}

/**
  \brief Creates the game's log: a JuiceFileLog (online memory category).
  \param filename  The file name.
  \return            The new log.
*/
// 0x830B42C8
ILogfile *CreateLogFile(const char *filename)
{
    return new (kMemCategory_Online, "JuiceFileLog", EA::Allocator::MEM_TEMP) JuiceFileLog(filename);
}

} // namespace Sk8
