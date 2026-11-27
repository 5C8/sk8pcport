// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobEnvironment: where a job's code runs.
///
/// The library shipped without debug info; the PDB file lists of the game units name this header,
/// and the enumerators are the PDB's (the generator had put the enum in entry_point.h).

#ifndef JOB_MANAGER_JOB_ENVIRONMENT_H
#define JOB_MANAGER_JOB_ENVIRONMENT_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Jobs {

/// Where a job's code runs (on Xenon only locally, on the CPU's hardware threads).
enum JobEnvironment
{
    JOB_ENVIRONMENT_LOCAL = 0,
    JOB_ENVIRONMENT_NUM = 1,
    JOB_ENVIRONMENT_DEFAULT = 0,
};

} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_JOB_ENVIRONMENT_H
