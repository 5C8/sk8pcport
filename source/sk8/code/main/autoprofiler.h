// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AutoProfiler (the frame time triggered XML profiler) and the null print manager.

#ifndef MAIN_AUTOPROFILER_H
#define MAIN_AUTOPROFILER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xmlprofiler.h"
#include "xcore/impl/print.h"
#include "util/integrators/rk4integrator.h"
namespace Sk8 {
namespace Input {

class InputSK8;

} // namespace Input

/// An XML profiler that writes a profile on its own whenever a frame takes longer than mTimeThreshold (or when one is
/// requested, RequestProfile).
class AutoProfiler : public XmlProfiler
{
    float mTimeThreshold;
    bool mExplicitRequest;

public:
    AutoProfiler(const char *threadName, float timeThreshold);

    virtual ~AutoProfiler();

    // 0x82BEC560
#line 30
    void RequestProfile() { mExplicitRequest = true; }

protected:
    virtual void AnalyzeImpl(const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle> &events);

    // 0x82BFB068, 0x82BFB070, 0x82BFB078: the profiler draws, reads and captures nothing of its own
#line 34
    virtual void DrawImpl() {}
    virtual void InputImpl(Input::InputSK8 *input) {}
    virtual void StartCaptureImpl(int numframes) {}
};

/// A print manager that prints nothing (gNullPrintManager).
class NullPrintManager : public xcore::IPrintManger
{
public:
    NullPrintManager();

    virtual ~NullPrintManager();

    virtual void AddChannel(const char *channel_name, bool bEnable);

    virtual void EnableChannel(const char *channel_name);

    virtual void DisableChannel(const char *channel_name);

    virtual bool IsChannelEnabled(const char *channel_name);

    virtual void PrintChannel(const char *channelName, const char *file, unsigned int line, const char *format, char *args);

    virtual void Print(const char *buf);

    virtual void Print(const char *file, unsigned int line, const char *format, char *args);
};

extern NullPrintManager gNullPrintManager;

} // namespace Sk8

#endif // MAIN_AUTOPROFILER_H
