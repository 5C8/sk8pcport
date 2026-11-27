// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ILogfile and its file and Juice remote-file implementations: the game's text logs.

#ifndef UTIL_ILOGFILE_H
#define UTIL_ILOGFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdio.h>
#include "util/ptrutil.h"

namespace Sk8 {

/// A text log: Log formats a message printf style and hands it to the implementation (LogImpl).
class ILogfile
{
public:
    // 0x830A2A38
    virtual ~ILogfile()
    {
    }

    void Log(const char *fmt, ...);

protected:
    virtual void LogImpl(const char *) = 0;
};

/// A log written to a local stdio file (mFile, NULL when it could not be opened).
class FileLogFile : public ILogfile
{
    _iobuf *mFile;

public:
    FileLogFile(const char *filename);

    virtual ~FileLogFile();

    virtual void LogImpl(const char *msg);
};

/// A log written to a local file and, through a MAX_BUFFER_SIZE buffer (mBuffer, mPos bytes used), to the remote
/// Juice file mJuiceHandle of the same name.
class JuiceFileLog : public FileLogFile
{
public:
    enum
    {
        MAX_BUFFER_SIZE = 32768,
    };

private:
    int mJuiceHandle;
    char mBuffer[32768];
    unsigned int mPos;

public:
    JuiceFileLog(const char *filename);

    virtual ~JuiceFileLog();

    virtual void LogImpl(const char *msg);

private:
    void Flush();
};

ILogfile *CreateLogFile(const char *filename);

} // namespace Sk8

#endif // UTIL_ILOGFILE_H
