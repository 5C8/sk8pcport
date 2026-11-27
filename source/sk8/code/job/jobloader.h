// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cJobCodeHandle: the code of a job, either a function linked into the game or a job DLL loaded from disk.

#ifndef JOB_JOBLOADER_H
#define JOB_JOBLOADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "job_manager/entry_point.h"
#include "job/jobfileextensions.h"
struct HINSTANCE__;   // windef.h: the module handle LoadLibrary returns (HMODULE)

namespace Sk8 {
namespace Job {

/// The code of one job: the EA::Jobs::EntryPoint the scheduler runs, set either from a function linked
/// into the game or from a job DLL loaded from disk (its export with ordinal 1); the DLL is freed on unload.
class cJobCodeHandle
{
    EA::Jobs::EntryPoint EntryPoint;
    unsigned int Size;
    HINSTANCE__ *DllObject;

public:
    cJobCodeHandle(void (*codeptr)(unsigned int, unsigned int, unsigned int, unsigned int), const char *jobName);

    cJobCodeHandle(const char *fileName, const char *jobName);

    cJobCodeHandle();

    virtual ~cJobCodeHandle();

    // 0x82A89E40
    bool IsLoaded()
    {
        return !EntryPoint.IsNull();
    }

    void LoadJobCode(const char *fileName, const char *jobName);

    void UnloadJobCode();

    // 0x8283DD10
    const EA::Jobs::EntryPoint &GetJobEntryPoint() const
    {
        return EntryPoint;
    }

    unsigned int GetJobSize();
};

} // namespace Job
} // namespace Sk8

#endif // JOB_JOBLOADER_H
