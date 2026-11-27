// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PriorityQueueEntry: one 64-bit slot of the local backend's job priority queue.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (layout from the
/// code and Skate It's job_manager 2.02.00 type, names from Skate 2's 2.05.02; that version has a
/// 3-bit status and more members). The asserts sit on the binary's lines 46 and 98.

#ifndef JOB_MANAGER_DETAIL_PRIORITY_QUEUE_ENTRY_H
#define JOB_MANAGER_DETAIL_PRIORITY_QUEUE_ENTRY_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "eaassert/eaassert.h"
#include "job_manager/allocator.h"

namespace EA {
namespace Jobs {
namespace Detail {

/// A queue slot: status, affinity (stored complemented), priority and submission id packed into one
/// 64-bit value, so a slot is claimed or handed on with a single 64-bit compare-and-swap.
class PriorityQueueEntry
{
public:
    enum Status { READY_TO_RUN = 0, RUNNING = 1, AWAITING_NOTIFICATION = 2, DONE = 3 };

    static const unsigned __int64 NOT_IN_QUEUE;         // The value of a free slot.
    static const unsigned __int64 SUBMISSION_ID_MASK;   // The submission id bits of mValue.

    // The queue is an array from the job allocator, aligned to a cache line.
    // 0x8311EAD8
    static void *operator new[](unsigned int size) { return GetAllocator().Alloc(size, "EA::Jobs::PriorityQueueEntry", EA::Allocator::MEM_TEMP, 128, 0); }
    // 0x8311EB30
    static void operator delete[](void *ptr) { if (ptr != NULL) GetAllocator().Free(ptr, 0); }

    PriorityQueueEntry() { mValue = NOT_IN_QUEUE; }                         // 0x8311EB80
    PriorityQueueEntry(unsigned __int64 value) { mValue = value; }          // 0x8311EB90
    PriorityQueueEntry(Status status, unsigned char priority, unsigned __int64 submissionId, unsigned char affinity)
        { mValue = submissionId & SUBMISSION_ID_MASK; mPriority = priority; mAffinity = ~affinity; mStatus = status; } // 0x8311EB98
    void MakeAvailableToAllThreads() // 0x83122C80: frees the slot of a finished job.
        { EA_ASSERT(IsDone()); mValue = NOT_IN_QUEUE; }

    // Status tests. A free slot (NOT_IN_QUEUE) has every bit set, so its status reads DONE: IsDone
    // tests NotInQueue first.
    bool IsDone() const { return !NotInQueue() && (mStatus == DONE); }                       // 0x83120F58
    bool AwaitingNotification() const { return AWAITING_NOTIFICATION == mStatus; }           // 0x8311EBC0
    bool IsReadyToRun() const { return READY_TO_RUN == mStatus; }                            // 0x8311EBE0
    bool NotInQueue() const { return mValue == NOT_IN_QUEUE; }                               // 0x8311EBF8

    void SetAffinity(unsigned char affinity) { mAffinity = ~affinity; }                      // 0x8311EC18
    unsigned char GetAffinity() const { return (unsigned char)~mAffinity; }                  // 0x8311EC30
    unsigned __int64 GetSubmissionId() const { return mValue & SUBMISSION_ID_MASK; }         // 0x8311EC48

    void SetValue(unsigned __int64 value) { mValue = value; }                                // 0x8311EC58
    unsigned __int64 GetValue() const { return mValue; }                                     // 0x8311EC60

    // This entry's value with another status: the value a compare-and-swap installs to move the
    // job on.
    // 0x8311EC68
    unsigned __int64 GetReadyToRunValue() const
    {
        PriorityQueueEntry entry(mValue);
        entry.mStatus = READY_TO_RUN;
        return entry.mValue;
    }

    // 0x8311EC88
    unsigned __int64 GetRunningValue() const
    {
        PriorityQueueEntry entry(mValue);
        entry.mStatus = RUNNING;
        return entry.mValue;
    }

    // 0x8311ECA8
    unsigned __int64 GetDoneValue() const
    {
        PriorityQueueEntry entry(mValue);
        entry.mStatus = DONE;
        return entry.mValue;
    }

    /**
      \brief Gives the write that makes a job awaiting notification ready to run (a job's enabler).
      \param pqe       The job's queue slot.
      \param location  Receives the address to write: the high word of the slot.
      \param value     Receives the word to write there: the slot's high word with status READY_TO_RUN.
    */
    // 0x8311ECC8
    static void GetEnabler(const unsigned __int64 *pqe, unsigned int *&location, unsigned int &value)
    {
        PriorityQueueEntry actualPqe(*pqe);
        EA_ASSERT(actualPqe.AwaitingNotification());
        value = (unsigned int)(actualPqe.GetReadyToRunValue() >> 32);
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
        location = (unsigned int *)pqe + 1;     // the high word is the second one on a little-endian host
#else
        location = (unsigned int *)pqe;
#endif
    }

private:
    union
    {
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
        // The same bits of mValue as on the console (status in bits 63..62, affinity 61..56, priority
        // 55..48, the submission id below): a little-endian host allocates bit-fields from the low bit
        // of the low word, so the fields are declared from the bottom up, in the high word.
        struct
        {
            unsigned int mMorePadding;
            unsigned int mPadding : 16;
            unsigned int mPriority : 8;
            unsigned int mAffinity : 6;     // Complemented.
            unsigned int mStatus : 2;
        };
#else
        struct
        {
            unsigned int mStatus : 2;
            unsigned int mAffinity : 6;     // Complemented.
            unsigned int mPriority : 8;
            unsigned int mPadding : 16;
            unsigned int mMorePadding;
        };
#endif
        unsigned __int64 mSubmissionId;     // In the bits of SUBMISSION_ID_MASK.
        unsigned __int64 mValue;
    };
};

// The constants have storage in the library (map: BB_runtime.job_manager.obj). The Xbox unity build
// had one definition; the PC build compiles job_manager's sources one by one, so the definitions are
// in job_scheduler.cpp (which header or source held them is UNPROVEN).

} // namespace Detail
} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_DETAIL_PRIORITY_QUEUE_ENTRY_H
