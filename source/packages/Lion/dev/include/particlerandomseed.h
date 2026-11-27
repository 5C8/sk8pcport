// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleRandomSeed and cParticleRandomSeedHW: the random seeds of the Lion particle system.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.

#ifndef PARTICLERANDOMSEED_H
#define PARTICLERANDOMSEED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/maths/vector.h" // cVector (the vector Build)

/// Linear congruential step of the particle seeds: seed = seed * kPARTICLE_SEED_MULTIPLIER +
/// kPARTICLE_SEED_INCREMENT.
enum
{
    kPARTICLE_SEED_MULTIPLIER = 69069,
    kPARTICLE_SEED_INCREMENT = 41
};

/// Random seed of a particle system object; new seeds start from the global mBaseSeed.
class cParticleRandomSeed
{
protected:
    static unsigned int mBaseSeed;
    unsigned int mSeed;

public:
    void Init();

    // 0x83A442A8
    static void SetBaseSeed(const unsigned int aSeed)
    {
        mBaseSeed = aSeed;
    }

    // 0x83A442B8
    static unsigned int GetBaseSeed()
    {
        return mBaseSeed;
    }

    // 0x831D7F08
    void Set(const unsigned int aSeed)
    {
        mSeed = aSeed;
    }

    unsigned int Get() const;

    void Update();

    void Build(cVector &, const cVector &, const cVector &);

    int Build(const int, const int);

    float Build(const float, const float);
};

/// Seed initialised from another seed (cParticleEmitter::ParticleBuild steps it per particle).
class cParticleRandomSeedHW : public cParticleRandomSeed
{
public:
    void Init(cParticleRandomSeed &);
};

// Inline members (map: inline; rebuilt from the copies the compiler emitted).

// 0x831EB508
inline unsigned int cParticleRandomSeed::Get() const
{
    return mSeed;
}

// 0x831D45E8
inline void cParticleRandomSeed::Update()
{
    mSeed = mSeed * kPARTICLE_SEED_MULTIPLIER + kPARTICLE_SEED_INCREMENT;
}

/**
  \brief Steps the seed and maps its low 16 bits onto aBase + [0, aRange] (rounded).
  \param aBase   Lowest value.
  \param aRange  Width of the range.
  \return        The random integer.
*/
// 0x831EB510
inline int cParticleRandomSeed::Build(const int aBase, const int aRange)
{
    Update();
    return ((int)(mSeed & 0xFFFF) * aRange + 0x8000 >> 16) + aBase;
}

/**
  \brief Steps the seed and returns aBase + [0, 1) * aVariance; the fraction is the seed's low 23 bits
         as the mantissa of a float in [1, 2), minus 1.
  \param aBase      Lowest value.
  \param aVariance  Width of the range.
  \return           The random float.
*/
// 0x831D4608
inline float cParticleRandomSeed::Build(const float aBase, const float aVariance)
{
    Update();
    union
    {
        unsigned int mBits;
        float mValue;
    } oneToTwo;
    oneToTwo.mBits = (mSeed & 0x007FFFFF) | 0x3F800000;
    return (oneToTwo.mValue - 1.0f) * aVariance + aBase;
}

/**
  \brief Draws a random vector: each of x, y, z is aBase + [0, 1) * aVariance (see the float Build);
         w is cleared.
  \param aResult    Receives the vector.
  \param aBase      Lowest values.
  \param aVariance  Widths of the ranges.
*/
// 0x831E9430 (emitted in LionGeomDescriptor.obj)
inline void cParticleRandomSeed::Build(cVector &aResult, const cVector &aBase, const cVector &aVariance)
{
    // The arguments are evaluated right to left: z takes the first step of the seed, x the last.
    aResult.Set(Build(aBase.GetX(), aVariance.GetX()), Build(aBase.GetY(), aVariance.GetY()),
                Build(aBase.GetZ(), aVariance.GetZ()), 0.0f);
}

// 0x831EB548
inline void cParticleRandomSeedHW::Init(cParticleRandomSeed &aSeed)
{
    mSeed = aSeed.Get();
}

#endif // PARTICLERANDOMSEED_H
