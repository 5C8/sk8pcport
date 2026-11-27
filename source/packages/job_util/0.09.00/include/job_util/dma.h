// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DMA header of job_util (0.09.00\include\job_util).
///
/// Recreated (files1): the PDB names it in the file lists of 1 module
/// (BB_runtime.rwcodec.cpp.89RV0Z6evIXxygKi9Ft8uQ==.obj), but no function or line record of the binary comes
/// from it, so no code from it survives. Its declarations and includes are unknown (the PDB keeps no type
/// source lines). A newer version is in the references: Extra AE
/// Stuff\Code\fifa\systems\extern\job_util\3.05.00\include\job_util\dma.h. The DmaLimits enum below is a type
/// the PDB has without a source line.

#ifndef JOB_UTIL_DMA_H
#define JOB_UTIL_DMA_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {

namespace Jobs {
namespace Detail {

/// Limits of one Jobs library DMA transfer: at most 16 KB in multiples of 16 bytes, 16 byte alignment, tags up to 15 and
/// a 256 KB SPU local store.
enum DmaLimits
{
    DMA_LIMITS_SINGLE_TRANSFER_MAX_SIZE = 16384,
    DMA_LIMITS_SINGLE_TRANSFER_MULTIPLE_OF = 16,
    DMA_LIMITS_MAX_TYPED_TRANSFER_SIZE = 16,
    DMA_LIMITS_MAX_TAG_VALUE = 15,
    DMA_LIMITS_SPU_LOCAL_STORE_SIZE = 262144,
    DMA_LIMITS_ALIGNMENT = 16,
};

} // namespace Detail
} // namespace Jobs

} // namespace EA

#endif // JOB_UTIL_DMA_H
