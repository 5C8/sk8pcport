// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The animation command system manager, and the job scheduler that runs the command systems' jobs
/// on the game's job manager.

#include "animcsmanager.h"

#include "databasemanager.h"
#include "anim/animcmd/animsys.h"
#include "anim/shared/animformats.h"
#include "animcmd/animcommandsystem.h"
#include "job/jobloader.h"
#include "job/jobmanager.h"
#include "job_manager/job_scheduler.h"

#include <string.h>
#include <utility>

namespace Anim {
namespace AnimCmd {

typedef SingletonHolder<Sk8::Job::cJobManager, DynamicMemorySingletonTypeTraits<Sk8::Job::cJobManager> > JobManagerHolder;

/**
  \brief Creates an empty job.
  \return The job (EA::Jobs::Job).
*/
// 0x8283DD90
void *AnimJobScheduler::CreateJob()
{
    EA::Jobs::Job *job = new EA::Jobs::Job;
#line 20
    XCORE_ASSERT(job != 0);
    job->SetData(NULL, 0);
    return job;
}

/**
  \brief Destroys a job made by CreateJob.
  \param job  The job.
*/
// 0x82845418
void AnimJobScheduler::DestroyJob(void *job)
{
#line 27
    XCORE_ASSERT(job != 0);
    delete static_cast<EA::Jobs::Job *>(job);
}

/**
  \brief Registers job code linked into the executable.
  \param codeptr  The job's entry function.
  \param jobName  The job's name.
  \return         The job code handle (Sk8::Job::cJobCodeHandle).
*/
// 0x8284B778
void *AnimJobScheduler::LoadJobCode(void *codeptr, const char *jobName)
{
    Sk8::Job::cJobCodeHandle *jobcode = JobManagerHolder::Get().LoadJobCode(reinterpret_cast<void (*)(unsigned int, unsigned int, unsigned int, unsigned int)>(codeptr), jobName);
#line 34
    XCORE_ASSERT(jobcode != 0);
    return jobcode;
}

/**
  \brief Loads job code from a file.
  \param fileName  The job code file.
  \return          The job code handle (Sk8::Job::cJobCodeHandle).
*/
// 0x8284B818
void *AnimJobScheduler::LoadJobCode(const char *fileName)
{
    Sk8::Job::cJobCodeHandle *jobcode = JobManagerHolder::Get().LoadJobCode(fileName);
#line 42
    XCORE_ASSERT(jobcode != 0);
    return jobcode;
}

/**
  \brief Releases job code loaded with LoadJobCode.
  \param jobCodeHandle  The job code handle.
*/
// 0x8284B8D0
void AnimJobScheduler::UnLoadJobCode(void *jobCodeHandle)
{
#line 49
    XCORE_ASSERT(jobCodeHandle != 0);
    JobManagerHolder::Get().UnLoadJobCode(static_cast<Sk8::Job::cJobCodeHandle *>(jobCodeHandle));
}

/**
  \brief Hands a job without dependencies to the job scheduler.
  \param job  The job.
  \return     true.
*/
// 0x8284B980
bool AnimJobScheduler::ScheduleJobWithNoDep(void *job)
{
#line 56
    XCORE_ASSERT(job != 0);
    JobManagerHolder::Get().GetJobScheduler().AddJobs(static_cast<EA::Jobs::Job *>(job), 1);
    return true;
}

/**
  \brief Hands a job and the jobs it depends on to the job scheduler.
  \param job  The root job of the tree.
  \return     true.
*/
// 0x8284BA50
bool AnimJobScheduler::ScheduleTree(void *job)
{
#line 64
    XCORE_ASSERT(job != 0);
    JobManagerHolder::Get().GetJobScheduler().AddTree(*static_cast<EA::Jobs::Job *>(job));
    return true;
}

/**
  \brief Waits for a job, running jobs of the category's hardware thread meanwhile.
  \param job       The job.
  \param category  JOB_CATEGORY_0 or JOB_CATEGORY_2 (other categories do not wait).
*/
// 0x8284BB18
void AnimJobScheduler::WaitForJob(void *job, AnimCmdSys::ACSJobCategory category)
{
#line 72
    XCORE_ASSERT(job != 0);
    EA::Jobs::Job *waitJob = static_cast<EA::Jobs::Job *>(job);

    switch (category)
    {
        case AnimCmdSys::JOB_CATEGORY_0:
            while (!waitJob->IsDone())
                JobManagerHolder::Get().GetJobScheduler().JoinLocalQueueForOneJob(EA::Jobs::JOB_AFFINITY_0);
            break;

        case AnimCmdSys::JOB_CATEGORY_2:
            while (!waitJob->IsDone())
                JobManagerHolder::Get().GetJobScheduler().JoinLocalQueueForOneJob(EA::Jobs::JOB_AFFINITY_2);
            break;
    }
}

/**
  \brief Makes a job wait for the end of another.
  \param job     The job that waits.
  \param depjob  The job it waits for.
*/
// 0x8283DEE0
void AnimJobScheduler::SetDepForJob(void *job, void *depjob)
{
#line 110
    XCORE_ASSERT(job != 0);
    static_cast<EA::Jobs::Job *>(job)->DependsOn(static_cast<EA::Jobs::Job *>(depjob), EA::Jobs::Event::EVENT_WHEN_JOB_END);
}

/**
  \brief Sets a job's data block.
  \param job       The job.
  \param dataptr   The data.
  \param datasize  Its size in bytes.
*/
// 0x8283DF60
void AnimJobScheduler::SetDataForJob(void *job, void *dataptr, unsigned int datasize)
{
#line 116
    XCORE_ASSERT(job != 0);
    static_cast<EA::Jobs::Job *>(job)->SetData(dataptr, datasize);
}

/**
  \brief Sets the hardware thread a job runs on: thread 0 for JOB_CATEGORY_0, thread 2 otherwise.
  \param job       The job.
  \param affinity  The job category.
*/
// 0x8283DFC8
void AnimJobScheduler::SetCategoryForJob(void *job, AnimCmdSys::ACSJobCategory affinity)
{
#line 123
    XCORE_ASSERT(job != 0);
    // The binary also compares affinity with JOB_CATEGORY_2 but passes JOB_AFFINITY_2 either way
    // (a dead compare no form tried here reproduces).
    static_cast<EA::Jobs::Job *>(job)->SetAffinity(affinity == AnimCmdSys::JOB_CATEGORY_0 ? EA::Jobs::JOB_AFFINITY_0 : EA::Jobs::JOB_AFFINITY_2);
}

/**
  \brief Sets one of a job's parameters.
  \param job    The job.
  \param idx    The parameter index.
  \param param  The value.
*/
// 0x828454B8
void AnimJobScheduler::SetParamForJob(void *job, unsigned int idx, unsigned int param)
{
#line 146
    XCORE_ASSERT(job != 0);
    static_cast<EA::Jobs::Job *>(job)->SetParam(idx, param);
}

/**
  \brief Sets the code a job runs.
  \param job      The job.
  \param codeptr  The job code handle (from LoadJobCode).
*/
// 0x8283E060
void AnimJobScheduler::SetCodeForJob(void *job, void *codeptr)
{
#line 152
    XCORE_ASSERT(job != 0);
    static_cast<EA::Jobs::Job *>(job)->SetEntryPoint(static_cast<Sk8::Job::cJobCodeHandle *>(codeptr)->GetJobEntryPoint());
}

/**
  \brief Resets a job so it can be built and scheduled again.
  \param job  The job.
*/
// 0x8283E0F8
void AnimJobScheduler::ClearJob(void *job)
{
#line 170
    XCORE_ASSERT(job != 0);
    static_cast<EA::Jobs::Job *>(job)->Clear();
}

/**
  \brief Creates an animation command system for a skeleton, with its fetch system, and lists it
         under (acsName, index). The first one also creates the job scheduler.
  \param dbm                The database manager the fetch system reads clips from.
  \param acsName            The command system's name.
  \param skel               The skeleton.
  \param fSys               Receives the new fetch system.
  \param numChars           The number of animated characters.
  \param params             The command system's sizes and modes.
  \param truncationOffset   The fetch system's time truncation offset.
  \param hasTrajectoryNode  Whether the skeleton has a trajectory bone.
  \param index              The index under the name.
  \return                   The command system.
*/
// 0x8287EA68
AnimCmdSys::AnimCommandSystem *AnimCommandSystemManager::NewACS(Anim::DataBaseManager &dbm, const Util::FastString<36> &acsName, const Anim::HierarchyData *skel, FetchSys *&fSys, unsigned int numChars, AnimCmdSys::ACSParams params, float truncationOffset, bool hasTrajectoryNode, int index)
{
    AnimCmdSys::Skeleton ACSskel(skel->mNbBones, 0, skel->mParents);

    if (mList.size() == 0)
        mAnimJS = new (kMemCategory_Anim, "AnimJobScheduler", EA::Allocator::MEM_PERM) AnimJobScheduler;

    fSys = new (kMemCategory_Anim, "FetchSys", EA::Allocator::MEM_PERM) FetchSys(dbm, skel, numChars, params.MaxFetchCommandsPerAnimEntity, truncationOffset, hasTrajectoryNode);

    AnimCmdSys::AnimCommandSystem *acs = new (kMemCategory_Anim, "AnimCommandSystem", EA::Allocator::MEM_PERM) AnimCmdSys::AnimCommandSystem(&ACSskel, numChars, fSys, mAnimJS, params);
    fSys->SetFetchTimeCmdError(acs->QueryFetchTimeError());

    mList[List::key_type(acsName, index)] = List::mapped_type(eastl::make_pair(acs, fSys), skel);
    return acs;
}

/**
  \brief Finds a command system.
  \param name   The command system's name.
  \param index  The index under the name.
  \return       The command system, or NULL.
*/
// 0x8286BFC0
AnimCmdSys::AnimCommandSystem *AnimCommandSystemManager::GetACS(const Util::FastString<36> &name, int index)
{
    ListIterator it = mList.find(List::key_type(name, index));
    if (it != mList.end())
        return it->second.first.first;
    return NULL;
}

/**
  \brief Finds a command system's fetch system.
  \param f      Receives the fetch system.
  \param name   The command system's name.
  \param index  The index under the name.
  \return       true if the command system exists.
*/
// 0x8286C0A8
bool AnimCommandSystemManager::GetFetchSys(FetchSys **f, const Util::FastString<36> &name, int index)
{
    ListIterator it = mList.find(List::key_type(name, index));
    if (it != mList.end())
    {
        *f = it->second.first.second;
        return true;
    }
    return false;
}

/**
  \brief Deletes the command system listed as (name, 0) with its fetch system. When there is none
         and the list is empty, deletes the job scheduler (which is not reset to NULL).
  \param name  The command system's name.
  \return      true if it was found.
*/
// 0x8287E580
bool AnimCommandSystemManager::DeleteACS(const Util::FastString<36> &name)
{
    ListIterator it = mList.find(List::key_type(name, 0));
    if (it != mList.end())
    {
        delete it->second.first.second;
        delete it->second.first.first;
        mList.erase(List::key_type(name, 0));
        return true;
    }

    if (mList.size() == 0)
        delete mAnimJS;
    return false;
}

/**
  \brief Deletes a command system with its fetch system.
  \param acs  The command system.
  \return     true if it was listed (an empty list gives false).
*/
// 0x82878A60
bool AnimCommandSystemManager::DeleteACS(AnimCmdSys::AnimCommandSystem *acs)
{
    // The iterator never advances (as in the binary): unless acs is the first entry, this loops
    // forever.
    for (ListIterator it = mList.begin(); it != mList.end(); )
    {
        if (it->second.first.first == acs)
        {
            delete it->second.first.second;
            delete acs;
            mList.erase(it);
            return true;
        }
    }

    return false;
}

/**
  \brief Deletes every command system with its fetch system.
*/
// 0x82878B10
void AnimCommandSystemManager::DeleteAll()
{
    while (mList.size() != 0)
    {
        ListIterator it = mList.begin();
        delete it->second.first.second;
        AnimCmdSys::AnimCommandSystem *acs = it->second.first.first;
        mList.erase(it);
        delete acs;
    }
}

} // namespace AnimCmd
} // namespace Anim
