// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Path::IPathToReal, Path's interface to the platform (time, file loading, message output). The
/// Path API functions (PATH_*) are declared in path.h (included here for the files that took them from
/// this header).

#ifndef PATH_IPATHTOREAL_H
#define PATH_IPATHTOREAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "path.h"
#include "pathtorwaudiocore.h"

namespace Path {

class IPathTrack;

/// What Path needs from the platform: milliseconds, stream buffer sizes, (a)synchronous file
/// loading, and the abort, debug print and log functions the game sets. realimp is the instance in
/// use (PathToRWFileSystem); Path's asserts store their file and line in assertfilename/assertfileline.
class IPathToReal
{
public:
    static IPathToReal *realimp;
    static char *assertfilename;
    static int assertfileline;
private:
    void (*pathabortmsg)(const char *, ...);
    int (*pathprintf)(const char *, ...);
    int (*pathlogf)(const char *, ...);
    SynchMode synchmode;

public:
    IPathToReal()
    : pathabortmsg(NULL),
          pathprintf(NULL),
          pathlogf(NULL)
    {
    }

    virtual ~IPathToReal()
    {
    }

    virtual void SetAbortMessageFunc(void (*f)(const char *, ...))
    {
        pathabortmsg = f;
    }

    virtual void SetDebugPrintFunc(int (*f)(const char *, ...))
    {
        pathprintf = f;
    }

    virtual void SetLogPrintFunc(int (*f)(const char *, ...))
    {
        pathlogf = f;
    }

    /**
      \brief Passes an abort message to the abort function, if the game set one.
      \param msg  The message.
    */
    void AbortMessage(char *msg)
    {
        if (pathabortmsg != NULL)
            pathabortmsg(msg);
    }

    /**
      \brief Passes a debug message to the debug print function, if the game set one.
      \param msg  The message.
    */
    void PrintMessage(char *msg)
    {
        if (pathprintf != NULL)
            pathprintf(msg);
    }

    /**
      \brief Passes a log message to the log function, prefixed with its code when there is one;
             without a log function, to the debug print function.
      \param msg   The message.
      \param code  Code printed before the message, or NULL.
    */
    void LogMessage(char *msg, char *code)
    {
        if (pathlogf != NULL)
        {
            if (code != NULL)
                pathlogf("%s  %s", code, msg);
            else
                pathlogf(msg);
        }
        else if (pathprintf != NULL)
        {
            pathprintf(msg);
        }
    }

    virtual unsigned int GetMilliseconds() = 0;

    virtual int GetMinStreamBufferSize(int) = 0;

    virtual char *LoadFile(const char *, int &, int) = 0;

    virtual int LoadFileDone(int, char *&) = 0;

    virtual char *LoadFileSync(const char *, int) = 0;

    virtual int FileExists(const char *) = 0;

    virtual int FileSize(const char *) = 0;

    virtual void SetSynchMode(SynchMode mode)
    {
        synchmode = mode;
    }

    virtual SynchMode GetSynchMode()
    {
        return synchmode;
    }
};

} // namespace Path

#endif // PATH_IPATHTOREAL_H
