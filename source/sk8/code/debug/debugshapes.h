// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The debug overlay's shapes: lines, spheres, boxes, arrows, text and the other primitives it
/// draws, each a pooled object that lives for a number of frames and serializes its parameters
/// (Shape::Serialize) so a recorded frame can be drawn again (Shape::DrawAll).

#ifndef DEBUG_DEBUGSHAPES_H
#define DEBUG_DEBUGSHAPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "dataman/dataprovider.h"
#include "render/debugdraw.h"
#include "render/simpledraw.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/SmallObject.h"
#include "util/ptrutil.h"

#include <string.h>

namespace Sk8 {
namespace Debug {

/// The kinds of debug shape: the tag written before each shape's parameters when it is
/// serialized, and the class that draws them.
enum eDebugShapeType
{
    kDebugShape_Begin = 0,
    kDebugShape_Line3D = 0,
    kDebugShape_Line2D = 1,
    kDebugShape_Sphere = 2,
    kDebugShape_QuarterSphere = 3,
    kDebugShape_Circle = 4,
    kDebugShape_Box = 5,
    kDebugShape_NonUniformBox = 6,
    kDebugShape_Rectangle = 7,
    kDebugShape_Arrow = 8,
    kDebugShape_Cylinder = 9,
    kDebugShape_Capsule = 10,
    kDebugShape_Triangle = 11,
    kDebugShape_Axes = 12,
    kDebugShape_Text3D = 13,
    kDebugShape_Text2D = 14,
    kDebugShape_Text2DOutlined = 15,
    kDebugShape_Line3D_Screen_01 = 16,
    kDebugShape_Triangle3D_Screen_01 = 17,
    kDebugShape_NumDebugShapes = 18,
};

/// Base of the debug shapes: the frames the shape has left to live, the task that added it, and
/// its type, which Serialize writes before the derived shape's parameters.
class Shape
{
public:
    enum
    {
        LIFE_INFINITE = 2147483647,
    };

    Shape(eDebugShapeType shapetype, int life)
    : mInitialLife(life),
      mCurrentLife(life),
      mShapeType(shapetype)
    {
    }

    virtual ~Shape()
    {
    }

    void SetTask(const void *task)
    {
        mTask = task;
    }

    float GetLifeFraction();

    /**
      \brief Counts one frame off the shape's life.
      \return True when the shape still had life left before this frame.
    */
    bool Update()
    {
        return mCurrentLife-- > 0;
    }

    const void *GetTask() const
    {
        return mTask;
    }

    eDebugShapeType GetShapeType() const
    {
        return mShapeType;
    }

    void Kill()
    {
        mCurrentLife = 0;
    }

    /**
      \brief Writes the shape's type, then its parameters, into a data provider.
      \param dp  The data provider receiving the frame's shapes.
    */
    void Serialize(DataSystem::DataProvider *dp) const
    {
        dp->SubmitValue(mShapeType);
        SerializeImp(dp);
    }

    static void InitAll();

    static void DrawAll(const void *begin, const void *end);

protected:
    virtual void SerializeImp(DataSystem::DataProvider *dp) const = 0;

private:
    const void *mTask;
    int mInitialLife;
    int mCurrentLife;
    eDebugShapeType mShapeType;
};

//
// The shapes' parameters (one struct can serve several shapes).
//

/// A line from mStart to mEnd (Line3D, Line2D, Line3D_Screen_01).
struct LineInfo
{
    rw::math::vpu::Vector4 mStart;
    rw::math::vpu::Vector4 mEnd;
    xcore::tRGBA mColour;

    LineInfo(const rw::math::vpu::Vector4 &start, const rw::math::vpu::Vector4 &end, xcore::tRGBA colour)
    : mStart(start),
      mEnd(end),
      mColour(colour)
    {
    }
};

/// A sphere, quarter sphere or circle of mRadius placed by mMat (Sphere, QuarterSphere, Circle).
struct SphereInfo
{
    rw::math::vpu::Matrix44 mMat;
    xcore::tRGBA mWireColour;
    xcore::tRGBA mFlatColour;
    float mRadius;

    SphereInfo(const rw::math::vpu::Matrix44 &mat, float radius, xcore::tRGBA wire, xcore::tRGBA flat)
    : mMat(mat),
      mWireColour(wire),
      mFlatColour(flat),
      mRadius(radius)
    {
    }
};

/// A box of mSize placed by mMat (Box).
struct BoxInfo
{
    rw::math::vpu::Matrix44 mMat;
    rw::math::vpu::Vector3 mSize;
    xcore::tRGBA mWireColour;
    xcore::tRGBA mFlatColour;

    BoxInfo(const rw::math::vpu::Matrix44 &mat, const rw::math::vpu::Vector3 &size, xcore::tRGBA wire, xcore::tRGBA flat)
    : mMat(mat),
      mSize(size),
      mWireColour(wire),
      mFlatColour(flat)
    {
    }
};

/// A box given by its 8 corners (NonUniformBox).
struct NonUniformBoxInfo
{
    rw::math::vpu::Vector3 mVerts[8];
    xcore::tRGBA mWireColour;
    xcore::tRGBA mFlatColour;

    NonUniformBoxInfo(rw::math::vpu::Vector3 verts[8], xcore::tRGBA wire, xcore::tRGBA flat)
    : mWireColour(wire),
      mFlatColour(flat)
    {
        memcpy(mVerts, verts, sizeof(mVerts));
    }
};

/// A screen rectangle as a closed outline of 5 points (Rectangle).
struct RectangleInfo
{
    rw::math::vpu::Vector4 mVerts[5];
    xcore::tRGBA mWireColour;
    xcore::tRGBA mFlatColour;

    RectangleInfo(rw::math::vpu::Vector2 *, xcore::tRGBA, xcore::tRGBA);

    /**
      \brief The rectangle between two opposite corners, at z = 1, w = 1.
      \param topLeft      Top left corner.
      \param bottomRight  Bottom right corner.
      \param wireRGBA     Outline colour.
      \param flatRGBA     Fill colour.
    */
    RectangleInfo(const rw::math::vpu::Vector2 &topLeft, const rw::math::vpu::Vector2 &bottomRight, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA)
    : mWireColour(wireRGBA),
      mFlatColour(flatRGBA)
    {
        // Corners in drawing order, back to the first one to close the outline.
        mVerts[0] = mVerts[4] = rw::math::vpu::Vector4(topLeft.GetX().GetFloat(), topLeft.GetY().GetFloat(), 1.0f, 1.0f);
        mVerts[1] = rw::math::vpu::Vector4(topLeft.GetX().GetFloat(), bottomRight.GetY().GetFloat(), 1.0f, 1.0f);
        mVerts[2] = rw::math::vpu::Vector4(bottomRight.GetX().GetFloat(), bottomRight.GetY().GetFloat(), 1.0f, 1.0f);
        mVerts[3] = rw::math::vpu::Vector4(bottomRight.GetX().GetFloat(), topLeft.GetY().GetFloat(), 1.0f, 1.0f);
    }
};

/// An arrow from mStartPos to mEndPos (Arrow).
struct ArrowInfo
{
    rw::math::vpu::Vector3 mStartPos;
    rw::math::vpu::Vector3 mEndPos;
    xcore::tRGBA mWireRGBA;
    xcore::tRGBA mFlatRGBA;

    ArrowInfo(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA)
    : mStartPos(start),
      mEndPos(end),
      mWireRGBA(wireRGBA),
      mFlatRGBA(flatRGBA)
    {
    }
};

/// A cylinder or capsule of mRadius and mLength placed by mMat (Cylinder, Capsule).
struct CylinderInfo
{
    rw::math::vpu::Matrix44 mMat;
    xcore::tRGBA mWireColour;
    xcore::tRGBA mFlatColour;
    float mRadius;
    float mLength;

    CylinderInfo(const rw::math::vpu::Matrix44 &mat, float radius, float length, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA)
    : mMat(mat),
      mWireColour(wireRGBA),
      mFlatColour(flatRGBA),
      mRadius(radius),
      mLength(length)
    {
    }
};

/// The three axes of a matrix as lines from its position (Axes).
struct AxesInfo
{
    rw::math::vpu::Vector4 mLines[6];

    /**
      \brief The x, y and z axis lines of a matrix: each pair of points runs from the matrix
             position to the position plus the axis scaled by axisLength.
      \param mtx         The matrix.
      \param axisLength  Length the axes are scaled by.
    */
    AxesInfo(const rw::math::vpu::Matrix44 &mtx, float axisLength)
    {
        const rw::math::vpu::Vector3 pos(mtx.Pos());

        mLines[0] = rw::math::vpu::Vector4(pos, 1.0f);
        mLines[1] = rw::math::vpu::Vector4(pos + rw::math::vpu::Vector3(mtx.XAxis()) * axisLength, 1.0f);
        mLines[2] = rw::math::vpu::Vector4(pos, 1.0f);
        mLines[3] = rw::math::vpu::Vector4(pos + rw::math::vpu::Vector3(mtx.YAxis()) * axisLength, 1.0f);
        mLines[4] = rw::math::vpu::Vector4(pos, 1.0f);
        mLines[5] = rw::math::vpu::Vector4(pos + rw::math::vpu::Vector3(mtx.ZAxis()) * axisLength, 1.0f);
    }
};

/// Text at a world position, hidden beyond mCullDistance (Text3D).
struct Text3DInfo
{
    rw::math::vpu::Vector4 mPos;
    float mCullDistance;
    xcore::tRGBA mColour;
    char mText[128];

    Text3DInfo(const rw::math::vpu::Vector4 &pos, float cullDist, xcore::tRGBA rgba, const char *text)
    : mPos(pos),
      mCullDistance(cullDist),
      mColour(rgba)
    {
        rw::core::stdc::StringnCopy(mText, text, sizeof(mText));
        mText[sizeof(mText) - 1] = '\0';
    }
};

/// Text at a screen position, optionally shadowed and scaled (Text2D).
struct Text2DInfo
{
    float mX;
    float mY;
    xcore::tRGBA mColour;
    bool mShadow;
    float mScale;
    char mText[128];

    Text2DInfo(int x, int y, xcore::tRGBA rgba, bool shadow, float scale, const char *text)
    : mX(static_cast<float>(x)),
      mY(static_cast<float>(y)),
      mColour(rgba),
      mShadow(shadow),
      mScale(scale)
    {
        rw::core::stdc::StringnCopy(mText, text, sizeof(mText));
        mText[sizeof(mText) - 1] = '\0';
    }
};

/// Outlined text at a screen position (Text2DOutlined).
struct Text2DOutlinedInfo
{
    float mX;
    float mY;
    xcore::tRGBA mTextColor;
    xcore::tRGBA mOutlineColor;
    char mText[128];

    Text2DOutlinedInfo(int x, int y, xcore::tRGBA textColor, xcore::tRGBA outlineColor, const char *text)
    : mX(static_cast<float>(x)),
      mY(static_cast<float>(y)),
      mTextColor(textColor),
      mOutlineColor(outlineColor)
    {
        rw::core::stdc::StringnCopy(mText, text, sizeof(mText));
        mText[sizeof(mText) - 1] = '\0';
    }
};

/// A triangle (Triangle, Triangle3D_Screen_01); mRadius rounds its edges.
struct TriangleInfo
{
    rw::math::vpu::Vector3 mP1;
    rw::math::vpu::Vector3 mP2;
    rw::math::vpu::Vector3 mP3;
    float mRadius;
    xcore::tRGBA mWireRGBA;
    xcore::tRGBA mFlatRGBA;

    TriangleInfo(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA)
    : mP1(p1),
      mP2(p2),
      mP3(p3),
      mRadius(radius),
      mWireRGBA(wireRGBA),
      mFlatRGBA(flatRGBA)
    {
    }
};

//
// The shapes. Each one is declared on one line by DEBUG_SHAPE_CLASS (the PDB puts every inline
// member of a shape class on the same line). A shape holds its parameters (Data), is allocated
// from its own SmallObject pool, serializes its parameters after its type, and draws parameters
// read back from a serialized frame (DrawFromPtr). Init and Draw are in DebugShapes.cpp.
//

/// Declares the shape class NAME with parameters DATA and type kDebugShape_NAME.
#define DEBUG_SHAPE_CLASS(NAME, DATA) \
    class NAME : public Shape, public SmallObject<NAME> \
    { \
        typedef SmallObjectAllocator<NAME> Allocator; \
        typedef SingletonHolder<SmallObjectAllocator<NAME>, DynamicMemorySingletonTypeTraits<SmallObjectAllocator<NAME> > > TheAllocator; \
        typedef DATA Data; \
    public: \
        static void Init(); \
        static void Draw(const DATA &data); \
        static void DrawFromPtr(const void *&ptr) { Draw(*PtrUtil::GetPtr<Data>(ptr, 1)); } \
        NAME(const DATA &data, int life) : Shape(kDebugShape_##NAME, life), mData(data) {} \
    private: \
        virtual void SerializeImp(DataSystem::DataProvider *dp) const { dp->SubmitValue(mData); } \
        DATA mData; \
    };

DEBUG_SHAPE_CLASS(Line3D, LineInfo)                     // line in the game view
DEBUG_SHAPE_CLASS(Line2D, LineInfo)                     // line in screen space
DEBUG_SHAPE_CLASS(Sphere, SphereInfo)
DEBUG_SHAPE_CLASS(QuarterSphere, SphereInfo)
DEBUG_SHAPE_CLASS(Circle, SphereInfo)
DEBUG_SHAPE_CLASS(Box, BoxInfo)
DEBUG_SHAPE_CLASS(NonUniformBox, NonUniformBoxInfo)
DEBUG_SHAPE_CLASS(Rectangle, RectangleInfo)
DEBUG_SHAPE_CLASS(Arrow, ArrowInfo)
DEBUG_SHAPE_CLASS(Cylinder, CylinderInfo)
DEBUG_SHAPE_CLASS(Capsule, CylinderInfo)
DEBUG_SHAPE_CLASS(Axes, AxesInfo)
DEBUG_SHAPE_CLASS(Text3D, Text3DInfo)
DEBUG_SHAPE_CLASS(Text2D, Text2DInfo)
DEBUG_SHAPE_CLASS(Text2DOutlined, Text2DOutlinedInfo)
DEBUG_SHAPE_CLASS(Triangle, TriangleInfo)
DEBUG_SHAPE_CLASS(Line3D_Screen_01, LineInfo)
DEBUG_SHAPE_CLASS(Triangle3D_Screen_01, TriangleInfo)

#undef DEBUG_SHAPE_CLASS

} // namespace Debug
} // namespace Sk8

#endif // DEBUG_DEBUGSHAPES_H
