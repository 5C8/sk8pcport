// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Curve, a piecewise linear function of up to MAX_COORDINATES points.

#ifndef ANIM_CURVE_H
#define ANIM_CURVE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/algorithm.h"
#include "xcore/impl/assert.h"
#include "anim/skateranim.h"
namespace Anim {

/// Piecewise linear curve through up to MAX_COORDINATES points inserted in ascending x order: Get
/// interpolates the y of an x (the end points' y outside them), GetFromY the x of a y. Behaviour content
/// (FilterMotionGraphIntent) builds its ramps with it.
class Curve
{
    static const int MAX_COORDINATES = 10;
    float mX[MAX_COORDINATES];
    float mY[MAX_COORDINATES];
    int mNbCoords;
    float mScale;

public:
    Curve(const Curve &);

    // 0x82FE5670
    // The default argument is a reconstruction: the PDB lists Curve's compiler-generated
    // __dflt_ctor_closure (a default constructor with default arguments), and 1.0f is the scale
    // FilterMotionGraphIntent's Curve member is constructed with.
    Curve(float scale = 1.0f)
    : mScale(scale),
      mNbCoords(0)
    {
    }

    // 0x82FE5698
    virtual ~Curve()
    {
    }

    Curve &operator=(const Curve &);

    // 0x82FE56B0 (#line: the asserts report lines 73 and 74, Get's the lines after, as in the binary)
    void Insert(float x, float y)
    {
#line 73
        XCORE_ASSERT_MSG(mNbCoords <= 0 || x > mX[mNbCoords - 1], "Anim::Curve: trying to add a point that is not ordered");
        XCORE_ASSERT_MSG(mNbCoords < MAX_COORDINATES, "Anim::Curve: trying to insert on a full curve");
        mX[mNbCoords] = x;
        mY[mNbCoords++] = y;
    }

    // 0x83048688
    float Get(float x) const
    {
        XCORE_ASSERT_MSG(mNbCoords > 1, "Anim::Curve: trying to use an incomplete curve");

        // First point at or after x. The x coordinates are compared as ints, which orders them like
        // floats as long as they are not negative.
        const int *const xBegin = reinterpret_cast<const int *>(mX);
        const int *const xEnd = reinterpret_cast<const int *>(&mX[mNbCoords - 1]) + 1;
        const int *const xIt = eastl::lower_bound(xBegin, xEnd, *reinterpret_cast<const int *>(&x));

        if (xIt == xBegin)
        {
            // At or before the first point.
            XCORE_ASSERT(mX[0] >= x);
            return mY[0];
        }
        else if (xIt == xEnd)
        {
            XCORE_ASSERT(x >= mX[mNbCoords-1]);
            return mY[mNbCoords - 1];
        }
        else
        {
            const int i = xIt - xBegin;
            XCORE_ASSERT(mX[i] >= x && mX[i-1] < x);
            const float dx = mX[i] - mX[i - 1];
            XCORE_ASSERT_MSG(dx != 0.0f, "Curve::Get - Division by 0");
            const float slope = (mY[i] - mY[i - 1]) / dx;
            return slope * (x - mX[i - 1]) + mY[i - 1];
        }
    }

    float GetFromY(float y) const;

    float GetMinX() const;

    float GetMaxX() const;

    float GetScale() const;

    void SetScale(float);

    int GetSize() const;

    void GetCoord(int, float &, float &) const;

    void SetCoord(int, float, float);
};

} // namespace Anim

#endif // ANIM_CURVE_H
