// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptInteger: the pool of integer values (create, recycle, clear).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (the Apt 3.02.02
/// AptInteger.cpp is the model; names of locals are reconstructions). The asserts sit on the lines
/// the binary passes.
///
/// A released integer is not deleted: it goes back to the free list
/// (spFirstFree, linked through mpNextFree, which shares its storage with the value), and Create
/// takes the next one from there before it allocates a new one from the non-GC pool. Only ClearPool
/// really destroys them.
///
/// Memory: an AptInteger is 12 bytes (the AptValue header and the value); its non-GC pool allocation
/// is 16 bytes, because SizeVerifyAllocate stores the size in front of the object (AptInteger's
/// operator new, inlined in Create).
///
/// The free list is not thread safe: integers are only made and released on Apt's simulation thread
/// (ClearPool and AptValueVector::PushValue assert it; Create does not).
///
/// Contents:
/// - spFirstFree, the free list;
/// - Create, which takes an integer from the free list or allocates one;
/// - Destroy, which returns one to the free list (DeleteThis and ForceDelete call it);
/// - ClearPool, which destroys the free list, at shutdown (AptCommonShutdown) and in the garbage
///   collector's full cleanups (AptGC::CleanAll, AptGC::CleanUnreachable).

#include "AptValue/aptinteger.h"
#include "AptValue/AptValueVector.h"

////////////////////////////////////////////////////////////////////////////////////////////////////
// Statics
////////////////////////////////////////////////////////////////////////////////////////////////////

/// The free list of recycled integers.
AptInteger *AptInteger::spFirstFree = NULL;

////////////////////////////////////////////////////////////////////////////////////////////////////
// Pool
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Makes an integer value, recycled from the free list when there is one.

  A recycled integer may still be in the deferred-release vector from an earlier use, so it gets the
  release-at-end flag again and is pushed to gpValuesToRelease: if nothing references it by the next
  AptValueVector::ReleaseValues, it goes back to the free list.

  The two asserts check that the recycled integer is still an AptVFT_Integer and that nothing
  references it: an integer on the free list must have been released completely.

  Callers (55 functions): the action interpreter, the native methods and member lookups of the
  script objects, AptValueFactory::CreateInteger and the game's Apt command translators.

  \param nValue  The value.
  \return        The integer.
*/
// 0x83A04528
AptInteger *AptInteger::Create(const int nValue)
{
    AptInteger *pNewInt = spFirstFree;
    if (pNewInt)
    {
        // The type should be Integer
        APT_ASSERT(pNewInt->getVtblIndex() == AptVFT_Integer);
        // The refCount should be equal to zero
        APT_ASSERT(pNewInt->getRefCount() == 0);

        // May not have been deleted from the deferred vector: set the release-at-end flag and push it
        // there, so it is recycled again if possible.
        pNewInt->SetReleaseAtEnd();
        gpValuesToRelease->PushValue(pNewInt);

        spFirstFree = pNewInt->mpNextFree;
        pNewInt->mnValue = nValue;
        return pNewInt;
    }

    return new AptInteger(nValue);
}

/// Returns the integer to the free list.
// 0x839E8670
void AptInteger::Destroy()
{
    mpNextFree = spFirstFree;
    spFirstFree = this;
}

/// Destroys every integer on the free list (Apt's shutdown).
// 0x839F44D8
void AptInteger::ClearPool()
{
    AptAssertIsSimulationThread();

    while (spFirstFree != NULL)
    {
        AptInteger *pNext = spFirstFree->mpNextFree;
        spFirstFree->DestroyGCPointers();
        delete spFirstFree; // the only place where an integer is really destroyed
        spFirstFree = pNext;
    }
}
