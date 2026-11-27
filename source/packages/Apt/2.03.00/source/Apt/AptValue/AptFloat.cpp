// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptFloat: the pool of floating-point values (create, recycle, clear).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (the Apt 3.02.02
/// AptFloat.cpp and this library's AptInteger.cpp are the models; names of locals are
/// reconstructions). The asserts sit on the lines the binary passes.
///
/// A released float is not deleted: it goes back to the free list (spFirstFree, linked
/// through mpNextFree, which shares its storage with the value), and Create takes the next
/// one from there before it allocates a new one from the non-GC pool. Only ClearPool really
/// destroys them.
///
/// Memory: an AptFloat is 12 bytes (the AptValue header and the value); its non-GC pool
/// allocation is 16 bytes, because SizeVerifyAllocate stores the size in front of the object
/// (AptFloat's operator new, inlined in Create).
///
/// The free list is not thread safe: floats are only made and released on Apt's simulation
/// thread (ClearPool and AptValueVector::PushValue assert it; Create does not).
///
/// Contents:
/// - spFirstFree, the free list;
/// - Create, which takes a float from the free list or allocates one;
/// - Destroy, which returns one to the free list (DeleteThis and ForceDelete call it);
/// - ClearPool, which destroys the free list.

#include "AptValue/aptfloat.h"
#include "AptValue/AptValueVector.h"

////////////////////////////////////////////////////////////////////////////////////////////////////
// Statics
////////////////////////////////////////////////////////////////////////////////////////////////////

/// The free list of recycled floats.
AptFloat *AptFloat::spFirstFree = NULL;

////////////////////////////////////////////////////////////////////////////////////////////////////
// Pool
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Makes a float value, recycled from the free list when there is one.

  A recycled float may still be in the deferred-release vector from an earlier use, so it gets
  the release-at-end flag again and is pushed to gpValuesToRelease: if nothing references it by
  the next AptValueVector::ReleaseValues, it goes back to the free list.

  The two asserts check that the recycled float is still an AptVFT_Float and that nothing
  references it: a float on the free list must have been released completely.

  Callers (38 functions): the action interpreter (arithmetic, PushFloat, ToNumber), the Math
  methods, Key and movie clip natives, AptValueFactory::CreateFloat and the game's translators.

  \param fValue  The value.
  \return        The float.
*/
// 0x83A04418
AptFloat *AptFloat::Create(const float fValue)
{
    AptFloat *pNewFloat = spFirstFree;
    if (pNewFloat)
    {
        // The type should be Float
        APT_ASSERT(pNewFloat->getVtblIndex() == AptVFT_Float);
        // The refCount should be equal to zero
        APT_ASSERT(pNewFloat->getRefCount() == 0);

        // May not have been deleted from the deferred vector: set the release-at-end flag and push it
        // there, so it is recycled again if possible.
        pNewFloat->SetReleaseAtEnd();
        gpValuesToRelease->PushValue(pNewFloat);

        spFirstFree = pNewFloat->mpNextFree;
        pNewFloat->mfValue = fValue;
        return pNewFloat;
    }

    return new AptFloat(fValue);
}

/// Returns the float to the free list.
// 0x839E8658
void AptFloat::Destroy()
{
    mpNextFree = spFirstFree;
    spFirstFree = this;
}

/// Destroys every float on the free list (Apt's shutdown and the garbage collector's full cleanups).
// 0x839F4420
void AptFloat::ClearPool()
{
    AptAssertIsSimulationThread();

    while (spFirstFree != NULL)
    {
        AptFloat *pNext = spFirstFree->mpNextFree;
        spFirstFree->DestroyGCPointers();
        delete spFirstFree; // the only place where a float is really destroyed
        spFirstFree = pNext;
    }
}
