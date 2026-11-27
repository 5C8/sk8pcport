// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobAffinity: the hardware threads a job may run on.
///
/// The library shipped without debug info; the PDB file lists of the game units name this header,
/// and the enumerators are the PDB's (the generator had put the enum in entry_point.h).

#ifndef JOB_MANAGER_JOB_AFFINITY_H
#define JOB_MANAGER_JOB_AFFINITY_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Jobs {

/// Bit mask of the hardware threads a job may run on.
enum JobAffinity
{
    JOB_AFFINITY_NONE = 0,
    JOB_AFFINITY_0 = 1,
    JOB_AFFINITY_1 = 2,
    JOB_AFFINITY_2 = 4,
    JOB_AFFINITY_3 = 8,
    JOB_AFFINITY_4 = 16,
    JOB_AFFINITY_5 = 32,
    JOB_AFFINITY_ANY = 63,
    JOB_AFFINITY_COUNT = 6,
    JOB_AFFINITY_NUM_BITS = 6,
};

} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_JOB_AFFINITY_H
