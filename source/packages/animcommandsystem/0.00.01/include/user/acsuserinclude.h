// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The animation command system's user interface types: ACSParams, IFetchFrame, IJobScheduler.

#ifndef USER_ACSUSERINCLUDE_H
#define USER_ACSUSERINCLUDE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "source/CmdLib/cmn/DataBuf.h"

#include <ppcintrinsics.h>

namespace AnimCmdSys {

/// The sizes the animation command system is set up with (per animated entity: the most and the
/// average number of each kind of command, the n-blends and the registered buffers) and its modes.
class ACSParams
{
public:
    unsigned int MaxTotalSQTCommandsPerAnimEntity;
    unsigned int MaxFetchCommandsPerAnimEntity;
    unsigned int MaxSetReplaceNonRegisteredSQTCommandsPerAnimEntity;
    unsigned int MaxSetNonRegisteredMatrixCommandsPerAnimEntity;
    unsigned int MaxTotalMatrixCommandsPerAnimEntity;
    float AverageTotalSQTCommandsPerAnimEntity;
    float AverageFetchCommandsPerAnimEntity;
    float AverageSetReplaceNonRegisteredSQTCommandsPerAnimEntity;
    float AverageSetNonRegisteredMatrixCommandsPerAnimEntity;
    float AverageTotalMatrixCommandsPerAnimEntity;
    unsigned int MaxNBlendCommandsPerAnimEntity;
    unsigned int MaxRegisteredSQTBuffers;
    unsigned int MaxRegisteredMatrixBuffers;
    ACSMode mode;
    ACSFetchMode fetchmode;
    ACSJobCategory category;

    // Defaults: the averages are half the maxima (SetSQTMatrixDefaultAverages).
    ACSParams()
        : MaxTotalSQTCommandsPerAnimEntity(15),
          MaxFetchCommandsPerAnimEntity(8),
          MaxSetReplaceNonRegisteredSQTCommandsPerAnimEntity(2),
          MaxSetNonRegisteredMatrixCommandsPerAnimEntity(0),
          MaxTotalMatrixCommandsPerAnimEntity(1),
          AverageTotalSQTCommandsPerAnimEntity(7.5f),
          AverageFetchCommandsPerAnimEntity(4.0f),
          AverageSetReplaceNonRegisteredSQTCommandsPerAnimEntity(1.0f),
          AverageSetNonRegisteredMatrixCommandsPerAnimEntity(0.0f),
          AverageTotalMatrixCommandsPerAnimEntity(0.5f),
          MaxNBlendCommandsPerAnimEntity(0),
          MaxRegisteredSQTBuffers(0),
          MaxRegisteredMatrixBuffers(0),
          mode(IMMEDIATE),
          fetchmode(FETCHBLEND),
          category(JOB_CATEGORY_2)
    {
    }

    ~ACSParams()
    {
    }

    void SetSQTMatrixMaximums(unsigned int MaxFetchCmds, unsigned int MaxSetReplaceSQTCmds, unsigned int MaxTotalSQTCmds, unsigned int MaxSetMatrixCmds, unsigned int MaxTotalMatrixCmds)
    {
        MaxFetchCommandsPerAnimEntity = MaxFetchCmds;
        MaxSetReplaceNonRegisteredSQTCommandsPerAnimEntity = MaxSetReplaceSQTCmds;
        MaxTotalSQTCommandsPerAnimEntity = MaxTotalSQTCmds;
        MaxSetNonRegisteredMatrixCommandsPerAnimEntity = MaxSetMatrixCmds;
        MaxTotalMatrixCommandsPerAnimEntity = MaxTotalMatrixCmds;
    }

    void SetSQTMatrixAverages(float AveFetchCmds, float AveSetReplaceSQTCmds, float AveTotalSQTCmds, float AveSetMatrixCmds, float AveTotalMatrixCmds)
    {
        AverageFetchCommandsPerAnimEntity = AveFetchCmds;
        AverageSetReplaceNonRegisteredSQTCommandsPerAnimEntity = AveSetReplaceSQTCmds;
        AverageTotalSQTCommandsPerAnimEntity = AveTotalSQTCmds;
        AverageSetNonRegisteredMatrixCommandsPerAnimEntity = AveSetMatrixCmds;
        AverageTotalMatrixCommandsPerAnimEntity = AveTotalMatrixCmds;
    }

    // Sets each average to half its maximum.
    void SetSQTMatrixDefaultAverages()
    {
        AverageTotalSQTCommandsPerAnimEntity = MaxTotalSQTCommandsPerAnimEntity * 0.5f;
        AverageFetchCommandsPerAnimEntity = MaxFetchCommandsPerAnimEntity * 0.5f;
        AverageSetReplaceNonRegisteredSQTCommandsPerAnimEntity = MaxSetReplaceNonRegisteredSQTCommandsPerAnimEntity * 0.5f;
        AverageSetNonRegisteredMatrixCommandsPerAnimEntity = MaxSetNonRegisteredMatrixCommandsPerAnimEntity * 0.5f;
        AverageTotalMatrixCommandsPerAnimEntity = MaxTotalMatrixCommandsPerAnimEntity * 0.5f;
    }
};

/// What the system fetches animation data through (implemented by the game): it fills the
/// SQT buffers of fetch commands from the animation sources.
class IFetchFrame
{
public:
    virtual ~IFetchFrame()
    {
    }

    virtual void InitFetchSysForACS(unsigned int &, unsigned int &, unsigned int &, unsigned int &, void *&, bool) = 0;

    virtual unsigned int FillExtractBuffers(bool, const unsigned int, float, float, unsigned int, bool, xcore::XVectorPtr<SQTExt>, unsigned int, unsigned int) = 0;

    virtual void ExecuteBatchedFetch(unsigned int, unsigned int) = 0;

    virtual void GetSQTsForPose(const unsigned int, xcore::XVectorPtr<SQTExt>) = 0;

    virtual void GetSQTs(const unsigned int, float, float, unsigned int, bool, xcore::XVectorPtr<SQTExt>) = 0;
};

/// What the system runs its jobs through (implemented by the game): job creation, job code,
/// dependencies, data and parameters, scheduling and waiting by category.
class IJobScheduler
{
public:
    virtual ~IJobScheduler()
    {
    }

    virtual void *CreateJob() = 0;

    virtual void DestroyJob(void *) = 0;

    // Source order (the compiler puts the last-declared overload first in the vtable).
    virtual void *LoadJobCode(const char *) = 0;

    virtual void *LoadJobCode(void *, const char *) = 0;

    virtual void UnLoadJobCode(void *) = 0;

    virtual bool ScheduleJobWithNoDep(void *) = 0;

    virtual bool ScheduleTree(void *) = 0;

    virtual void WaitForJob(void *, ACSJobCategory) = 0;

    virtual void SetDepForJob(void *, void *) = 0;

    virtual void SetDataForJob(void *, void *, unsigned int) = 0;

    virtual void SetCodeForJob(void *, void *) = 0;

    virtual void SetParamForJob(void *, unsigned int, unsigned int) = 0;

    virtual void SetCategoryForJob(void *, ACSJobCategory) = 0;

    virtual void ClearJob(void *) = 0;
};

/**
  \brief Branch-free select (fsel): positiveReturn when test >= 0, otherwise negativeReturn.
*/
// 0x83786CE0
inline float AnimFsel(float test, float positiveReturn, float negativeReturn)
{
    return (float)__fsel(test, positiveReturn, negativeReturn);
}

} // namespace AnimCmdSys

#endif // USER_ACSUSERINCLUDE_H
