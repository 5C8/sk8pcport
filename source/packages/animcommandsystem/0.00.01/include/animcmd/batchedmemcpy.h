// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The batched memory copy job: a list of copy records run one after the other.

#ifndef ANIMCMD_BATCHEDMEMCPY_H
#define ANIMCMD_BATCHEDMEMCPY_H

#if defined _MSC_VER
    #pragma once
#endif

/// One copy of a batched memory copy job: bytes from source to destination (skipped when either
/// pointer or the size is 0). flags picks the copy: bit 0 memcpy, bit 1 XMemCpyStreaming_WriteCombined,
/// neither XMemCpy.
struct MemCopyJobRecord
{
    const void *source;
    void *destination;
    unsigned int bytes;
    unsigned int flags;

    MemCopyJobRecord(void *, const void *, unsigned int, unsigned int);

    MemCopyJobRecord();
};

void BatchedMemCopyJob(MemCopyJobRecord *records, unsigned int numrecords);

void BatchedMemCopyJob_EntryPoint(unsigned int records_addr, unsigned int numrecords, unsigned int unused1, unsigned int unused2);

#endif // ANIMCMD_BATCHEDMEMCPY_H
