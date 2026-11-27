// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::Rectangle: the out-of-line members (copy, compare, Expand) and
/// ClipCorrelatedRectangles, which clips a set of rectangles that move together.

#include "private_rectangle.h"

namespace {

/**
  \brief Rounds to the nearest integer (halves rounded up).
  \param num  The value to round.
  \return     The rounded value.
*/
// 0x8345EC38
int Round(const float &num)
{
    return static_cast<int>(rw::math::fpu::Round(num));
}

}

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Clips each rectangle to its bounds and scales the other rectangles with it: when an edge of
         rects[i] is moved in to bounds[i], every other rectangle's same edge moves by the same
         fraction of its own size, so the rectangles stay correlated (e.g. a detail rectangle and the
         base rectangle it maps to).
  \param numRects  The number of rectangles (and of bounds).
  \param rects     The rectangles, clipped in place.
  \param bounds    The bounds of each rectangle.
  \return          The number of rectangles that lie inside their bounds after clipping.
*/
// 0x8345EC98
unsigned int Rectangle::ClipCorrelatedRectangles(unsigned int numRects, Rectangle *rects, const Rectangle *bounds)
{
    unsigned int numInside = 0;

    for (unsigned int i = 0; i < numRects; ++i)
    {
        Rectangle &rect = rects[i];
        const Rectangle &bound = bounds[i];

        if (rect.Left() < bound.Left())
        {
            // The fraction of the width cut off on the left.
            float scale = (static_cast<float>(bound.Left()) - static_cast<float>(rect.Left())) / rect.Width();

            for (unsigned int j = 0; j < numRects; ++j)
            {
                if (j != i)
                {
                    Rectangle &other = rects[j];
                    int left = Round(other.Left() + other.Width() * scale);

                    other.SetBounds(left, other.mMaxX, other.mMinY, other.mMaxY);
                }
            }

            rect.SetBounds(bound.Left(), rect.mMaxX, rect.mMinY, rect.mMaxY);
        }

        if (rect.Right() > bound.Right())
        {
            // The fraction of the width cut off on the right.
            float scale = (static_cast<float>(rect.Right()) - static_cast<float>(bound.Right())) / rect.Width();

            for (unsigned int j = 0; j < numRects; ++j)
            {
                if (j != i)
                {
                    Rectangle &other = rects[j];
                    int right = Round(other.Right() - other.Width() * scale);

                    other.SetBounds(other.mMinX, right, other.mMinY, other.mMaxY);
                }
            }

            rect.SetBounds(rect.mMinX, bound.Right(), rect.mMinY, rect.mMaxY);
        }

        if (rect.Top() < bound.Top())
        {
            // The fraction of the height cut off at the top.
            float scale = (static_cast<float>(bound.Top()) - static_cast<float>(rect.Top())) / rect.Height();

            for (unsigned int j = 0; j < numRects; ++j)
            {
                if (j != i)
                {
                    Rectangle &other = rects[j];
                    int top = Round(other.Top() + other.Height() * scale);

                    other.SetBounds(other.mMinX, other.mMaxX, top, other.mMaxY);
                }
            }

            rect.SetBounds(rect.mMinX, rect.mMaxX, bound.Top(), rect.mMaxY);
        }

        if (rect.Bottom() > bound.Bottom())
        {
            // The fraction of the height cut off at the bottom.
            float scale = (static_cast<float>(rect.Bottom()) - static_cast<float>(bound.Bottom())) / rect.Height();

            for (unsigned int j = 0; j < numRects; ++j)
            {
                if (j != i)
                {
                    Rectangle &other = rects[j];
                    int bottom = Round(other.Bottom() - other.Height() * scale);

                    other.SetBounds(other.mMinX, other.mMaxX, other.mMinY, bottom);
                }
            }

            rect.SetBounds(rect.mMinX, rect.mMaxX, rect.mMinY, bound.Bottom());
        }

        if (rect.Left() >= bound.Left() && rect.Right() <= bound.Right() && rect.Top() >= bound.Top() && rect.Bottom() <= bound.Bottom())
            ++numInside;
    }

    return numInside;
}

/**
  \brief Copy constructor.
*/
// 0x8344A970
Rectangle::Rectangle(const Rectangle &other)
: mMinX(other.mMinX),
  mMaxX(other.mMaxX),
  mMinY(other.mMinY),
  mMaxY(other.mMaxY)
{
}

/**
  \brief Destructor.
*/
// 0x8344A998
Rectangle::~Rectangle()
{
}

/**
  \brief Copies another rectangle.
*/
// 0x8344A9A0
Rectangle &Rectangle::operator=(const Rectangle &other)
{
    if (&other != this)
    {
        mMinX = other.mMinX;
        mMaxX = other.mMaxX;
        mMinY = other.mMinY;
        mMaxY = other.mMaxY;
    }
    return *this;
}

/**
  \brief Tests whether two rectangles have the same edges.
*/
// 0x8344A9D0
bool Rectangle::operator==(const Rectangle &other) const
{
    return mMinX == other.mMinX && mMaxX == other.mMaxX && mMinY == other.mMinY && mMaxY == other.mMaxY;
}

/**
  \brief Tests whether two rectangles differ in any edge.
*/
// 0x8344AA20
bool Rectangle::operator!=(const Rectangle &other) const
{
    return mMinX != other.mMinX || mMaxX != other.mMaxX || mMinY != other.mMinY || mMaxY != other.mMaxY;
}

/**
  \brief Grows the rectangle to the union of itself and other (their bounding rectangle).
  \param other  The rectangle to include.
*/
// 0x8345F5C8
void Rectangle::Expand(const Rectangle &other)
{
    mMinX = rw::math::fpu::Min(mMinX, other.mMinX);
    mMaxX = rw::math::fpu::Max(mMaxX, other.mMaxX);
    mMinY = rw::math::fpu::Min(mMinY, other.mMinY);
    mMaxY = rw::math::fpu::Max(mMaxY, other.mMaxY);
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
