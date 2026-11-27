// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::Rectangle, the integer rectangle of the blend filter: construction,
/// edges and size, and clipping of points and rectangles to a rectangle.
///
/// The asserts pass __LINE__: the inline members sit on their lines of the original header (the
/// PDB's), so the line numbers are the ones the game passes. The copy constructor, destructor,
/// assignment, comparisons, Expand and ClipCorrelatedRectangles are in rectangle.cpp.

#ifndef SOURCE_FILTER_MODULES_BLEND_PRIVATE_RECTANGLE_H
#define SOURCE_FILTER_MODULES_BLEND_PRIVATE_RECTANGLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "rw/math/fpu/scalar.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// An axis-aligned rectangle of pixels (16 bytes). The minimum edges are inside the rectangle, the
/// maximum edges one past its last column and row, so the width is mMaxX - mMinX and a rectangle
/// with equal edges is empty.
class Rectangle
{
    int mMinX;
    int mMaxX;
    int mMinY;
    int mMaxY;

public:
    Rectangle(const Rectangle &other);

    Rectangle(int x, int y, unsigned int width, unsigned int height);

    Rectangle();

    ~Rectangle();

    Rectangle &operator=(const Rectangle &other);

    bool operator==(const Rectangle &other) const;

    bool operator!=(const Rectangle &other) const;

    int Left() const;

    int Right() const;

    int Top() const;

    int Bottom() const;

    int X() const;

    int Y() const;

    unsigned int Width() const;

    unsigned int Height() const;

    void SetRect(int x, int y, unsigned int width, unsigned int height);

    void SetBounds(int minX, int maxX, int minY, int maxY);

    void Expand(const Rectangle &other);

    static unsigned int ClipCorrelatedRectangles(unsigned int numRects, Rectangle *rects, const Rectangle *bounds);

    void ClipPoint(int &x, int &y) const;

    void ClipToRectangle(const Rectangle &refRect);
};












/**
  \brief Constructs an empty rectangle at the origin.
*/
// 0x83449978
inline Rectangle::Rectangle()
: mMinX(0),
  mMaxX(0),
  mMinY(0),
  mMaxY(0)
{
}





/**
  \brief Constructs a rectangle from its top-left corner and its size.
  \param x       The left edge.
  \param y       The top edge.
  \param width   The width in pixels.
  \param height  The height in pixels.
*/
// 0x83449990
inline Rectangle::Rectangle(int x, int y, unsigned int width, unsigned int height)
: mMinX(x),
  mMaxX(x + width),
  mMinY(y),
  mMaxY(y + height)
{
}





/**
  \brief Sets the rectangle from its top-left corner and its size.
  \param x       The left edge.
  \param y       The top edge.
  \param width   The width in pixels.
  \param height  The height in pixels.
*/
// 0x834499B0
inline void Rectangle::SetRect(int x, int y, unsigned int width, unsigned int height)
{
    mMinX = x;
    mMinY = y;
    mMaxX = x + width;
    mMaxY = y + height;
}



/**
  \brief Sets the rectangle from two x and two y coordinates given in either order: the smaller of
         each pair becomes the minimum edge, the larger the maximum edge.
  \param minX  One x edge.
  \param maxX  The other x edge.
  \param minY  One y edge.
  \param maxY  The other y edge.
*/
// 0x8345E2F0
inline void Rectangle::SetBounds(int minX, int maxX, int minY, int maxY)
{
    mMinX = rw::math::fpu::Min(minX, maxX);
    mMaxX = rw::math::fpu::Max(minX, maxX);
    mMinY = rw::math::fpu::Min(minY, maxY);
    mMaxY = rw::math::fpu::Max(minY, maxY);
}




/**
  \brief Gets the left edge (the minimum x).
*/
// 0x834499D0
inline int Rectangle::Left() const
{
    return mMinX;
}



/**
  \brief Gets the right edge (the maximum x, one past the last column).
*/
// 0x834499D8
inline int Rectangle::Right() const
{
    return mMaxX;
}



/**
  \brief Gets the top edge (the minimum y).
*/
// 0x834499E0
inline int Rectangle::Top() const
{
    return mMinY;
}



/**
  \brief Gets the bottom edge (the maximum y, one past the last row).
*/
// 0x834499E8
inline int Rectangle::Bottom() const
{
    return mMaxY;
}



/**
  \brief Gets the x coordinate of the top-left corner (the left edge).
*/
// 0x834499F0
inline int Rectangle::X() const
{
    return mMinX;
}



/**
  \brief Gets the y coordinate of the top-left corner (the top edge).
*/
// 0x834499F8
inline int Rectangle::Y() const
{
    return mMinY;
}


/**
  \brief Gets the width.
  \return  The width in pixels.
*/
// 0x83449A00
inline unsigned int Rectangle::Width() const
{
    // The edges may be equal (an empty rectangle) but not reversed.
    rwASSERT(mMinX <= mMaxX);
    return mMaxX - mMinX;
}

/**
  \brief Gets the height.
  \return  The height in pixels.
*/
// 0x83449A88
inline unsigned int Rectangle::Height() const
{
    // The edges may be equal (an empty rectangle) but not reversed.
    rwASSERT(mMinY <= mMaxY);
    return mMaxY - mMinY;
}

/**
  \brief Clamps the point (x, y) into the rectangle, its maximum edges included.
*/
// 0x8345E340
inline void Rectangle::ClipPoint(int &x, int &y) const
{
    // The rectangle must be valid: no minimum edge past its maximum edge.
    rwASSERT(Left() <= Right());
    rwASSERT(Top() <= Bottom());
    // A clipped maximum corner may land on the right or bottom edge.
    x = rw::math::fpu::Max(x, Left());
    x = rw::math::fpu::Min(x, Right());
    y = rw::math::fpu::Max(y, Top());
    y = rw::math::fpu::Min(y, Bottom());
}

/**
  \brief Clips the rectangle to refRect: the result is their intersection, empty if they do not overlap.
  \param refRect  The rectangle to clip to.
*/
// 0x8345E468
inline void Rectangle::ClipToRectangle(const Rectangle &refRect)
{
    // Both rectangles must be valid: no minimum edge past its maximum edge.
    rwASSERT(Left() <= Right());
    rwASSERT(Top() <= Bottom());
    rwASSERT(refRect.Left() <= refRect.Right());
    rwASSERT(refRect.Top() <= refRect.Bottom());
    // Clamping both corners into refRect gives the intersection (an empty one on an edge of refRect).
    refRect.ClipPoint(mMinX, mMinY);
    refRect.ClipPoint(mMaxX, mMaxY);
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // SOURCE_FILTER_MODULES_BLEND_PRIVATE_RECTANGLE_H
