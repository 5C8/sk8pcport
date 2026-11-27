// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::ITask: a task a scheduler (IScheduler) runs.

#ifndef INTERFACES_ITASK_H
#define INTERFACES_ITASK_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {

class IScheduler;

/// A task of an IScheduler (MusicTask): OnTask runs it with the time step, its scheduler and an ID.
class ITask
{
public:
    virtual void OnTask(const float, IScheduler *, unsigned int) = 0;

    // 0x828B80B0
    virtual ~ITask()
    {
    }

    virtual const char *GetTaskName() const = 0;
};

} // namespace Sk8

#endif // INTERFACES_ITASK_H
