// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The job allocator: the ICoreAllocator Job Manager and Job Util take their objects' memory from.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (gAllocator's
/// unnamed namespace is the map's ?A0x... scope); the #line directive keeps the asserts on the
/// binary's lines 19 and 26 (Skate 2's 2.05.02 line table agrees).

#include "job_manager/allocator.h"
#include "eaassert/eaassert.h"

namespace EA {
namespace Jobs {

namespace {
    // 0x8459D2BC
    EA::Allocator::ICoreAllocator *gAllocator = NULL; // Set once by SetAllocator.
}

#line 13
/**
  \brief The allocator installed with SetAllocator (asserts that there is one).
*/
// 0x8311DF70
EA::Allocator::ICoreAllocator &GetAllocator()
{
    EA_ASSERT(gAllocator != 0);
    return *gAllocator;
}

#line 20
/**
  \brief Installs the job allocator (once).
*/
// 0x8311DFE8
void SetAllocator(EA::Allocator::ICoreAllocator &allocator)
{
    EA_ASSERT(gAllocator == 0);
    gAllocator = &allocator;
}

} // namespace Jobs
} // namespace EA
