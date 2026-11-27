// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The job_manager bulk-build unit (BB_runtime.job_manager.obj): its sources compiled as one
/// translation unit.

// The library shipped without debug info, so the PDB lists no sources for this module; the map
// (sk8_na_f_na_f.map) puts every job_manager function (288 symbols) in job_manager:BB_runtime.job_manager.obj,
// so all twelve sources were one unit. Order: the address of each source's first function (the address
// comments in the sources), which is also EA's bulk-build order (alphabetical, subdirectories after).
// On the Xbox file statics were shared and the dynamic initializers ran in this order.
#include "packages/job_manager/2.00.04/source/job_manager/allocator.cpp"
#include "packages/job_manager/2.00.04/source/job_manager/entry_point.cpp"
#include "packages/job_manager/2.00.04/source/job_manager/event.cpp"
#include "packages/job_manager/2.00.04/source/job_manager/job.cpp"
#include "packages/job_manager/2.00.04/source/job_manager/job_instance_handle.cpp"
#include "packages/job_manager/2.00.04/source/job_manager/job_scheduler.cpp"
#include "packages/job_manager/2.00.04/source/job_manager/job_thread_handle.cpp"
#include "packages/job_manager/2.00.04/source/job_manager/wait_on.cpp"
#include "packages/job_manager/2.00.04/source/job_manager/detail/thread_event.cpp"
#include "packages/job_manager/2.00.04/source/job_manager/local_backend/local_backend.cpp"
#include "packages/job_manager/2.00.04/source/job_manager/local_backend/local_job_instance.cpp"
#include "packages/job_manager/2.00.04/source/job_manager/local_backend/local_job_thread.cpp"
