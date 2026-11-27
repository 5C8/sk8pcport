// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AdaptiveDeadzone: a position that follows a target with a dead zone of slack.

#ifndef UTIL_ADAPTIVEDEADZONE_H
#define UTIL_ADAPTIVEDEADZONE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vec_float.h"
#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {

/// A position (mPosition) that follows a target but lags it by up to mDeadzoneSize, with the velocity of the last
/// update (mVelocity); used with Vector2 (the camera compass).
template <typename T, typename U, typename V, typename W>
class AdaptiveDeadzone
{
    T mPosition;
    T mVelocity;
    float mDeadzoneSize;

public:
    AdaptiveDeadzone();

    void SetDeadzoneSize(const float deadzoneSize);

    float GetDeadzoneSize() const;

    void SetPosition(const T &);

    T GetPosition() const;

    T GetVelocity() const;

    void Update(const float dT, const T &targetPos);

private:
    static float Distance(const T &x, const T &y);

    static float Distance(const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &);

    static T Direction(const T &x, const T &y);

    static rw::math::vpu::Vector3 Direction(const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &);
};

/**
  \brief Starts at the origin, at rest, with no dead zone.
*/
// 0x8296D0B0: AdaptiveDeadzone<Vector2,const Vector2 &,Vector2,const Vector2 &>
template <typename T, typename U, typename V, typename W>
inline AdaptiveDeadzone<T,U,V,W>::AdaptiveDeadzone()
{
    mVelocity.SetZero();
    mDeadzoneSize = 0.0f;
    mPosition.SetZero();
}

// 0x8296D0D8: AdaptiveDeadzone<Vector2,const Vector2 &,Vector2,const Vector2 &>
template <typename T, typename U, typename V, typename W>
inline void AdaptiveDeadzone<T,U,V,W>::SetDeadzoneSize(const float deadzoneSize)
{
    mDeadzoneSize = deadzoneSize;
}

// 0x8296D0E8: AdaptiveDeadzone<Vector2,const Vector2 &,Vector2,const Vector2 &>
template <typename T, typename U, typename V, typename W>
inline float AdaptiveDeadzone<T,U,V,W>::GetDeadzoneSize() const
{
    return mDeadzoneSize;
}

// 0x8296D0F8: AdaptiveDeadzone<Vector2,const Vector2 &,Vector2,const Vector2 &>
template <typename T, typename U, typename V, typename W>
inline T AdaptiveDeadzone<T,U,V,W>::GetPosition() const
{
    return mPosition;
}

// 0x8296D108: AdaptiveDeadzone<Vector2,const Vector2 &,Vector2,const Vector2 &>
template <typename T, typename U, typename V, typename W>
inline T AdaptiveDeadzone<T,U,V,W>::GetVelocity() const
{
    return mVelocity;
}

/**
  \brief Follows targetPos with a lag of at most the dead zone size: when the target is further away
         than that, the position moves towards it until it is exactly that far; the velocity is the
         position change over dT (0 when dT is 0).
  \param dT         The time step.
  \param targetPos  The position to follow.
*/
// 0x8297E958: AdaptiveDeadzone<Vector2,const Vector2 &,Vector2,const Vector2 &>
template <typename T, typename U, typename V, typename W>
inline void AdaptiveDeadzone<T,U,V,W>::Update(const float dT, const T &targetPos)
{
    const T oldPosition = mPosition;

    const float distance = Distance(targetPos, oldPosition);
    // The direction is taken before the test, as the binary does (its dot product is computed there).
    const T direction = Direction(targetPos, oldPosition);
    if (distance > mDeadzoneSize)
    {
        mPosition = direction * (distance - mDeadzoneSize) + oldPosition;
    }

    if (dT == 0.0f)
    {
        mVelocity.SetZero();
    }
    else
    {
        mVelocity = (mPosition - oldPosition) * (1.0f / dT);
    }
}

/**
  \brief The distance from y to x.
*/
// 0x8296DE60: AdaptiveDeadzone<Vector2,const Vector2 &,Vector2,const Vector2 &>
template <typename T, typename U, typename V, typename W>
inline float AdaptiveDeadzone<T,U,V,W>::Distance(const T &x, const T &y)
{
    return Magnitude(x - y);
}

/**
  \brief The unit vector from y towards x (x and y must differ).
*/
// 0x8296DEF0: AdaptiveDeadzone<Vector2,const Vector2 &,Vector2,const Vector2 &>
template <typename T, typename U, typename V, typename W>
inline T AdaptiveDeadzone<T,U,V,W>::Direction(const T &x, const T &y)
{
    return Normalize(x - y);
}

} // namespace Sk8

#endif // UTIL_ADAPTIVEDEADZONE_H
