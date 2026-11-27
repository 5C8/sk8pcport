// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The animation command system's fetch engine: queues fetch commands (the game's IFetchFrame
/// writes the fetched records into an extract buffer) into jobs that turn them into SQTs.

#ifndef SOURCE_CMDLIB_CMN_FETCHENGINE_FETCHENGINE_H
#define SOURCE_CMDLIB_CMN_FETCHENGINE_FETCHENGINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "source/CmdLib/cmn/jobPool.h"

namespace AnimCmdSys {

class AnimCommandSystemImpl;
class Command;
class IFetchFrame;
class IJobScheduler;
class Skeleton;

/// The job parameter that gives a fetch job its number of records, and the data size the job is
/// given (its data is the job's records in the extract buffer).
enum
{
    kFetchJobRecordCountParam = 3,
    kFetchJobDataSize = 16
};

/// The engine that runs the fetch commands: each fetch writes its records into the extract
/// buffer (mExtractRecordSize bytes each, at most mMaxBytesPerFetch per fetch); the records of
/// one job (at most mMaxBytesPerJob bytes, from mCurrJobExtractOffset) go to a job of the mGetSQTs
/// pool. Constructor, EnQueueCmd, SyncJobs and ReInitJobs are in fetchEngine.cpp.
class FetchEngine : public Engine
{
    IJobScheduler *mJobScheduler;
    JobPool *mGetSQTs;
    IFetchFrame *mFetchSys;
    bool mFetchblendmode;
    xcore::XVectorPtr<unsigned char> mExtractBuffer;
    unsigned int mCurrJobExtractOffset;
    unsigned int mCurrFetchExtractOffset;
    unsigned int mCurrFetchRecordCount;
    unsigned int mMaxExtracts;
    unsigned int mMaxBytesPerFetch;
    unsigned int mMaxBytesPerJob;
    unsigned int mExtractRecordSize;
    unsigned int mExtractBufferSize;

public:
    ACS_CLASS_ALLOCATOR("AnimCmdSys::FetchEngine")

    FetchEngine(AnimCommandSystemImpl *impl, IFetchFrame *fetchSys, bool fetchblendmode, IJobScheduler *JobScheduler, unsigned int MaxFetchOps);
    ~FetchEngine();
    void *EnQueueCmd(Command *__restrict cmd, Skeleton *skel, Data *dataBuff, void *extraOutput, void **depJobHandles, unsigned int numDep);
    void SyncJobs();
    void ReInitJobs();
    const unsigned int GetMaxNumJobs();
    const unsigned int GetMaxNumExtracts() { return mMaxExtracts; }
    const unsigned int GetCurrNumExtracts() { return mCurrFetchExtractOffset / mExtractRecordSize; }

    /**
      \brief Schedules the job of the records fetched since the last job (if any) and starts the
             next job's records at the next 128-byte boundary of the extract buffer.
    */
    void Flush()
    {
        if (mGetSQTs != NULL && mCurrFetchRecordCount > 0)
        {
            mGetSQTs->SetCurrJobData(&mExtractBuffer[mCurrJobExtractOffset]);
            mGetSQTs->SetParam(kFetchJobRecordCountParam, mCurrFetchRecordCount);
            mGetSQTs->SetDataSize(kFetchJobDataSize);
            mGetSQTs->Flush();
        }

        mCurrFetchRecordCount = 0;
        mCurrJobExtractOffset = (mCurrFetchExtractOffset + 127) & ~127u;
        mCurrFetchExtractOffset = mCurrJobExtractOffset;
    }
};

} // namespace AnimCmdSys

#endif // SOURCE_CMDLIB_CMN_FETCHENGINE_FETCHENGINE_H
