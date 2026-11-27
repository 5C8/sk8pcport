// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleCurve: B-spline curve of up to 15 control points (linear curves converted to per-segment
/// a + b t form), and the emission and trajectory curves built on it.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "particlecurve.h"
#include "particlerandomseed.h"
#include "ext-include/maths/vector.h"
#include "ext-include/gamestructs/ctime.h"

/// Seconds per frame (60 Hz): cParticleEmitCurve::mEmissionRate is in emission points per second.
#define PARTICLE_CURVE_FRAME_TIME (1.0f / 60.0f)

/// Milliseconds per second (cParticleEmitCurve::mChaseRate is in seconds).
#define PARTICLE_CURVE_MS_PER_S 1000.0f

/**
  \brief Appends a control point.
  \param aPoint  The point.
*/
// 0x831F50B0
void cParticleCurve::AddControlPoint(const cVector &aPoint)
{
    mControlPoints[mNumControlPoints] = aPoint;
    mNumControlPoints++;
}

/**
  \brief One of the control points.
  \param aIndex  Which one.
  \return        The point.
*/
// 0x831F50F0
const cVector &cParticleCurve::GetControlPoint(const unsigned int aIndex) const
{
    return mControlPoints[aIndex];
}

/**
  \brief Appends a knot.
  \param aKnot  The knot value.
*/
// 0x831F5100
void cParticleCurve::AddKnot(const float aKnot)
{
    mKnots[mNumKnots] = aKnot;
    mNumKnots++;
}

/**
  \brief One of the knots.
  \param aIndex  Which one.
  \return        The knot value.
*/
// 0x831F5120
float cParticleCurve::GetKnot(const unsigned int aIndex) const
{
    return mKnots[aIndex];
}

// 0x831F5130
void cParticleCurve::SetDegree(const unsigned int aDegree)
{
    mDegree = aDegree;
}

// 0x831F5138
unsigned int cParticleCurve::GetDegree() const
{
    return mDegree;
}

/**
  \brief Prepares the curve for Evaluate: a linear curve's segments are rewritten as
         mControlPoints[i] + mB[i] t, valid for t between mKnots[i + 1] and mKnots[i + 2]; other degrees
         are evaluated from the control points as they are.
*/
// 0x831F5140
void cParticleCurve::Initialize()
{
    if (mDegree == 1)
    {
        for (unsigned int segment = 0; segment < mNumControlPoints - 1; ++segment)
        {
            const float invSpan = 1.0f / (mKnots[segment + 2] - mKnots[segment + 1]);
            const cVector point = mControlPoints[segment];
            const cVector next = mControlPoints[segment + 1];

            mControlPoints[segment] = point * (mKnots[segment + 2] * invSpan) - next * (mKnots[segment + 1] * invSpan);
            mB[segment] = (next - point) * invSpan;
        }
    }
}

/**
  \brief Cox-de Boor recursion: the weight of a control point's basis function at aT.
  \param aT       Curve parameter.
  \param aIndex   Control point (knot interval) index.
  \param aDegree  Degree of the basis function.
  \return         The weight.
*/
// 0x831F5278
float cParticleCurve::EvaluateCoefficient(const float aT, const unsigned int aIndex, const unsigned int aDegree) const
{
    if (aDegree == 0)
    {
        if (aIndex + 1 >= mNumKnots || aT < mKnots[aIndex] || aT >= mKnots[aIndex + 1])
        {
            return 0.0f;
        }

        return 1.0f;
    }

    const float leftWeight = (mKnots[aIndex + aDegree] != mKnots[aIndex]) ? (aT - mKnots[aIndex]) / (mKnots[aIndex + aDegree] - mKnots[aIndex]) : 0.0f;
    float rightWeight = 0.0f;

    if (mKnots[aIndex + aDegree + 1] != mKnots[aIndex + 1])
    {
        rightWeight = (mKnots[aIndex + aDegree + 1] - aT) / (mKnots[aIndex + aDegree + 1] - mKnots[aIndex + 1]);
    }

    const float left = EvaluateCoefficient(aT, aIndex, aDegree - 1) * leftWeight;

    return EvaluateCoefficient(aT, aIndex + 1, aDegree - 1) * rightWeight + left;
}

/**
  \brief Point on the curve (w is 0).
  \param aT  Curve parameter (between the first and last knot).
  \return    The point; zero when a linear curve has no segment at aT.
*/
// 0x831F53D0
cVector cParticleCurve::Evaluate(const float aT) const
{
    cVector result(0.0f, 0.0f, 0.0f, 0.0f);

    if (mDegree == 1)
    {
        for (unsigned int segment = 0; segment < mNumControlPoints - 1; ++segment)
        {
            if (aT >= mKnots[segment + 1] && aT < mKnots[segment + 2])
            {
                result.Add(mControlPoints[segment], mB[segment] * aT);
                return result;
            }
        }
    }
    else
    {
        for (unsigned int point = 0; point < mNumControlPoints; ++point)
        {
            result += mControlPoints[point] * EvaluateCoefficient(aT, point, mDegree);
        }
    }

    return result;
}

/**
  \brief Emission point at aTime: random along the curve (eDO_RANDOM), chasing from point to point every
         mChaseRate / mNumEmissionPoints seconds (eDO_CHASE), stepping mEmissionRate points per second
         (eDO_SYNC), else the start; components without their eDO_OFFSET_* flag are 0.
  \param aTime  Current time (eDO_CHASE).
  \param aSeed  Random seed (eDO_RANDOM).
  \return       The point.
*/
// 0x831F5528
cVector cParticleEmitCurve::Evaluate(const cTime &aTime, cParticleRandomSeed &aSeed) const
{
    // The chase and sync modes advance the emission point although Evaluate is const.
    cParticleEmitCurve *pThis = const_cast<cParticleEmitCurve *>(this);
    float t = mKnots[0];
    const float range = mKnots[mNumKnots - 1] - mKnots[0];

    if (mFlags & eDO_RANDOM)
    {
        t = aSeed.Build(t, range);
    }
    else if (mFlags & eDO_CHASE)
    {
        const float pointCount = (float)mNumEmissionPoints;
        const float chaseTime = mChaseRate / pointCount;
        const float spacing = range / pointCount;
        const int elapsedMs = aTime.GetTimeMilliSeconds() - mLastTime.GetTimeMilliSeconds();

        t = spacing * (float)mCurEmissionPoint + t;

        if ((float)elapsedMs > chaseTime * PARTICLE_CURVE_MS_PER_S)
        {
            pThis->mCurEmissionPoint = (mCurEmissionPoint + 1) % mNumEmissionPoints;
            pThis->mLastTime.SetTimeMilliSeconds(aTime.GetTimeMilliSeconds());
        }
    }
    else if (mFlags & eDO_SYNC)
    {
        const float pointCount = (float)mNumEmissionPoints;
        const float pointsPerFrame = mEmissionRate * PARTICLE_CURVE_FRAME_TIME;
        unsigned int step;

        t = range / pointCount * (float)mCurEmissionPoint + t;

        if (pointsPerFrame > pointCount)
        {
            step = 1;
        }
        else
        {
            step = (unsigned int)(pointCount / pointsPerFrame);
        }

        pThis->mCurEmissionPoint += step;

        // As shipped: one past the end steps back one point (not to the last point), then wraps.
        if (mCurEmissionPoint > mNumEmissionPoints)
        {
            pThis->mCurEmissionPoint--;
        }

        pThis->mCurEmissionPoint %= mNumEmissionPoints;
    }

    cVector result = cParticleCurve::Evaluate(t);

    if (!(mFlags & eDO_OFFSET_X))
    {
        result.SetX(0.0f);
    }

    if (!(mFlags & eDO_OFFSET_Y))
    {
        result.SetY(0.0f);
    }

    if (!(mFlags & eDO_OFFSET_Z))
    {
        result.SetZ(0.0f);
    }

    return result;
}

/**
  \brief Point along the trajectory; components without their eDO_OFFSET_* flag are 0.
  \param aT  Position along the curve, 0 (first knot) to 1 (last knot).
  \return    The point.
*/
// 0x831F5778
cVector cParticleTrajectoryCurve::Evaluate(const float aT) const
{
    cVector result = cParticleCurve::Evaluate((mKnots[mNumKnots - 1] - mKnots[0]) * aT + mKnots[0]);

    if (!(mFlags & eDO_OFFSET_X))
    {
        result.SetX(0.0f);
    }

    if (!(mFlags & eDO_OFFSET_Y))
    {
        result.SetY(0.0f);
    }

    if (!(mFlags & eDO_OFFSET_Z))
    {
        result.SetZ(0.0f);
    }

    return result;
}
