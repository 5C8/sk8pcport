// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleLocator: a frame Lion effects are attached to.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include <xtl.h>  // NULL
#include "ext-include/gamestructs/ctime.h"  // cTime
#include "ext-include/maths/c/matrix_c.inl"  // cMatrix
#include "ext-include/maths/quat.h"  // cQuat
#include "ext-include/maths/vector.h"  // cVector
#include "lionfx.h"  // iLionPosEvaluator

#ifndef PARTICLELOCATOR_H
#define PARTICLELOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

/// Frame an effect is attached to: matrix and velocity, two cached positions and rotations to interpolate.
class cParticleLocator
{
public:
    enum
    {
        eFLAG_TELEPORT = 1,
    };

private:
    cMatrix mMat;
    cVector mVel;
    cQuat mCacheQuat[2];
    cVector mCachePos[2];
    cTime mCacheTime[2];
    cTime mTime;
    unsigned int mIndex;
    unsigned int mFlags;
    iLionPosEvaluator *mpPosEvaluator;
    unsigned int mPad[2];

public:
    void Init();

    void Update(const cMatrix &, const cTime &);

    void Teleport(const cMatrix &, const cTime &);

    // 0x831EE1A8 (emitted in ParticleEmitter.obj)
    iLionPosEvaluator *GetpPosEvaluator()
    {
        return mpPosEvaluator;
    }

    void SetPosEvaluator(iLionPosEvaluator *);

    cMatrix &GetMat();

    cMatrix &GetMat(const cTime &);

    cMatrix &GetCachedMat();

    cVector &GetVel();

    void SetVel(const cVector &);

    cTime &GetTime();

private:
    void BridgeUpdate(const cTime &);

public:
    cParticleLocator();

    ~cParticleLocator();
};

// Inline members (map: inline; rebuilt from the copies the compiler emitted).

// 0x831EB608
inline cVector &cParticleLocator::GetVel()
{
    return mVel;
}

#endif // PARTICLELOCATOR_H
