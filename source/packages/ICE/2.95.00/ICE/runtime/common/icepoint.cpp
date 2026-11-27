// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE cubic splines: Hermite cubics that move a value (or each component of a 2D/3D vector) from
/// its current value and derivative to a desired value and derivative over a duration.

#include "icepoint.h"

#include "icemath.h"

namespace ICE {

/**
  \brief Builds the Hermite cubic c0*t^3 + c1*t^2 + c2*t + c3 that starts at the current value and
         derivative (t = 0) and ends at the desired value and derivative (t = 1).
*/
// 0x83933B10
void Cubic1D::MakeCoeffs()
{
    const float delta = mValDesired - mVal;

    mCoeff[0] = (mDVal + mDValDesired) - delta * 2.0f;
    mCoeff[1] = (delta * 3.0f - mDValDesired) - mDVal * 2.0f;
    mCoeff[2] = mDVal;
    mCoeff[3] = mVal;
}

/**
  \brief Evaluates the cubic.
  \param t  Spline parameter, 0 (start) to 1 (end).
  \return   The value at t.
*/
// 0x83933B58
float Cubic1D::GetVal(float t) const
{
    return ((mCoeff[0] * t + mCoeff[1]) * t + mCoeff[2]) * t + mCoeff[3];
}

/**
  \brief Evaluates the cubic's derivative.
  \param t  Spline parameter, 0 (start) to 1 (end).
  \return   The derivative at t.
*/
// 0x83933B78
float Cubic1D::GetDVal(float t) const
{
    return (mCoeff[0] * t * 3.0f + mCoeff[1] * 2.0f) * t + mCoeff[2];
}

/**
  \brief Advances the spline: a new spline builds its coefficients first (a one-spline cubic then
         stays in progress, a re-evaluated one rebuilds them every update), then the time moves on
         by seconds / duration and the value and derivative are read off the cubic. Reaching the
         end (or a duration of about zero) snaps to the desired value and rests.
  \param seconds  Elapsed time.
*/
// 0x83933BA8
void Cubic1D::Update(float seconds)
{
    if (mState != eICE_INPROGRESS)
    {
        if (mState != eICE_NEWSPLINE)
            return;

        mTime = 0.0f;
        if (mFlags == eICE_ONE_SPLINE)
            mState = eICE_INPROGRESS;
        MakeCoeffs();
    }

    if (mDuration > 0.001f)
    {
        mTime += seconds / mDuration;
    }
    else
    {
        mState = eICE_RESTING;
        mVal = mValDesired;
        mDVal = mDValDesired;
        mTime = 1.0f;
    }

    if (mTime > 1.0f)
    {
        mState = eICE_RESTING;
        mTime = 1.0f;
        mVal = mValDesired;
        mDVal = mDValDesired;
    }

    mDVal = GetDVal(mTime);
    mVal = GetVal(mTime);
}

// 0x83933CD0
void Cubic2D::SetVal(const Vector2 *pV)
{
    SetVal(pV->x, pV->y);
}

// 0x83933D08
void Cubic2D::SetDVal(const Vector2 *pV)
{
    SetDVal(pV->x, pV->y);
}

// 0x83933D40
void Cubic2D::SetValDesired(const Vector2 *pV)
{
    SetValDesired(pV->x, pV->y);
}

// 0x83933D78
void Cubic2D::SetDValDesired(const Vector2 *pV)
{
    SetDValDesired(pV->x, pV->y);
}

// 0x83933D90
void Cubic2D::SetDuration(const Vector2 *pV)
{
    SetDuration(pV->x, pV->y);
}

// 0x83933DA8
void Cubic2D::GetVal(Vector2 *pV) const
{
    pV->x = x.GetVal();
    pV->y = y.GetVal();
}

// 0x83933DC0
void Cubic2D::GetDVal(Vector2 *pV) const
{
    pV->x = x.GetDVal();
    pV->y = y.GetDVal();
}

// 0x83933DD8
void Cubic2D::GetVal(Vector2 *pV, float t) const
{
    pV->x = x.GetVal(t);
    pV->y = y.GetVal(t);
}

// 0x83933E20
void Cubic2D::GetDVal(Vector2 *pV, float t) const
{
    pV->x = x.GetDVal(t);
    pV->y = y.GetDVal(t);
}

// 0x83933E78
void Cubic2D::GetValDesired(Vector2 *pV) const
{
    pV->x = x.GetValDesired();
    pV->y = y.GetValDesired();
}

// 0x83933E90
void Cubic2D::GetDValDesired(Vector2 *pV) const
{
    pV->x = x.GetDValDesired();
    pV->y = y.GetDValDesired();
}

/**
  \brief Advances both component splines.
  \param fSeconds  Elapsed time.
*/
// 0x83933EA8
void Cubic2D::Update(float fSeconds)
{
    // The binary passes this + 0x2C and f1 to the second call without reloading them: LTCG knew
    // Cubic1D::Update leaves r3 and f1 alone.
    x.Update(fSeconds);
    y.Update(fSeconds);
}

// 0x83933ED0
void Cubic3D::SetVal(const Vector3 *pV)
{
    SetVal(pV->x, pV->y, pV->z);
}

// 0x83933F20
void Cubic3D::SetDVal(const Vector3 *pV)
{
    SetDVal(pV->x, pV->y, pV->z);
}

// 0x83933F70
void Cubic3D::SetValDesired(const Vector3 *pV)
{
    SetValDesired(pV->x, pV->y, pV->z);
}

// 0x83933FC0
void Cubic3D::SetDValDesired(const Vector3 *pV)
{
    SetDValDesired(pV->x, pV->y, pV->z);
}

// 0x83933FE0
void Cubic3D::SetDuration(const Vector3 *pV)
{
    SetDuration(pV->x, pV->y, pV->z);
}

// 0x83934000
void Cubic3D::GetVal(Vector3 *pV) const
{
    pV->x = x.GetVal();
    pV->y = y.GetVal();
    pV->z = z.GetVal();
}

// 0x83934020
void Cubic3D::GetDVal(Vector3 *pV) const
{
    pV->x = x.GetDVal();
    pV->y = y.GetDVal();
    pV->z = z.GetDVal();
}

// 0x83934040
void Cubic3D::GetVal(Vector3 *pV, float t) const
{
    pV->x = x.GetVal(t);
    pV->y = y.GetVal(t);
    pV->z = z.GetVal(t);
}

// 0x839340A8
void Cubic3D::GetDVal(Vector3 *pV, float t) const
{
    pV->x = x.GetDVal(t);
    pV->y = y.GetDVal(t);
    pV->z = z.GetDVal(t);
}

// 0x83934120
void Cubic3D::GetValDesired(Vector3 *pV) const
{
    pV->x = x.GetValDesired();
    pV->y = y.GetValDesired();
    pV->z = z.GetValDesired();
}

// 0x83934140
void Cubic3D::GetDValDesired(Vector3 *pV) const
{
    pV->x = x.GetDValDesired();
    pV->y = y.GetDValDesired();
    pV->z = z.GetDValDesired();
}

/**
  \brief Advances the three component splines.
  \param fSeconds  Elapsed time.
*/
// 0x83934160
void Cubic3D::Update(float fSeconds)
{
    x.Update(fSeconds);
    y.Update(fSeconds);
    z.Update(fSeconds);
}

} // namespace ICE
