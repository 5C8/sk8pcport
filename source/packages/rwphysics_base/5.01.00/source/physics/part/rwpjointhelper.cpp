// (c) Electronic Arts. All Rights Reserved.
/// \file
/// JointHelper: validity of its reference frames, and the orthonormal frame construction used to
/// set up joint frames.
///
/// Written as the reference (rwphysics_parts 6.08.04 rwpjointhelper.cpp) where this version
/// matches. The #line directives put the assertions on the lines of the original source (they pass
/// __LINE__).

#include "rw/core/debug/debug.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/math.h"
#include "rw/physics/jointhelper.h"

#include <time.h>

using namespace rw::math::vpu;

namespace rw {
namespace physics {

/**
  \brief Tests whether the reference frames of the JointHelper are valid orthonormal matrices.
  \return  Whether both body frames are orthonormal.
*/
// 0x8343BED0
unsigned int JointHelper::IsValid() const
{
    return static_cast<unsigned int>(
             IsOrthonormal(ConvertTo3x3(mParentBodyFrame)) &&
             IsOrthonormal(ConvertTo3x3(mChildBodyFrame)));
}

/**
  \brief Tests if a 3x3 matrix is orthonormal and has a positive determinant.
  \param m          A matrix.
  \param tolerance  The max dot product between the rows.
  \return           Whether the matrix is orthonormal.
*/
// 0x8343B990
unsigned int JointHelper::IsOrthonormal(const Matrix33 &m, float tolerance)
{
    float t2 = 2.0f * tolerance;
    return static_cast<unsigned int>(
        rw::math::fpu::Abs(static_cast<float>(Dot(m.GetX(), m.GetX())) - 1.0f) < t2 &&
        rw::math::fpu::Abs(static_cast<float>(Dot(m.GetY(), m.GetY())) - 1.0f) < t2 &&
        rw::math::fpu::Abs(static_cast<float>(Dot(m.GetZ(), m.GetZ())) - 1.0f) < t2 &&
        Abs(Dot(m.GetX(), m.GetY())) < VecFloat(tolerance) &&
        Abs(Dot(m.GetY(), m.GetZ())) < VecFloat(tolerance) &&
        Abs(Dot(m.GetZ(), m.GetX())) < VecFloat(tolerance) &&
        Dot(Cross(m.GetX(), m.GetY()), m.GetZ()) > VecFloat(0.0f));
}

/**
  \brief Creates an orthonormal 3x3 matrix with given right axis, and a suggested up axis.
  \note The input axes do not need to be unit length, nor orthogonal. However they must not be
        zero.
  \param right  A non zero vector.
  \param up     A non zero vector.
  \return       An orthonormal matrix with the indicated right and up directions.
*/
// 0x8343FC30
Matrix33 JointHelper::CreateOrthonormal(const Vector3 &right, const Vector3 &up)
{
#line 69
    rwASSERTM(static_cast<float32_t>(MagnitudeSquared(right)) > MINIMUM_RECIPROCAL, ("Right vector cannot be zero."));
    rwASSERTM(static_cast<float32_t>(MagnitudeSquared(up)) > MINIMUM_RECIPROCAL, ("Up vector cannot be zero."));

    Matrix33 tm(right, up, Cross(right, up));

    // Orthonormalize tm without changing the twist direction
    if (static_cast<float>(MagnitudeSquared(tm.GetZ())) < rw::math::fpu::MINIMUM_RECIPROCAL)
    {
        // if RIGHT and UP are parallel, choose any suitable AT vector
        tm.GetZ() = Perpendicular(tm.GetX());
    }
    tm.GetY() = Cross(tm.GetZ(), tm.GetX());
    tm.GetX() = Normalize(tm.GetX());
    tm.GetY() = Normalize(tm.GetY());
    tm.GetZ() = Normalize(tm.GetZ());
#line 84
    rwASSERT(IsOrthonormal(tm));

    return tm;
}

/**
  \brief Returns a vector perpendicular to a: the cross product of a with the unit axis vector
         furthest from a.
  \param a  A vector.
  \return   A vector perpendicular to a.
*/
// 0x8343EE48
Vector3 JointHelper::Perpendicular(const Vector3 &a)
{
    if (Abs(a.GetX()) < Abs(a.GetY()))
    {
        if (Abs(a.GetX()) < Abs(a.GetZ()))
        {
            return Vector3(0.0f, -static_cast<float>(a.GetZ()), a.GetY());
        }
        return Vector3(-static_cast<float>(a.GetY()), a.GetX(), 0.0f);
    }
    if (Abs(a.GetY()) < Abs(a.GetZ()))
    {
        return Vector3(a.GetZ(), 0.0f, -static_cast<float>(a.GetX()));
    }
    return Vector3(-static_cast<float>(a.GetY()), a.GetX(), 0.0f);
}

} // namespace physics
} // namespace rw
