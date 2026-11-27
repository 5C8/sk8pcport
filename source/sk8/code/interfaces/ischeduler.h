// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::IScheduler: interface of the task scheduler.

#ifndef INTERFACES_ISCHEDULER_H
#define INTERFACES_ISCHEDULER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "interfaces/itask.h"
namespace Sk8 {

class ITask;

/// Interface of the task scheduler: ITask objects are added (optionally deleted when removed) with an update
/// rate, run by Update(dT) through ITask::OnTask and removed by their handle.
class IScheduler
{
public:
    /// Whether the scheduler deletes a task when it is removed.
    enum DeleteOnRemoveChoice
    {
        DO_NOT_DELETE_ON_REMOVE = 0,
        DELETE_ON_REMOVE = 1,
    };

    typedef unsigned int TaskHandle;
    typedef float Seconds;
    static const unsigned int MAX_TASK_HANDLE_VALUE = 0xFFFFFFFE;
    static const unsigned int INVALID_TASK_HANDLE_VALUE = 0;

    virtual void Update(float dT) = 0;

    virtual unsigned int AddTask(ITask *, IScheduler::DeleteOnRemoveChoice, float) = 0;

    virtual unsigned int AddTask(ITask *, IScheduler::DeleteOnRemoveChoice, float, float) = 0;

    virtual void RemoveTask(unsigned int handle) = 0;

    virtual void SetUpdateRate(unsigned int handle, float updateRate) = 0;

    virtual float GetSchedulerCurrentTime() const = 0;

    virtual void SetSchedulerCurrentTime(float time) = 0;

    virtual int GetMaxDeterministicTasksAbleToBeScheduled() const = 0;

    virtual int GetMaxNonDeterministicTasksAbleToBeScheduled() const = 0;

    virtual ~IScheduler();
};

} // namespace Sk8

#endif // INTERFACES_ISCHEDULER_H
