// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobPriority: the order in which queued jobs run.
///
/// The library shipped without debug info; the PDB file lists of the game units name this header,
/// and the enumerators are the PDB's (the generator had put the enum in entry_point.h).

#ifndef JOB_MANAGER_JOB_PRIORITY_H
#define JOB_MANAGER_JOB_PRIORITY_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Jobs {

/// Job priority; lower values run first.
enum JobPriority
{
    JOB_PRIORITY_LOW = 255,
    JOB_PRIORITY_MEDIUM = 128,
    JOB_PRIORITY_HIGH = 0,
    JOB_PRIORITY_DEFAULT = 128,
    JOB_PRIORITY_NUM_BITS = 8,
};

} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_JOB_PRIORITY_H
