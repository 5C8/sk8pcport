// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PrintChannelMan: the game's print manager with named, switchable print channels and a log file.

#ifndef MAIN_SK8PRINTCHANNELMAN_H
#define MAIN_SK8PRINTCHANNELMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xfixed_vector.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xmap.h"
#include "EASTL/map.h"
#include "physics/iphysical.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xless.h"
#include "eathread/eathread_mutex.h"
#include "xcore/impl/print.h"

#include <stdio.h>

class cVarBoolRef;

namespace Sk8 {

class PrintLogFile;

/// The game's print manager (8 bytes): every call goes to its Internal implementation (mpImpl, allocated in the debug
/// memory category).
class PrintChannelMan : public xcore::IPrintManger
{
public:
    /// Implementation of PrintChannelMan (252 bytes): the print channels in a fixed vector of 50 and in a map by name
    /// (ignoring case); AddChannel (a name of 1 to 31 characters, before the cvar manager exists) creates a tChannel,
    /// PrintChannel prints through the base print manager only when its channel is enabled and reports an undefined
    /// channel, Print also writes to the log file (opened by setupLogFile), Flush flushes it.
    class Internal : public xcore::IPrintManger
    {
    public:
        /// One print channel (164 bytes): its name, the label (kbDebugPrint_<name>) and caption (<name> Channel) of its
        /// cvar and the bool cvar mpbEnabled that switches it on and off.
        struct tChannel
        {
            char mChannelName[32];
            char mLabelString[64];
            char mCaptionString[64];
            cVarBoolRef *mpbEnabled;

            tChannel(const char *channel_name, bool bEnabled);

            ~tChannel();

            bool IsEnabled();

            void Enable(bool bVal);

            void OnChange(bool);
        };

        typedef xcore::xfixed_vector<PrintChannelMan::Internal::tChannel *,50,18,0,0> tChannelVector;
        typedef xcore::xmap<char const *,PrintChannelMan::Internal::tChannel *,18,0,xcore::string_no_case_less> tChannelMap;
    private:
        PrintLogFile *mLogFile;
        xcore::xfixed_vector<PrintChannelMan::Internal::tChannel *,50,18,0,0> mChannelVector;
        xcore::xmap<char const *,PrintChannelMan::Internal::tChannel *,18,0,xcore::string_no_case_less> mChannelMap;

    public:
        Internal();

        virtual void AddChannel(const char *channel_name, bool bEnabled);

        virtual void EnableChannel(const char *channel_name);

        virtual void DisableChannel(const char *channel_name);

        virtual bool IsChannelEnabled(const char *channel_name);

        virtual void PrintChannel(const char *channelName, const char *file, unsigned int line, const char *format, char *args);

        virtual void Print(const char *buf);

        virtual void Flush();

    private:
        virtual ~Internal();

        PrintChannelMan::Internal::tChannel *findChannel(const char *channel_name);

        void setupLogFile();
    };

private:
    PrintChannelMan::Internal *mpImpl;

public:
    PrintChannelMan();

    virtual ~PrintChannelMan();

    virtual void AddChannel(const char *channel_name, bool bEnable);

    virtual void EnableChannel(const char *channel_name);

    virtual void DisableChannel(const char *channel_name);

    virtual bool IsChannelEnabled(const char *channel_name);

    virtual void PrintChannel(const char *channelName, const char *file, unsigned int line, const char *format, char *args);

    virtual void Print(const char *buf);

    virtual void Flush();
};

/// Log file of the print output (32840 bytes): OpenLogFile creates
/// <kLogPath>\<month>-<day>-<year>\<hour>_<minute>_<second>.log, Print collects text in a 32 KB buffer under the mutex
/// and flushes it at each newline and when the buffer is full.
class PrintLogFile
{
    _iobuf *mFile;
    EA::Thread::Mutex mMutex;
    char mBuffer[32769];
    char *mEnd;
    char *mIt;

public:
    ~PrintLogFile();

    static PrintLogFile *OpenLogFile();

    void Print(const char *buf);

    void Flush();

private:
    PrintLogFile(_iobuf *file);

    void Write(const char *data);
};

/// Directory of the log files ("d:\logs").
extern const char *kLogPath;

} // namespace Sk8

#endif // MAIN_SK8PRINTCHANNELMAN_H
