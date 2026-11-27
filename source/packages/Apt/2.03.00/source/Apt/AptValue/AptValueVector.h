// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptValueVector: the deferred-release vector of Apt values.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (the Apt 3.02.02
/// AptValueVector.h is the model); the asserts sit on the lines the binary passes.

#ifndef APTVALUE_APTVALUEVECTOR_H
#define APTVALUE_APTVALUEVECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include <string.h>

#include "apt.h"
#include "aptdefine.h"
#include "AptValue/AptValue.h"

/**
  \brief A fixed-capacity vector of Apt values whose release is deferred (16 bytes).

  Values popped from the action interpreter's stack are pushed here instead of being released one by
  one; ReleaseValues later releases them all at once (deleting those whose reference count is zero).
  When the vector is full, a pushed value is released the usual way instead. GetNumValues,
  IsVectorFull, GetHighWaterValues and PopValue are in AptValueVector.inl.
*/
class AptValueVector
{
public:
    AptValueVector(const int iSize);
    ~AptValueVector();

    void PushValue(AptValue *const pValue);

    AptValue *PopValue();

    int GetNumValues() const;
    int GetHighWaterValues() const;

    void ReleaseValues();

    int IsVectorFull() const;

    /**
      \brief Reads one of the values.
      \param iPos  Index of the value, below GetNumValues().
      \return      The value.
    */
    // 0x839F3530
    AptValue *GetAt(const int iPos)
    {
        AptAssertIsSimulationThread();
        APT_ASSERT(iPos >= 0 && iPos < mCurrentNum);
        return mpValues[iPos];
    }

    /**
      \brief Removes one of the values.

      The values after it move down one place; the removed value is not released.
      \param iPos  Index of the value, below GetNumValues().
    */
    // 0x839F35C8
    void RemoveAt(const int iPos)
    {
        AptAssertIsSimulationThread();
        APT_ASSERT(iPos >= 0 && iPos < mCurrentNum);
        mCurrentNum--;
        if (mCurrentNum && iPos != mCurrentNum)
        {
            memmove(&mpValues[iPos], &mpValues[iPos + 1], sizeof(AptValue *) * (mCurrentNum - iPos));
        }
        mpValues[mCurrentNum] = NULL;
    }

private:
    AptValueVector();
    explicit AptValueVector(const AptValueVector &other);
    AptValueVector &operator=(const AptValueVector &other);

    int mCapacity;          ///< Number of values the vector can hold.
    int mCurrentNum;        ///< Number of values it holds.
    AptValue **mpValues;    ///< The values (from the non-GC pool).
    int mHighWaterNum;      ///< Most values it ever held.

public:
    /// Allocates the vector from the non-GC pool.
    // 0x83A033F8
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /// Returns the vector to the non-GC pool, asserting it was allocated with \a size bytes.
    // 0x83A03408
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }
};

/// The values whose release is deferred to the end of the current script or frame (defined in Apt.cpp;
/// Apt 3.02.02 declares it in AptGlobal.h).
extern AptValueVector *gpValuesToRelease;

/// The animations kept in the zombie state (defined in Apt.cpp; Apt 3.02.02 declares it in _Apt.h).
extern AptValueVector *gpZombieVector;

#endif // APTVALUE_APTVALUEVECTOR_H
