// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The animation command system's SQT engine: queues SQT commands into blend jobs (ACSsqtBlend_job).

#ifndef SOURCE_CMDLIB_CMN_SQTENGINE_SQTENGINE_H
#define SOURCE_CMDLIB_CMN_SQTENGINE_SQTENGINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "source/CmdLib/cmn/SQTEngine/sqtcommon.h"
#include "source/CmdLib/cmn/DataBuf.h"

namespace AnimCmdSys {

class AnimCommandSystemImpl;
class Command;
class IJobScheduler;
class JobPool;
class Skeleton;

/// The engine that runs the commands on SQT poses (blends and the other SQT operations):
/// EnQueueCmd adds a command's op to the current job of its job pool (sqtBlendSQTs::SQTJobData,
/// SQTOpData), Flush schedules the jobs and SyncJobs waits for them.
class SQTProcessEngine : public Engine
{
    IJobScheduler *mJobScheduler;
    JobPool *mBlend;
    SQTDataInternal *mNBlendSQTPtrs[5];
    sqtBlendSQTs::SQTJobData *mpSQTJobData;
    unsigned int mMaxJobs;
    unsigned int mMaxOps;
    sqtBlendSQTs::SQTOpData *mpSQTCmdData;
    unsigned short mCurrSQTJobCmdOffset;
    unsigned short mCurrSQTCmdOffset;

public:
    ACS_CLASS_ALLOCATOR("AnimCmdSys::SQTEngine")

    SQTProcessEngine(AnimCommandSystemImpl *impl, IJobScheduler *JobScheduler, unsigned int MaxSQTOps);

    ~SQTProcessEngine();

    void *EnQueueCmd(Command *__restrict cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep);

    void Flush();

    void SyncJobs();

    void ReInitJobs();

    const unsigned int GetMaxNumJobs();
};

void ACSsqtBlend_job(unsigned int spuID, void *data, unsigned int dataSize, unsigned int extraparams);

} // namespace AnimCmdSys

#endif // SOURCE_CMDLIB_CMN_SQTENGINE_SQTENGINE_H
