// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LoggingManager: forwards the game's debug output to the Juice server's log.

#ifndef LOGGING_JUICELOGGING_H
#define LOGGING_JUICELOGGING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juice/inireader.h"
#include "juicecore/juiceprocessor.h"

namespace Juice {

class cJuiceCom;

/// Singleton processor for the server's logging commands (LOGGING_ENABLE / LOGGING_DISABLE):
/// while the server has logging enabled, sends it the game's debug output (strings over 768
/// bytes cropped).
class LoggingManager : public Processor
{
public:
    static LoggingManager *(*Activate)();

    static LoggingManager *InstanceFunction();

    virtual void ProcessMessage(const int message);

    virtual void Initialize(cJuiceCom *communicator);

    virtual void Update();

    virtual void Disable();

    virtual void SendLogDebugOutput(const char *msg);

private:
    void SendLogCommand(Command cmd);

    void SendLogOutput(const char *msg, Command cmd);

    LoggingManager();

    virtual ~LoggingManager()
    {
    }
};

} // namespace Juice

#endif // LOGGING_JUICELOGGING_H
