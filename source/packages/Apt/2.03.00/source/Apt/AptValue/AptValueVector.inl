// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptValueVector's small members, included by AptValueVector.cpp.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (the Apt 3.02.02
/// AptValueVector.inl is the model). The library was built with these members out of line (APT_INLINE
/// empty in its debug build), so they are plain functions here; the assert sits on the line the
/// binary passes.
///
/// How the deferred vector is used (from the Apt 3.02.02 description of AptValueVector.cpp): instead of
/// popping a value from the action interpreter's stack and decrementing its reference count at once, the
/// interpreter pushes it to this vector (gpValuesToRelease). At the end of a script function, of the
/// ActionScript of a frame, or on some other occasions, Apt goes through the vector: values whose reference
/// count is still positive only lose their release-at-end flag, the others are deleted in one go. Deleting
/// them together is much faster (fewer cache misses).
///
/// A value in the vector carries the release-at-end flag (AptValue::IsReleaseAtEnd). PushValue asserts it,
/// so a value is only pushed through the standard process that sets the flag first. When the vector is
/// full, PushValue clears the flag instead and the value is released the usual way: the vector's size
/// (AptInitParmsT::iDeferedVectorSize) trades speed against memory.
///
/// GetNumValues, IsVectorFull and GetHighWaterValues may only be called on Apt's simulation thread.

#include "AptValue/AptValueVector.h"

////////////////////////////////////////////////////////////////////////////////////////////////////
// Access
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Removes the value pushed last.

  The value keeps its release-at-end flag: the caller decides whether to release it
  (ReleaseValues deletes it or only clears the flag).

  Unlike GetNumValues, PopValue does not check that it runs on the simulation thread
  (ReleaseValues, which pops every value, checks that once).

  The vector must not be empty.

  \return  The value.
*/
// 0x839E9AD0
AptValue *AptValueVector::PopValue()
{
    APT_ASSERT(mCurrentNum > 0);
    return mpValues[--mCurrentNum];
}

/**
  \brief Number of values in the vector.
  \return  The number of values.
*/
// 0x839F4E30
int AptValueVector::GetNumValues() const
{
    AptAssertIsSimulationThread();
    return mCurrentNum;
}

/**
  \brief Whether the vector is full (a value pushed now is released the usual way instead).
  \return  Non-zero when it is full.
*/
// 0x839F4EA0
int AptValueVector::IsVectorFull() const
{
    AptAssertIsSimulationThread();
    return mCurrentNum >= mCapacity;
}

/**
  \brief The most values the vector ever held.
  \return  The high-water count.
*/
// 0x839F4F20
int AptValueVector::GetHighWaterValues() const
{
    AptAssertIsSimulationThread();
    return mHighWaterNum;
}
