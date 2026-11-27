// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The animation command system's set data engine: queues set data commands into jobs (ACSsetData_job).

#ifndef SOURCE_CMDLIB_CMN_SETDATAENGINE_SETDATAENGINE_H
#define SOURCE_CMDLIB_CMN_SETDATAENGINE_SETDATAENGINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "source/CmdLib/cmn/SetDataEngine/setdatacommon.h"
#include "source/CmdLib/cmn/DataBuf.h"

namespace AnimCmdSys {

class AnimCommandSystemImpl;
class Command;
class IJobScheduler;
class JobPool;
class Skeleton;

/// The engine that runs the data commands (extract data, set data, reuse buffer): EnQueueCmd adds
/// a command's op to the current job of its job pool (setData::SetJobData, SetOpData), Flush
/// schedules the jobs and SyncJobs waits for them.
class SetDataEngine : public Engine
{
    IJobScheduler *mJobScheduler;
    JobPool *mSets;
    setData::SetJobData *mpSetJobData;
    unsigned int mMaxJobs;
    unsigned int mMaxOps;
    setData::SetOpData *mpSetCmdData;
    unsigned short mCurrSetJobCmdOffset;
    unsigned short mCurrSetCmdOffset;

public:
    ACS_CLASS_ALLOCATOR("AnimCmdSys::SetDataEngine")

    SetDataEngine(AnimCommandSystemImpl *impl, IJobScheduler *JobScheduler, unsigned int MaxOps);

    ~SetDataEngine();

    void *EnQueueCmd(Command *__restrict cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep);

    void Flush();

    void SyncJobs();

    void ReInitJobs();
};

void ACSsetData_job(unsigned int spuID, void *data, unsigned int dataSize, unsigned int extraparams);

} // namespace AnimCmdSys

#endif // SOURCE_CMDLIB_CMN_SETDATAENGINE_SETDATAENGINE_H
