// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The allocator Job Manager and Job Util take their objects' memory from (EA::Jobs::SetAllocator,
/// EA::Jobs::GetAllocator; defined in job_manager's allocator.cpp, 0x8311DFE8 / 0x8311DF70).
///
/// Not written by the generator (no function has a PDB line here); the PDB module file lists name it:
/// every unit that includes job_manager/job.h, and job_util's batch.obj and batch_desc.obj, whose
/// only other allocator header is coreallocator/icoreallocator_interface.h (no <new>, no
/// entry_point.h: units such as rwbigfile and xcore_lib include entry_point.h without this file).

#ifndef JOB_MANAGER_ALLOCATOR_H
#define JOB_MANAGER_ALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "coreallocator/icoreallocator_interface.h"

namespace EA {
namespace Jobs {

/**
  \brief Installs the allocator Job Manager and Job Util allocate from (once, before any job object).
  \param allocator  The allocator to use.
*/
void SetAllocator(EA::Allocator::ICoreAllocator &allocator);

/**
  \brief The allocator installed with SetAllocator (asserts that there is one).
  \return      The job allocator.
*/
EA::Allocator::ICoreAllocator &GetAllocator();

} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_ALLOCATOR_H
