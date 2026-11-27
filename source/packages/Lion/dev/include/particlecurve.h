// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleCurve and its emission and trajectory curves.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include <xtl.h>  // NULL
#include "ext-include/gamestructs/ctime.h"  // cTime
#include "ext-include/maths/vector.h"  // cVector
#include "particlerandomseed.h"  // cParticleRandomSeed

#ifndef PARTICLECURVE_H
#define PARTICLECURVE_H

#if defined _MSC_VER
    #pragma once
#endif

/// Spline of up to 15 control points and knots.
class cParticleCurve
{
protected:
    unsigned int mDegree;
    unsigned int mNumControlPoints;
    unsigned int mNumKnots;
    float mKnots[15];
    cVector mControlPoints[15];
    cVector mB[15];

public:
    cParticleCurve();

    void AddControlPoint(const cVector &);

    const cVector &GetControlPoint(const unsigned int) const;

    void AddKnot(const float);

    float GetKnot(const unsigned int) const;

    void SetDegree(const unsigned int);

    unsigned int GetDegree() const;

    cVector Evaluate(const float) const;

    void Initialize();

protected:
    float EvaluateCoefficient(const float, const unsigned int, const unsigned int) const;
};

/// Curve along which particles are emitted (eDO_* emission modes).
class cParticleEmitCurve : public cParticleCurve
{
public:
    enum
    {
        eDO_RANDOM = 2,
        eDO_CHASE = 4,
        eDO_SYNC = 8,
        eDO_OFFSET_X = 16,
        eDO_OFFSET_Y = 32,
        eDO_OFFSET_Z = 64,
    };

    unsigned int mNumEmissionPoints;
    unsigned int mFlags;
    unsigned int mCurEmissionPoint;
    float mChaseRate;
    char *mpSplineName;
    float mEmissionRate;
    cTime mLastTime;

    cParticleEmitCurve();

    void Init();

    void DeInit();

    cVector Evaluate(const cTime &, cParticleRandomSeed &) const;

    ~cParticleEmitCurve();
};

/// Named spline a particle's path follows.
class cParticleTrajectoryCurve : public cParticleCurve
{
public:
    enum
    {
        eDO_OFFSET_X = 2,
        eDO_OFFSET_Y = 4,
        eDO_OFFSET_Z = 8,
    };

    unsigned int mFlags;
    char *mpSplineName;

    cParticleTrajectoryCurve();

    void Init();

    void DeInit();

    cVector Evaluate(const float) const;
};

// The curves' inline members (map: inline; the copies the compiler emitted are in ParticleBehaviour.obj,
// whose EmitCurveAdd / TrajectoryCurveAdd / *CurveRemove inline them).

// lionsmallalloc.h includes the former global PDB type header, which includes this header: declare the one function here.
namespace LionSmallAlloc
{
void DeAlloc(void *);
}

/**
  \brief Clears the curve: no control points or knots, random emission offset in x, y and z, chase and
         emission rates of 1.
*/
// 0x831E4898
inline void cParticleEmitCurve::Init()
{
    mChaseRate = 1.0f;
    mCurEmissionPoint = 0;
    mEmissionRate = 1.0f;
    mNumEmissionPoints = 0;
    mpSplineName = NULL;
    mNumControlPoints = 0;
    mNumKnots = 0;
    mDegree = 0;
    mFlags = eDO_RANDOM | eDO_OFFSET_X | eDO_OFFSET_Y | eDO_OFFSET_Z;
    mLastTime.BuildZero();
}

/**
  \brief Frees the spline name (small-block allocator).
*/
// 0x831E48D8
inline void cParticleEmitCurve::DeInit()
{
    if (mpSplineName != NULL)
    {
        LionSmallAlloc::DeAlloc(mpSplineName);
    }

    mpSplineName = NULL;
}

/**
  \brief Clears the curve: no control points or knots, offset in x, y and z.
*/
// 0x831E4918
inline void cParticleTrajectoryCurve::Init()
{
    mpSplineName = NULL;
    mNumControlPoints = 0;
    mNumKnots = 0;
    mDegree = 0;
    mFlags = eDO_OFFSET_X | eDO_OFFSET_Y | eDO_OFFSET_Z;
}

/**
  \brief Frees the spline name (small-block allocator).
*/
// 0x831E4938
inline void cParticleTrajectoryCurve::DeInit()
{
    if (mpSplineName != NULL)
    {
        LionSmallAlloc::DeAlloc(mpSplineName);
    }

    mpSplineName = NULL;
}

#endif // PARTICLECURVE_H
