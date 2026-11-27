// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Anim linear systems: variable-size vectors and square matrices carved out of a stack buffer.

#ifndef ANIM_SHARED_LS_H
#define ANIM_SHARED_LS_H

#if defined _MSC_VER
    #pragma once
#endif

#include <new>
#include "rw/core/stdc/string.h"
#include "xcore/impl/assert.h"

namespace Anim {

class NVectorStack;

/// Vector of mNbCoords floats stored right after the count. NVectors are pushed on an
/// NVectorStack (or are part of loaded data), so mV is declared with one element and holds
/// mNbCoords of them.
class NVector
{
    friend class NVectorStack;  // PushNVector constructs the vectors in its buffer

    unsigned int mNbCoords;
    float mV[1];

public:
    // Coordinate idx; asserts idx < GetNbCoords().
    // (#line: lines 41-42 as in the original header; the asserts report them.)
#line 41
    float &operator[](unsigned int idx) { XCORE_ASSERT(idx<mNbCoords); return mV[idx]; }
    const float &operator[](unsigned int idx) const { XCORE_ASSERT(idx<mNbCoords); return mV[idx]; }

    /**
      \brief Copies the coordinates of rhs.
      \param rhs  Vector to copy, with at least as many coordinates as this one.
      \return     This vector.
    */
    NVector &operator=(const NVector &rhs)
    {
        for (unsigned int i = 0; i < mNbCoords; ++i)
            mV[i] = rhs.mV[i];
        return *this;
    }

    float SumNegElements() const;

    /// Sets the coordinates from an array of GetNbCoords() floats.
    void Set(const float *coords)
    {
        for (unsigned int i = 0; i < mNbCoords; ++i)
            mV[i] = coords[i];
    }

    /// Copies the coordinates into an array of GetNbCoords() floats.
    void CopyTo(float *coords) const
    {
        for (unsigned int i = 0; i < mNbCoords; ++i)
            coords[i] = mV[i];
    }

    /// Subtracts v coordinate by coordinate.
    void Sub(const NVector *v)
    {
        for (unsigned int i = 0; i < mNbCoords; ++i)
            mV[i] -= v->mV[i];
    }

    /// Subtracts an array of GetNbCoords() floats coordinate by coordinate.
    void Sub(const float *v)
    {
        for (unsigned int i = 0; i < mNbCoords; ++i)
            mV[i] -= v[i];
    }

    /// Adds v coordinate by coordinate.
    void Add(const NVector *v)
    {
        for (unsigned int i = 0; i < mNbCoords; ++i)
            mV[i] += v->mV[i];
    }

    /// Sets every coordinate to 0 (not in the binary as a function: BlendSpace::UpdateParametrisation
    /// inlines this loop; the name is a reconstruction).
    void SetZero()
    {
        for (unsigned int i = 0; i < mNbCoords; ++i)
            mV[i] = 0.0f;
    }

    /// Scales every coordinate by f.
    void Mult(float f)
    {
        for (unsigned int i = 0; i < mNbCoords; ++i)
            mV[i] *= f;
    }

    /// Dot product with v, over this vector's coordinates.
    float Dot(const NVector *v) const
    {
        float result = 0.0f;
        for (unsigned int i = 0; i < mNbCoords; ++i)
            result += v->mV[i] * mV[i];
        return result;
    }

    float Magnitude() const;

    void Normalize();

    float SumElements() const;

    /**
      \brief Turns the vector into weights: negative coordinates become 0, then all coordinates
             are scaled to sum to 1 (an all-zero vector is divided by 0).
    */
    void Projection()
    {
        float sum = 0.0f;
        for (unsigned int i = 0; i < mNbCoords; ++i)
        {
            if (mV[i] < 0.0f)
                mV[i] = 0.0f;
            else
                sum += mV[i];
        }
        Mult(1.0f / sum);
    }

    unsigned int GetNbCoords() const
    {
        return mNbCoords;
    }

private:
    NVector(unsigned int nbCoords)
    : mNbCoords(nbCoords)
    {
    }

    NVector();
};

/// Square matrix of mNbCoords x mNbCoords floats stored right after the dimension, as mNbCoords
/// vectors of mNbCoords floats (GetVector). Made by NVectorStack::PushNMatrix or part of loaded
/// data; Determinant and Solve (ls.cpp) work on it.
class NMatrix
{
    friend class NVectorStack;  // PushNMatrix constructs the matrices in its buffer

    unsigned int mNbCoords;
    float mCoords[1];

public:
    // Vector idx (mNbCoords floats); asserts idx < mNbCoords.
    // (#line: line 167 as in the original header; the assert reports it.)
#line 167
    const float *GetVector(unsigned int idx) const { XCORE_ASSERT(idx<mNbCoords); return &mCoords[mNbCoords * idx]; }

    float *GetVector(unsigned int);

    float Determinant(NVectorStack &vs) const;

    bool Solve(NVectorStack &vs, float determinant, const NVector &cVec, NVector &sVec) const;

private:
    NMatrix(unsigned int);

    float DeterminantRecursion(NVector &cols, unsigned int level) const;
};

/// Stack allocator for NVector and NMatrix temporaries: a heap buffer of mSize bytes, in use up to
/// mLocation. Pops must mirror the pushes; each pop checks the size stored in the popped object.
class NVectorStack
{
    char *mPool;
    unsigned int mLocation;
    unsigned int mSize;

public:
    /// Allocates a buffer of size bytes.
    NVectorStack(unsigned int size)
    : mSize(size)
    {
        mPool = new char[size];
        mLocation = 0;
    }

    /**
      \brief Pushes a vector of n coordinates, all 0 (asserts that the buffer has room for it).
      \param n  Number of coordinates.
      \return   The vector, in the buffer.
    */
    // (#line: PushNVector and PopNVector on lines 198-218 as in the original header; their asserts
    // report lines 202, 213, 215 and 217.)
    NVector *PushNVector(unsigned int n)
#line 198
    {
        // The count followed by n coordinates.
        const unsigned int vectorSize = sizeof(unsigned int) + n * sizeof(float);

        XCORE_ASSERT_MSG(mLocation + vectorSize <= mSize, "NVectorStack: not enough space to store a vector of dim %d", n);
        rw::core::stdc::MemFill8(&mPool[mLocation], 0, vectorSize);
        NVector *vector = new (&mPool[mLocation]) NVector(n);
        mLocation += vectorSize;
        return vector;
    }

    /// Pops the vector of n coordinates pushed last (asserts that the stack holds it and that the
    /// popped vector has n coordinates).
    void PopNVector(unsigned int n)
    {
        XCORE_ASSERT(mLocation>0);
        const unsigned int vectorSize = sizeof(unsigned int) + n * sizeof(float);
        XCORE_ASSERT(mLocation >= vectorSize);
        mLocation -= vectorSize;
        XCORE_ASSERT(*reinterpret_cast<unsigned int*>(&mPool[mLocation]) == n);
    }

    NMatrix *PushNMatrix(unsigned int);

    void PopNMatrix(unsigned int);

    ~NVectorStack()
    {
        delete[] mPool;
    }
};

} // namespace Anim

#endif // ANIM_SHARED_LS_H
