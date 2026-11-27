// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobMetrics: the profiling record of one job run.
///
/// The library shipped without debug info, so this header was rebuilt from the PDB type and the
/// binary. The class was in entry_point.h in the generated tree; the PDB file lists name this header.
/// Its default constructor (0x83121440, map f i) is compiler-generated: it only default-constructs
/// entryPoint.

#ifndef JOB_MANAGER_PROFILING_H
#define JOB_MANAGER_PROFILING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "entry_point.h"

namespace EA {
namespace Jobs {

/// Profiling record of one job run (timestamps, thread, entry point), passed to the profiling callback.
class JobMetrics
{
public:
    unsigned __int64 ticksAtSubmission;
    unsigned __int64 ticksAtBegin;
    unsigned __int64 ticksAtEnd;
    unsigned __int64 threadId;
    EntryPoint entryPoint;
};

} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_PROFILING_H
