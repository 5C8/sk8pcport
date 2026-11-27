// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptValueVector: the deferred-release vector of Apt values (construction, push, release).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (the Apt 3.02.02
/// AptValueVector.cpp is the model; names of locals are reconstructions). The asserts sit on the
/// lines the binary passes.
///
/// AptValueVector was introduced in Apt 0.15.x for the action interpreter (from the Apt 3.02.02 file
/// description). Before, every action tag pushed and popped values on the interpreter's stack and
/// reference counted them to decide their lifetime. With the vector, a value popped from the stack is
/// not released at once: it is pushed to the deferred vector (gpValuesToRelease). At the end of a
/// script function, of the ActionScript of a frame, or on some other occasions, Apt decrements the
/// reference counts of all the values in the vector and deletes, in one go, those whose count reached
/// zero. Deleting them together is much faster, because of fewer cache misses.
///
/// Every value in the vector carries the release-at-end flag (AptValue::IsReleaseAtEnd), set by the
/// code that pushes it. When the vector is full the old way is used again (reference counting in the
/// stack's push and pop), so the vector's size trades speed against memory.
///
/// The vector is used only on Apt's simulation thread (AptAssertIsSimulationThread).
///
/// Its members (16 bytes):
/// - mCapacity: the number of values it can hold;
/// - mCurrentNum: the number of values it holds;
/// - mpValues: the values, from the non-GC pool;
/// - mHighWaterNum: the most values it ever held (kept by the library's debug build).


#include "AptValue/AptValueVector.h"

// The library's debug build has the small members out of line (APT_INLINE empty), defined here.
#include "AptValue/AptValueVector.inl"

////////////////////////////////////////////////////////////////////////////////////////////////////
// Construction
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Makes an empty vector for \a iSize values.

  The storage for the values comes from the non-GC pool (gpNonGCPoolManager), which stores the size of
  the allocation in front of it; the destructor gives it back with the same size.

  Apt makes two of these vectors, both from the AptInitParmsT given to its initialization:
  - gpValuesToRelease, the deferred-release vector of the action interpreter
    (AptCommonInitialize), with AptInitParmsT::iDeferedVectorSize values;
  - gpZombieVector, which keeps the animations in the zombie state (AptUpdateInitialize), with
    AptInitParmsT::iZombieVectorSize values.

  \param iSize  Capacity of the vector.
*/



// 0x83A04700
AptValueVector::AptValueVector(const int iSize)
    : mCapacity(iSize),
      mCurrentNum(0),
      mHighWaterNum(0)
{
    // Like APT_MALLOC_ARRAY in Apt 3.02.02: an array of mCapacity value pointers from the non-GC pool.
    mpValues = (AptValue **)gpNonGCPoolManager->SizeVerifyAllocate(sizeof(AptValue *) * mCapacity);
    APT_ASSERT(mpValues != NULL);
}




/**
  \brief Frees the vector's storage.

  The vector must be empty: its owner calls ReleaseValues first. The values array goes back to the
  non-GC pool with the size it was allocated with (SizeVerifyDeallocate asserts the size it stored).

  GetNumValues also checks that this runs on the simulation thread.
*/
// 0x83A04780
AptValueVector::~AptValueVector()
{
    APT_ASSERT(GetNumValues() == 0);
    gpNonGCPoolManager->SizeVerifyDeallocate(mpValues, sizeof(AptValue *) * mCapacity);
}




////////////////////////////////////////////////////////////////////////////////////////////////////
// Push and release
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Defers the release of a value to the next ReleaseValues.

  The caller has set the value's release-at-end flag (AptValue::SetReleaseAtEnd). When the vector is
  full the value is not pushed: its flag is cleared and it is released the usual way (reference
  counting in the stack's push and pop).

  Apt 3.02.02 notes that an assert on a full vector was removed because users disliked it: the
  vector's size (AptInitParmsT::iDeferedVectorSize) decides how much the deferred release can hold,
  and the high-water count (GetHighWaterValues) tells how much was needed.

  \param pValue  The value.
*/
// 0x839F4F90
void AptValueVector::PushValue(AptValue *const pValue)
{
    AptAssertIsSimulationThread();

    // The caller must have set the release flag: values are only pushed through the standard process.
    APT_ASSERT(pValue->IsReleaseAtEnd());

    if (mCurrentNum >= mCapacity)
    {
        // Full: release the value the old way.
        pValue->ClearReleaseAtEnd();
        return;
    }

    mpValues[mCurrentNum++] = pValue;
    if (mCurrentNum > mHighWaterNum)
    {
        mHighWaterNum = mCurrentNum;
    }
}

/**
  \brief Releases every value in the vector, leaving it empty.

  The values are popped one by one, the last pushed first. A value whose reference count is still
  positive was referenced again after it was pushed: it only loses its release-at-end flag and lives
  on, and its last Release deletes it. A value with no reference left is deleted through ForceDelete
  (which returns pooled values such as AptInteger to their free lists).

  The simulation thread is checked once here; PopValue does not check it.

  Callers in this binary:
  - AptActionInterpreter::runStream (the end of a stream),
  - AptActionInterpreter::_parseStream,
  - AptActionInterpreter::_FunctionAptActionPop,
  - AptActionInterpreter::_FunctionAptActionBranchIfTrue,
  - AptActionInterpreter::_FunctionAptActionBranchAlways,
  - AptActionInterpreter::_FunctionAptActionBranchIfFalse,
  - AptGC::CleanAll,
  - AptGC::CleanUnreachable,
  - AptCIH::ClearCIH,
  - AptDisplayList::clear,
  - StringPool::Teardown,
  - AptValueInitialize,
  - AptReset,
  - AptCommonShutdown.
*/
// 0x839F5060
void AptValueVector::ReleaseValues()
{
    AptAssertIsSimulationThread();

    while (mCurrentNum)
    {
        AptValue *pValue = PopValue();
        unsigned int uRefCount = pValue->getRefCount();
        if (uRefCount > 0)
        {
            // Still referenced at the end: it lives on.
            pValue->ClearReleaseAtEnd();
            continue;
        }

        // No reference left: delete it.
        pValue->ForceDelete();
    }

    APT_ASSERT(mCurrentNum == 0);
}
