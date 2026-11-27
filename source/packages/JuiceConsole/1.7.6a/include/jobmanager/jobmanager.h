// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobManager: the Juice manager that monitors the job manager's jobs (messages 1400 to 1499).

#ifndef JOBMANAGER_JOBMANAGER_H
#define JOBMANAGER_JOBMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicecore/juiceprocessor.h"

namespace Juice {

class cJuiceCom;

/**
  \brief Reports the jobs of the job manager to the Juice server.

  This platform has no job manager for it to watch (JuiceHook::JobManager and JobSubmit only
  print a message): Initialize announces the manager to the server, and every message from the
  server is ignored.
*/
class JobManager : public Processor
{
public:
    /// The manager (InstanceFunction).
    static JobManager *(*Instance)();

    /// \return  The one JobManager, made by the first call.
    static JobManager *InstanceFunction();

    /// Ignores the message (nothing to monitor on this platform).
    virtual void ProcessMessage(const int message);

    /// Takes communicator and tells the server the manager is there (JOBMANAGER_INIT).
    virtual void Initialize(cJuiceCom *communicator);

    /// Nothing to update on this platform.
    virtual void Update();

    /// Turns the job monitor off.
    virtual void Disable();

    /// \return  Whether the job monitor is on (it is until Disable).
    bool JobManagerEnabled();

private:
    JobManager();

    // 0x8371B798
    virtual ~JobManager() { }

    static const unsigned int kMaxJobs = 127;                               ///< Most jobs tracked.
    static const unsigned int mkDefaultJobMonitorUpdateInterval = 500;      ///< mJobMonitorUpdateInterval at start.

    bool mJobMonitorEnabled;                ///< On until Disable.
    unsigned int mNumJobs;                  ///< Jobs tracked.
    unsigned int mJobMonitorIntervalCurrent;    // Interval timing: set to 0 at construction,
    unsigned int mJobMonitorIntervalStart;      // otherwise unused on this platform.
    unsigned int mJobMonitorUpdateInterval;
};

} // namespace Juice

#endif // JOBMANAGER_JOBMANAGER_H
