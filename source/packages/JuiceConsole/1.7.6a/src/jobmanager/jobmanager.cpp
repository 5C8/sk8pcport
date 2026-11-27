// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobManager: the Juice manager for job monitoring. On this platform it only announces itself to
/// the server; there are no jobs to report.

#include "jobmanager/jobmanager.h"
#include "juicecore/juicecom.h"

namespace Juice {

JobManager *(*JobManager::Instance)() = JobManager::InstanceFunction;

/**
  \brief Returns the job manager, constructing it on first use.
*/
// 0x83701068
JobManager *JobManager::InstanceFunction()
{
    static JobManager jobManagerInstance;

    return &jobManagerInstance;
}

/**
  \brief Starts with the job monitor on, no jobs and the default update interval.
*/
// 0x837010D8
JobManager::JobManager()
    : mJobMonitorEnabled(true),
      mNumJobs(0),
      mJobMonitorIntervalCurrent(0),
      mJobMonitorIntervalStart(0),
      mJobMonitorUpdateInterval(mkDefaultJobMonitorUpdateInterval)
{
}

/**
  \brief Ignores the message: there is nothing to monitor on this platform.
  \param message  A Command of the job manager block.
*/
// 0x83701150
void JobManager::ProcessMessage(const int message)
{
}

/**
  \brief Takes the communicator and tells the server the manager is there (JOBMANAGER_INIT).
  \param communicator  The Juice communicator.
*/
// 0x83701160
void JobManager::Initialize(cJuiceCom *communicator)
{
    Processor::Initialize(communicator);
    mCom = communicator;
    mCom->NewMsg(JOBMANAGER_INIT);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Turns the job monitor off.
*/
// 0x837011C8
void JobManager::Disable()
{
    mJobMonitorEnabled = false;
}

/**
  \brief Does nothing: there are no jobs to update on this platform.
*/
// 0x837011E0
void JobManager::Update()
{
}

/**
  \brief Returns whether the job monitor is on.
  \return  true until Disable is called.
*/
// 0x837011E8
bool JobManager::JobManagerEnabled()
{
    return mJobMonitorEnabled;
}

} // namespace Juice
