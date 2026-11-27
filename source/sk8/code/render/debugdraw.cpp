// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Debug drawing primitives (boxes, spheres, tubes, capsules, arrows, triangles, 2D and 3D text) and the
/// unit shapes they are built from.

#include "debugdraw.h"

#include "graphicsman.h"
#include "renderman.h"
#include "RenderView.h"
#include "simpledraw.h"
#include "render/font/font.h"
#include "scaffold/core/math/math.h"

#include <stdio.h>
#include <string.h>
#include <xboxmath.h>

namespace Sk8 {
namespace Render {
namespace Debug {

enum
{
    kMax3DTextLength = 128,             ///< Size of the Text3D format buffer.

    kSphereRings = 6,                   ///< Rings of the unit sphere between its poles.
    kHemiSphereRings = 2,               ///< Rings of the unit hemisphere below its pole.
    kQuarterSphereRings = 5,            ///< Rings of the unit quarter sphere.
    kQuarterSphereRingVerts = 7,        ///< Vertices per quarter sphere ring.
    kSegments = 12,                     ///< Vertices around each ring, circle, tube and cone.

    kNumSphereIndices = 432,
    kNumQuarterSphereIndices = 216,
    kNumTubeIndices = 72,
    kNumConeIndices = 36,
    kNumHemiSphereIndices = 180
};

// The hemisphere's normals are its vertices (a unit shape centred on the origin).
rw::math::vpu::Vector4 *kUnitHemiSphereNormals = kUnitHemiSphereVerts;
unsigned int kUnitBoxIndices[36] = {
    0, 1, 2, 2, 3, 0,
    4, 5, 6, 6, 7, 4,
    8, 9, 10, 10, 11, 8,
    12, 13, 14, 14, 15, 12,
    16, 17, 18, 18, 19, 16,
    20, 21, 22, 22, 23, 20
};
unsigned int kUnitLineBoxIndices[24] = {
    0, 1, 1, 2, 2, 3, 3, 0,
    4, 5, 5, 6, 6, 7, 7, 4,
    0, 4, 1, 5, 2, 6, 3, 7
};
Sk8::Render::cFont *kDebugFont;
unsigned int kUnitConeIndices[36];
unsigned int kUnitTubeIndices[72];
unsigned int kUnitHemiSphereIndices[180];
unsigned int kUnitQuarterSphereIndices[216];
unsigned int kUnitSphereIndices[432];
rw::math::vpu::Vector4 *kUnitSphereNormals;
rw::math::vpu::Vector4 *kUnitQuarterSphereNormals;
rw::math::vpu::Vector4 kUnitSphereVerts[74];
rw::math::vpu::Vector4 kUnitQuarterSphereVerts[38];
rw::math::vpu::Vector4 kUnitHemiSphereVerts[37];
rw::math::vpu::Vector4 kUnitCircleWireVerts[13];
rw::math::vpu::Vector4 kUnitCircleFlatVerts[14];
rw::math::vpu::Vector4 kUnitTubeVerts[24];
rw::math::vpu::Vector4 kUnitTubeNormals[24];
rw::math::vpu::Vector4 kUnitConeVerts[24];

/**
  \brief A line between two points.
  \param start  Start point.
  \param end    End point.
  \param c      Colour.
*/
// 0x82F29AE0
Line::Line(const rw::math::vpu::Vector4 &start, const rw::math::vpu::Vector4 &end, const xcore::tRGBA c)
: mLine(start, end, c)
{
}

/**
  \brief The unit box scaled by size and transformed by m.
  \param m     Transform.
  \param size  Scale along the x, y and z axes of m.
  \param c     Colour.
*/
// 0x82F29B40
FlatBox::FlatBox(const rw::math::vpu::Matrix44 &m, const rw::math::vpu::Vector3 &size, const xcore::tRGBA c)
: mBox(24, kUnitBoxVerts, 36, kUnitBoxIndices, kUnitBoxNormals, c)
{
    mBox.SetModelMatrix(rw::math::vpu::Matrix44(m.XAxis() * size.GetX(), m.YAxis() * size.GetY(), m.ZAxis() * size.GetZ(), m.WAxis()));
}

/**
  \brief The outline of the unit box scaled by size and transformed by m.
  \param m     Transform.
  \param size  Scale along the x, y and z axes of m.
  \param c     Colour.
*/
// 0x82F29C70
WireBox::WireBox(const rw::math::vpu::Matrix44 &m, const rw::math::vpu::Vector3 &size, const xcore::tRGBA c)
: mBox(8, kUnitLineBoxVerts, 24, kUnitLineBoxIndices, c)
{
    mBox.SetModelMatrix(rw::math::vpu::Matrix44(m.XAxis() * size.GetX(), m.YAxis() * size.GetY(), m.ZAxis() * size.GetZ(), m.WAxis()));
}

/**
  \brief A box from its eight corners (in the kUnitLineBoxVerts order), four vertices per face; the
         normals are the unit box's.
  \param verts  The eight corners.
  \param c      Colour.
*/
// 0x82F29D98
NonUniformFlatBox::NonUniformFlatBox(const rw::math::vpu::Vector3 *verts, const xcore::tRGBA c)
: mBox(24, mVerts, 36, kUnitBoxIndices, kUnitBoxNormals, c)
{
    mVerts[0] = rw::math::vpu::Vector4(verts[0], 1.0f);
    mVerts[1] = rw::math::vpu::Vector4(verts[1], 1.0f);
    mVerts[2] = rw::math::vpu::Vector4(verts[2], 1.0f);
    mVerts[3] = rw::math::vpu::Vector4(verts[3], 1.0f);

    mVerts[4] = rw::math::vpu::Vector4(verts[3], 1.0f);
    mVerts[5] = rw::math::vpu::Vector4(verts[2], 1.0f);
    mVerts[6] = rw::math::vpu::Vector4(verts[6], 1.0f);
    mVerts[7] = rw::math::vpu::Vector4(verts[7], 1.0f);

    mVerts[8] = rw::math::vpu::Vector4(verts[7], 1.0f);
    mVerts[9] = rw::math::vpu::Vector4(verts[6], 1.0f);
    mVerts[10] = rw::math::vpu::Vector4(verts[5], 1.0f);
    mVerts[11] = rw::math::vpu::Vector4(verts[4], 1.0f);

    mVerts[12] = rw::math::vpu::Vector4(verts[4], 1.0f);
    mVerts[13] = rw::math::vpu::Vector4(verts[5], 1.0f);
    mVerts[14] = rw::math::vpu::Vector4(verts[1], 1.0f);
    mVerts[15] = rw::math::vpu::Vector4(verts[0], 1.0f);

    mVerts[16] = rw::math::vpu::Vector4(verts[7], 1.0f);
    mVerts[17] = rw::math::vpu::Vector4(verts[4], 1.0f);
    mVerts[18] = rw::math::vpu::Vector4(verts[0], 1.0f);
    mVerts[19] = rw::math::vpu::Vector4(verts[3], 1.0f);

    mVerts[20] = rw::math::vpu::Vector4(verts[5], 1.0f);
    mVerts[21] = rw::math::vpu::Vector4(verts[6], 1.0f);
    mVerts[22] = rw::math::vpu::Vector4(verts[2], 1.0f);
    mVerts[23] = rw::math::vpu::Vector4(verts[1], 1.0f);
}

/**
  \brief The outline of a box from its eight corners (in the kUnitBoxVerts face order, reordered to the
         kUnitLineBoxVerts order).
  \param verts  The eight corners.
  \param c      Colour.
*/
// 0x82F2A1F8
NonUniformWireBox::NonUniformWireBox(const rw::math::vpu::Vector3 *verts, const xcore::tRGBA c)
: mBox(8, mVerts, 24, kUnitLineBoxIndices, c)
{
    mVerts[0] = rw::math::vpu::Vector4(verts[0], 1.0f);
    mVerts[1] = rw::math::vpu::Vector4(verts[3], 1.0f);
    mVerts[2] = rw::math::vpu::Vector4(verts[2], 1.0f);
    mVerts[3] = rw::math::vpu::Vector4(verts[1], 1.0f);
    mVerts[4] = rw::math::vpu::Vector4(verts[4], 1.0f);
    mVerts[5] = rw::math::vpu::Vector4(verts[7], 1.0f);
    mVerts[6] = rw::math::vpu::Vector4(verts[6], 1.0f);
    mVerts[7] = rw::math::vpu::Vector4(verts[5], 1.0f);
}

/**
  \brief The unit sphere scaled by radius and transformed by m.
  \param m       Transform.
  \param radius  Radius.
  \param c       Colour.
*/
// 0x82F2A3C8
FlatSphere::FlatSphere(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c)
: mSphere(74, kUnitSphereVerts, 432, kUnitSphereIndices, kUnitSphereNormals, c)
{
    mSphere.SetModelMatrix(rw::math::vpu::Matrix44(m.XAxis() * radius, m.YAxis() * radius, m.ZAxis() * radius, m.WAxis()));
}

/**
  \brief The edges of the unit sphere scaled by radius and transformed by m.
  \param m       Transform.
  \param radius  Radius.
  \param c       Colour.
*/
// 0x82F2A580
WireSphere::WireSphere(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c)
: mSphere(74, kUnitSphereVerts, 432, kUnitSphereIndices, c)
{
    mSphere.SetModelMatrix(rw::math::vpu::Matrix44(m.XAxis() * radius, m.YAxis() * radius, m.ZAxis() * radius, m.WAxis()));
}

/**
  \brief The unit quarter sphere scaled by radius and transformed by m.
  \param m       Transform.
  \param radius  Radius.
  \param c       Colour.
*/
// 0x82F2A738
FlatQuarterSphere::FlatQuarterSphere(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c)
: mQuarterSphere(38, kUnitQuarterSphereVerts, 216, kUnitQuarterSphereIndices, kUnitQuarterSphereNormals, c)
{
    mQuarterSphere.SetModelMatrix(rw::math::vpu::Matrix44(m.XAxis() * radius, m.YAxis() * radius, m.ZAxis() * radius, m.WAxis()));
}

/**
  \brief The edges of the unit quarter sphere scaled by radius and transformed by m.
  \param m       Transform.
  \param radius  Radius.
  \param c       Colour.
*/
// 0x82F2A8F0
WireQuarterSphere::WireQuarterSphere(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c)
: mQuarterSphere(38, kUnitQuarterSphereVerts, 216, kUnitQuarterSphereIndices, c)
{
    mQuarterSphere.SetModelMatrix(rw::math::vpu::Matrix44(m.XAxis() * radius, m.YAxis() * radius, m.ZAxis() * radius, m.WAxis()));
}

/**
  \brief The edges of the unit sphere scaled by a radius per axis and transformed by m.
  \param m       Transform.
  \param radius  Radius along the x, y and z axes of m.
  \param c       Colour.
*/
// 0x82F2AAA8
WireEllipsoid::WireEllipsoid(const rw::math::vpu::Matrix44 &m, const rw::math::vpu::Vector3 &radius, const xcore::tRGBA c)
: mEllipsoid(74, kUnitSphereVerts, 432, kUnitSphereIndices, c)
{
    mEllipsoid.SetModelMatrix(rw::math::vpu::Matrix44(m.XAxis() * radius.GetX(), m.YAxis() * radius.GetY(), m.ZAxis() * radius.GetZ(), m.WAxis()));
}

/**
  \brief The unit hemisphere scaled by radius and transformed by m.
  \param m       Transform.
  \param radius  Radius.
  \param c       Colour.
*/
// 0x82F2ABD0
FlatHemisphere::FlatHemisphere(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c)
: mHemisphere(37, kUnitHemiSphereVerts, 180, kUnitHemiSphereIndices, kUnitHemiSphereNormals, c)
{
    mHemisphere.SetModelMatrix(rw::math::vpu::Matrix44(m.XAxis() * radius, m.YAxis() * radius, m.ZAxis() * radius, m.WAxis()));
}

/**
  \brief The edges of the unit hemisphere scaled by radius and transformed by m.
  \param m       Transform.
  \param radius  Radius.
  \param c       Colour.
*/
// 0x82F2AD88
WireHemisphere::WireHemisphere(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c)
: mHemisphere(37, kUnitHemiSphereVerts, 180, kUnitHemiSphereIndices, c)
{
    mHemisphere.SetModelMatrix(rw::math::vpu::Matrix44(m.XAxis() * radius, m.YAxis() * radius, m.ZAxis() * radius, m.WAxis()));
}

/**
  \brief The unit disc (in the xz plane) scaled by radius and transformed by m.
  \param m       Transform.
  \param radius  Radius.
  \param c       Colour.
*/
// 0x82F2AF40
FlatCircle::FlatCircle(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c)
: mCircle(14, kUnitCircleFlatVerts, c)
{
    mCircle.SetModelMatrix(rw::math::vpu::Matrix44(m.XAxis() * radius, m.YAxis() * radius, m.ZAxis() * radius, m.WAxis()));
}

/**
  \brief The unit circle (in the xz plane) scaled by radius and transformed by m.
  \param m       Transform.
  \param radius  Radius.
  \param c       Colour.
*/
// 0x82F2B0E8
WireCircle::WireCircle(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c)
: mCircle(13, kUnitCircleWireVerts, c)
{
    mCircle.SetModelMatrix(rw::math::vpu::Matrix44(m.XAxis() * radius, m.YAxis() * radius, m.ZAxis() * radius, m.WAxis()));
}

/**
  \brief A tube from start to end: the unit tube (along z, length 1, centred on the origin) oriented
         along the line, stretched to its length and centred between the points.
  \param start   Start point.
  \param end     End point.
  \param radius  Radius.
  \param c       Colour.
*/
// 0x82F2B290
FlatTube::FlatTube(const rw::math::vpu::Vector4 &start, const rw::math::vpu::Vector4 &end, const float radius, const xcore::tRGBA c)
: mTube(24, kUnitTubeVerts, 72, kUnitTubeIndices, kUnitTubeNormals, c)
{
    const rw::math::vpu::Vector4 dir = end - start;
    rw::math::vpu::Vector3 lookAt = rw::math::vpu::Normalize(rw::math::vpu::Vector3(dir));
    rw::math::vpu::Matrix33 orientationMtx = Math::Matrix33FromLookAtRoll(lookAt, 0.0f);
    const float length = rw::math::vpu::Magnitude(dir);
    rw::math::vpu::Vector4 centre = start + dir * 0.5f;
    centre.SetW(1.0f);
    mTube.SetModelMatrix(rw::math::vpu::Matrix44(rw::math::vpu::Vector4(orientationMtx.XAxis() * radius, 0.0f),
                                                 rw::math::vpu::Vector4(orientationMtx.YAxis() * radius, 0.0f),
                                                 rw::math::vpu::Vector4(orientationMtx.ZAxis() * length, 0.0f),
                                                 centre));
}

/**
  \brief The unit tube scaled by radius across and length along the z axis of mtx, and transformed by it.
  \param mtx     Transform (the tube runs along its z axis, centred on its origin).
  \param radius  Radius.
  \param length  Length.
  \param c       Colour.
*/
// 0x82F2B630
FlatTube::FlatTube(const rw::math::vpu::Matrix44 &mtx, const float radius, const float length, const xcore::tRGBA c)
: mTube(24, kUnitTubeVerts, 72, kUnitTubeIndices, kUnitTubeNormals, c)
{
    mTube.SetModelMatrix(rw::math::vpu::Matrix44(mtx.XAxis() * radius, mtx.YAxis() * radius, mtx.ZAxis() * length, mtx.WAxis()));
}

/**
  \brief The edges of a tube from start to end (see FlatTube).
  \param start   Start point.
  \param end     End point.
  \param radius  Radius.
  \param c       Colour.
*/
// 0x82F2B800
WireTube::WireTube(const rw::math::vpu::Vector4 &start, const rw::math::vpu::Vector4 &end, const float radius, const xcore::tRGBA c)
: mTube(24, kUnitTubeVerts, 72, kUnitTubeIndices, c)
{
    const rw::math::vpu::Vector4 dir = end - start;
    rw::math::vpu::Vector3 lookAt = rw::math::vpu::Normalize(rw::math::vpu::Vector3(dir));
    rw::math::vpu::Matrix33 orientationMtx = Math::Matrix33FromLookAtRoll(lookAt, 0.0f);
    const float length = rw::math::vpu::Magnitude(dir);
    rw::math::vpu::Vector4 centre = start + dir * 0.5f;
    centre.SetW(1.0f);
    mTube.SetModelMatrix(rw::math::vpu::Matrix44(rw::math::vpu::Vector4(orientationMtx.XAxis() * radius, 0.0f),
                                                 rw::math::vpu::Vector4(orientationMtx.YAxis() * radius, 0.0f),
                                                 rw::math::vpu::Vector4(orientationMtx.ZAxis() * length, 0.0f),
                                                 centre));
}

/**
  \brief The edges of the unit tube scaled by radius across and length along the z axis of mtx.
  \param mtx     Transform (the tube runs along its z axis, centred on its origin).
  \param radius  Radius.
  \param length  Length.
  \param c       Colour.
*/
// 0x82F2BB98
WireTube::WireTube(const rw::math::vpu::Matrix44 &mtx, const float radius, const float length, const xcore::tRGBA c)
: mTube(24, kUnitTubeVerts, 72, kUnitTubeIndices, c)
{
    mTube.SetModelMatrix(rw::math::vpu::Matrix44(mtx.XAxis() * radius, mtx.YAxis() * radius, mtx.ZAxis() * length, mtx.WAxis()));
}

/**
  \brief A capsule from start to end: a tube with a hemisphere on each end, the caps facing away from
         each other.
  \param start   Start point.
  \param end     End point.
  \param radius  Radius.
  \param c       Colour.
*/
// 0x82F2BD60
FlatCapsule::FlatCapsule(const rw::math::vpu::Vector4 &start, const rw::math::vpu::Vector4 &end, const float radius, const xcore::tRGBA c)
: mTube(start, end, radius, c),
      mCap0(rw::math::vpu::GetMatrix44_Identity(), radius, c),
      mCap1(rw::math::vpu::GetMatrix44_Identity(), radius, c)
{
    rw::math::vpu::Vector3 lookAt = rw::math::vpu::Normalize(rw::math::vpu::Vector3(end - start));
    rw::math::vpu::Matrix33 orientationMtx = Math::Matrix33FromLookAtRoll(lookAt, 0.0f);
    rw::math::vpu::Matrix44 capMat0(rw::math::vpu::Vector4(orientationMtx.XAxis(), 0.0f),
                                    rw::math::vpu::Vector4(orientationMtx.YAxis(), 0.0f),
                                    rw::math::vpu::Vector4(orientationMtx.ZAxis(), 0.0f),
                                    end);
    // The start cap is mirrored: x and y swapped, z negated.
    rw::math::vpu::Matrix44 capMat1(rw::math::vpu::Vector4(orientationMtx.YAxis(), 0.0f),
                                    rw::math::vpu::Vector4(orientationMtx.XAxis(), 0.0f),
                                    rw::math::vpu::Vector4(-orientationMtx.ZAxis(), 0.0f),
                                    start);
    mCap0 = FlatHemisphere(capMat0, radius, c);
    mCap1 = FlatHemisphere(capMat1, radius, c);
}

/**
  \brief A capsule along the z axis of mtx: a tube of the given length centred on its origin, with a
         hemisphere on each end.
  \param mtx     Transform.
  \param radius  Radius.
  \param length  Length of the tube between the caps' centres.
  \param c       Colour.
*/
// 0x82F2C0D0
FlatCapsule::FlatCapsule(const rw::math::vpu::Matrix44 &mtx, const float radius, const float length, const xcore::tRGBA c)
: mTube(mtx, radius, length, c),
      mCap0(rw::math::vpu::GetMatrix44_Identity(), radius, c),
      mCap1(rw::math::vpu::GetMatrix44_Identity(), radius, c)
{
    rw::math::vpu::Vector4 halfLength = mtx.ZAxis() * 0.5f * length;
    halfLength.W() = 0.0f;
    {
        rw::math::vpu::Matrix44 capMat0(mtx.XAxis(), mtx.YAxis(), mtx.ZAxis(), mtx.WAxis() + halfLength);
        mCap0 = FlatHemisphere(capMat0, radius, c);
    }
    {
        rw::math::vpu::Matrix44 capMat1(mtx.YAxis(), mtx.XAxis(), -mtx.ZAxis(), mtx.WAxis() - halfLength);
        mCap1 = FlatHemisphere(capMat1, radius, c);
    }
}

/**
  \brief The edges of a capsule from start to end (see FlatCapsule).
  \param start   Start point.
  \param end     End point.
  \param radius  Radius.
  \param c       Colour.
*/
// 0x82F2C3F8
WireCapsule::WireCapsule(const rw::math::vpu::Vector4 &start, const rw::math::vpu::Vector4 &end, const float radius, const xcore::tRGBA c)
: mTube(start, end, radius, c),
      mCap0(rw::math::vpu::GetMatrix44_Identity(), radius, c),
      mCap1(rw::math::vpu::GetMatrix44_Identity(), radius, c)
{
    rw::math::vpu::Vector3 lookAt = rw::math::vpu::Normalize(rw::math::vpu::Vector3(end - start));
    rw::math::vpu::Matrix33 orientationMtx = Math::Matrix33FromLookAtRoll(lookAt, 0.0f);
    rw::math::vpu::Matrix44 capMat0(rw::math::vpu::Vector4(orientationMtx.XAxis(), 0.0f),
                                    rw::math::vpu::Vector4(orientationMtx.YAxis(), 0.0f),
                                    rw::math::vpu::Vector4(orientationMtx.ZAxis(), 0.0f),
                                    end);
    // The start cap is mirrored: x and y swapped, z negated.
    rw::math::vpu::Matrix44 capMat1(rw::math::vpu::Vector4(orientationMtx.YAxis(), 0.0f),
                                    rw::math::vpu::Vector4(orientationMtx.XAxis(), 0.0f),
                                    rw::math::vpu::Vector4(-orientationMtx.ZAxis(), 0.0f),
                                    start);
    mCap0 = WireHemisphere(capMat0, radius, c);
    mCap1 = WireHemisphere(capMat1, radius, c);
}

/**
  \brief The edges of a capsule along the z axis of mtx (see FlatCapsule).
  \param mtx     Transform.
  \param radius  Radius.
  \param length  Length of the tube between the caps' centres.
  \param c       Colour.
*/
// 0x82F2C768
WireCapsule::WireCapsule(const rw::math::vpu::Matrix44 &mtx, const float radius, const float length, const xcore::tRGBA c)
: mTube(mtx, radius, length, c),
      mCap0(rw::math::vpu::GetMatrix44_Identity(), radius, c),
      mCap1(rw::math::vpu::GetMatrix44_Identity(), radius, c)
{
    rw::math::vpu::Vector4 halfLength = mtx.ZAxis() * 0.5f * length;
    halfLength.W() = 0.0f;
    {
        rw::math::vpu::Matrix44 capMat0(mtx.XAxis(), mtx.YAxis(), mtx.ZAxis(), mtx.WAxis() + halfLength);
        mCap0 = WireHemisphere(capMat0, radius, c);
    }
    {
        rw::math::vpu::Matrix44 capMat1(mtx.YAxis(), mtx.XAxis(), -mtx.ZAxis(), mtx.WAxis() - halfLength);
        mCap1 = WireHemisphere(capMat1, radius, c);
    }
}

/**
  \brief A filled arrow from start to end, facing the game camera: a triangular head (the last fifth of
         the arrow) and a shaft of two triangles.
  \param start  Tail.
  \param end    Tip.
  \param c      Colour.
*/
// 0x82F2CA90
FlatArrow::FlatArrow(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, const xcore::tRGBA c)
: mArrow(9, verts, c)
{
    const rw::math::vpu::Vector3 toCamera = rw::math::vpu::Normalize(rw::math::vpu::Vector3(end - GfxMan->GetCamera(CAMERAIDX_GAMEVIEWPORT1).GetViewMatrix().WAxis()));
    const rw::math::vpu::Vector3 dir = end - start;
    const rw::math::vpu::Vector3 side = rw::math::vpu::Cross(toCamera, dir);

    // Head.
    verts[0] = rw::math::vpu::Vector4(end, 1.0f);
    verts[1] = rw::math::vpu::Vector4(end + side * 0.1f + dir * -0.2f, 1.0f);
    verts[2] = rw::math::vpu::Vector4(end + side * -0.1f + dir * -0.2f, 1.0f);
    // Shaft.
    verts[3] = rw::math::vpu::Vector4(end + side * 0.05f + dir * -0.2f, 1.0f);
    verts[4] = verts[6] = rw::math::vpu::Vector4(end + side * -0.05f + dir * -0.2f, 1.0f);
    verts[5] = verts[8] = rw::math::vpu::Vector4(end + side * 0.05f - dir, 1.0f);
    verts[7] = rw::math::vpu::Vector4(end + side * -0.05f - dir, 1.0f);
}

/**
  \brief The outline of an arrow from start to end, facing the game camera (see FlatArrow).
  \param start  Tail.
  \param end    Tip.
  \param c      Colour.
*/
// 0x82F2CEB0
WireArrow::WireArrow(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, const xcore::tRGBA c)
: mArrow(8, verts, c)
{
    const rw::math::vpu::Vector3 toCamera = rw::math::vpu::Normalize(rw::math::vpu::Vector3(end - GfxMan->GetCamera(CAMERAIDX_GAMEVIEWPORT1).GetViewMatrix().WAxis()));
    const rw::math::vpu::Vector3 dir = end - start;
    const rw::math::vpu::Vector3 side = rw::math::vpu::Cross(toCamera, dir);

    verts[0] = verts[7] = rw::math::vpu::Vector4(end, 1.0f);
    verts[1] = rw::math::vpu::Vector4(end + side * 0.1f + dir * -0.2f, 1.0f);
    verts[2] = rw::math::vpu::Vector4(end + side * 0.05f + dir * -0.2f, 1.0f);
    verts[3] = rw::math::vpu::Vector4(end + side * 0.05f - dir, 1.0f);
    verts[4] = rw::math::vpu::Vector4(end + side * -0.05f - dir, 1.0f);
    verts[5] = rw::math::vpu::Vector4(end + side * -0.05f + dir * -0.2f, 1.0f);
    verts[6] = rw::math::vpu::Vector4(end + side * -0.1f + dir * -0.2f, 1.0f);
}

/**
  \brief A triangle; with a radius above 0 a "fat" one: two copies offset along the normal by radius,
         tubes along the edges and spheres on the corners.
  \param p1      First corner.
  \param p2      Second corner.
  \param p3      Third corner.
  \param radius  Thickness, 0 for a flat triangle.
  \param c       Colour.
*/
// 0x82F2D2C8
FlatTriangle::FlatTriangle(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, float radius, const xcore::tRGBA c)
: mTriangle(6, verts, c),
      mTube0(rw::math::vpu::Vector4(p1, 1.0f), rw::math::vpu::Vector4(p2, 1.0f), radius, c),
      mTube1(rw::math::vpu::Vector4(p2, 1.0f), rw::math::vpu::Vector4(p3, 1.0f), radius, c),
      mTube2(rw::math::vpu::Vector4(p3, 1.0f), rw::math::vpu::Vector4(p1, 1.0f), radius, c),
      mSphere0(rw::math::vpu::Matrix44FromTranslation(p1), radius, c),
      mSphere1(rw::math::vpu::Matrix44FromTranslation(p2), radius, c),
      mSphere2(rw::math::vpu::Matrix44FromTranslation(p3), radius, c)
{
    mIsFat = radius > 0.0f;

    const rw::math::vpu::Vector3 offset = Math::NormalizeSafe(rw::math::vpu::Cross(p2 - p1, p3 - p1)) * radius;
    verts[0] = rw::math::vpu::Vector4(p1 + offset, 1.0f);
    verts[1] = rw::math::vpu::Vector4(p2 + offset, 1.0f);
    verts[2] = rw::math::vpu::Vector4(p3 + offset, 1.0f);
    verts[3] = rw::math::vpu::Vector4(p1 - offset, 1.0f);
    verts[4] = rw::math::vpu::Vector4(p2 - offset, 1.0f);
    verts[5] = rw::math::vpu::Vector4(p3 - offset, 1.0f);
}

/**
  \brief The outline of a triangle; with a radius above 0 a "fat" one (see FlatTriangle).
  \param p1      First corner.
  \param p2      Second corner.
  \param p3      Third corner.
  \param radius  Thickness, 0 for a flat triangle.
  \param c       Colour.
*/
// 0x82F2D818
WireTriangle::WireTriangle(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, float radius, const xcore::tRGBA c)
: mTriangle(8, verts, c),
      mTube0(rw::math::vpu::Vector4(p1, 1.0f), rw::math::vpu::Vector4(p2, 1.0f), radius, c),
      mTube1(rw::math::vpu::Vector4(p2, 1.0f), rw::math::vpu::Vector4(p3, 1.0f), radius, c),
      mTube2(rw::math::vpu::Vector4(p3, 1.0f), rw::math::vpu::Vector4(p1, 1.0f), radius, c),
      mSphere0(rw::math::vpu::Matrix44FromTranslation(p1), radius, c),
      mSphere1(rw::math::vpu::Matrix44FromTranslation(p2), radius, c),
      mSphere2(rw::math::vpu::Matrix44FromTranslation(p3), radius, c)
{
    mIsFat = radius > 0.0f;

    // Two closed strips: the triangle offset along the normal by +radius, then by -radius.
    const rw::math::vpu::Vector3 offset = Math::NormalizeSafe(rw::math::vpu::Cross(p2 - p1, p3 - p1)) * radius;
    verts[0] = verts[3] = rw::math::vpu::Vector4(p1 + offset, 1.0f);
    verts[1] = rw::math::vpu::Vector4(p2 + offset, 1.0f);
    verts[2] = rw::math::vpu::Vector4(p3 + offset, 1.0f);
    verts[4] = verts[7] = rw::math::vpu::Vector4(p1 - offset, 1.0f);
    verts[5] = rw::math::vpu::Vector4(p2 - offset, 1.0f);
    verts[6] = rw::math::vpu::Vector4(p3 - offset, 1.0f);
}

/**
  \brief Draws the triangle, and when it is fat its edge tubes and spheres first.
*/
// 0x82F2DD80
void FlatTriangle::Draw()
{
    if (mIsFat)
    {
        mTube0.Draw();
        mTube1.Draw();
        mTube2.Draw();
        mSphere0.Draw();
        mSphere1.Draw();
        mSphere2.Draw();
    }
    mTriangle.Draw();
}

/**
  \brief Draws the outline, and when it is fat its edge tubes and spheres first.
*/
// 0x82F2DE08
void WireTriangle::Draw()
{
    if (mIsFat)
    {
        mTube0.Draw();
        mTube1.Draw();
        mTube2.Draw();
        mSphere0.Draw();
        mSphere1.Draw();
        mSphere2.Draw();
    }
    mTriangle.Draw();
}

/**
  \brief 2D text in the debug font.
  \param x       Screen x.
  \param y       Screen y (of the text's baseline: Draw moves it up 14 pixels).
  \param c       Colour.
  \param shadow  Whether to draw the font's shadow.
  \param scale   Scale on top of the font's current scale.
  \param text    The text (127 characters at most; copied unchecked).
*/
// 0x82EF8EE8
Text::Text(float x, float y, const xcore::tRGBA c, bool shadow, float scale, const char *text)
: mX(x),
      mY(y),
      mColour(c),
      mShadow(shadow),
      mScale(scale)
{
    strcpy(mText, text);
}

/**
  \brief Draws the text with the debug font, then restores the font's scale and turns its shadow off.
*/
// 0x82F3D3D0
void Text::Draw()
{
    const rw::math::vpu::Vector2 oldScale = kDebugFont->GetScale();
    kDebugFont->SetDrawShadow(mShadow);
    kDebugFont->SetColor(mColour);
#if !defined(EA_PLATFORM_XENON)
    // PC: the 1280x720 layout on any render size (ViewCamera::LayoutToScreen).
    // (The size comes from the font's base scale: cFontManager::ScreenFontScale.)
    float x = mX, y = mY - 14.0f, s = 1.0f;
    ViewCamera::LayoutToScreen(&x, &y, &s);
    kDebugFont->SetScale(oldScale * mScale);
    kDebugFont->Text(x, y, 1.0f, mText);
#else
    const rw::math::vpu::Vector2 scale = oldScale * mScale;
    kDebugFont->SetScale(scale);
    kDebugFont->Text(mX, mY - 14.0f, 1.0f, mText);
#endif
    kDebugFont->SetDrawShadow(false);
    kDebugFont->SetScale(oldScale);
}

/**
  \brief 2D text drawn over a copy in the outline colour one pixel to the lower right.
  \param x             Screen x.
  \param y             Screen y (of the text's baseline: Draw moves it up 14 pixels).
  \param textColor     Text colour.
  \param outlineColor  Outline colour.
  \param text          The text (truncated to 127 characters).
*/
// 0x82EF8F38
OutlinedText::OutlinedText(float x, float y, const xcore::tRGBA textColor, const xcore::tRGBA outlineColor, const char *text)
: mX(x),
      mY(y),
      mTextColor(textColor),
      mOutlineColor(outlineColor)
{
    rw::core::stdc::StringnCopy(mText, text, sizeof(mText) - 1);
}

/**
  \brief Draws the outline copy, then the text, with the debug font.
*/
// 0x82F3D608
void OutlinedText::Draw()
{
    // Written as a subtraction of -14 (the binary subtracts the constant -14.0f).
    const float y = mY - -14.0f;
#if !defined(EA_PLATFORM_XENON)
    // PC: the 1280x720 layout on any render size (ViewCamera::LayoutToScreen).
    // (The size comes from the font's base scale: cFontManager::ScreenFontScale.)
    float px = mX, py = y, s = 1.0f;
    ViewCamera::LayoutToScreen(&px, &py, &s);
    kDebugFont->SetColor(mOutlineColor);
    kDebugFont->Text(px + s, py + s, 1.0f, mText);
    kDebugFont->SetColor(mTextColor);
    kDebugFont->Text(px, py, 1.0f, mText);
#else
    kDebugFont->SetColor(mOutlineColor);
    kDebugFont->Text(mX + 1.0f, y + 1.0f, 1.0f, mText);
    kDebugFont->SetColor(mTextColor);
    kDebugFont->Text(mX, y, 1.0f, mText);
#endif
}

/// The unit box (-1 to 1 on each axis), four vertices per face, and the face normals.
rw::math::vpu::Vector4 kUnitBoxVerts[24] = {
    rw::math::vpu::Vector4(-1.0f, -1.0f, -1.0f, 1.0f),
    rw::math::vpu::Vector4(-1.0f, 1.0f, -1.0f, 1.0f),
    rw::math::vpu::Vector4(-1.0f, 1.0f, 1.0f, 1.0f),
    rw::math::vpu::Vector4(-1.0f, -1.0f, 1.0f, 1.0f),

    rw::math::vpu::Vector4(-1.0f, -1.0f, 1.0f, 1.0f),
    rw::math::vpu::Vector4(-1.0f, 1.0f, 1.0f, 1.0f),
    rw::math::vpu::Vector4(1.0f, 1.0f, 1.0f, 1.0f),
    rw::math::vpu::Vector4(1.0f, -1.0f, 1.0f, 1.0f),

    rw::math::vpu::Vector4(1.0f, -1.0f, 1.0f, 1.0f),
    rw::math::vpu::Vector4(1.0f, 1.0f, 1.0f, 1.0f),
    rw::math::vpu::Vector4(1.0f, 1.0f, -1.0f, 1.0f),
    rw::math::vpu::Vector4(1.0f, -1.0f, -1.0f, 1.0f),

    rw::math::vpu::Vector4(1.0f, -1.0f, -1.0f, 1.0f),
    rw::math::vpu::Vector4(1.0f, 1.0f, -1.0f, 1.0f),
    rw::math::vpu::Vector4(-1.0f, 1.0f, -1.0f, 1.0f),
    rw::math::vpu::Vector4(-1.0f, -1.0f, -1.0f, 1.0f),

    rw::math::vpu::Vector4(1.0f, -1.0f, 1.0f, 1.0f),
    rw::math::vpu::Vector4(1.0f, -1.0f, -1.0f, 1.0f),
    rw::math::vpu::Vector4(-1.0f, -1.0f, -1.0f, 1.0f),
    rw::math::vpu::Vector4(-1.0f, -1.0f, 1.0f, 1.0f),

    rw::math::vpu::Vector4(1.0f, 1.0f, -1.0f, 1.0f),
    rw::math::vpu::Vector4(1.0f, 1.0f, 1.0f, 1.0f),
    rw::math::vpu::Vector4(-1.0f, 1.0f, 1.0f, 1.0f),
    rw::math::vpu::Vector4(-1.0f, 1.0f, -1.0f, 1.0f)
};
rw::math::vpu::Vector4 kUnitBoxNormals[24] = {
    rw::math::vpu::Vector4(-1.0f, 0.0f, 0.0f, 0.0f),
    rw::math::vpu::Vector4(-1.0f, 0.0f, 0.0f, 0.0f),
    rw::math::vpu::Vector4(-1.0f, 0.0f, 0.0f, 0.0f),
    rw::math::vpu::Vector4(-1.0f, 0.0f, 0.0f, 0.0f),

    rw::math::vpu::Vector4(0.0f, 0.0f, 1.0f, 0.0f),
    rw::math::vpu::Vector4(0.0f, 0.0f, 1.0f, 0.0f),
    rw::math::vpu::Vector4(0.0f, 0.0f, 1.0f, 0.0f),
    rw::math::vpu::Vector4(0.0f, 0.0f, 1.0f, 0.0f),

    rw::math::vpu::Vector4(1.0f, 0.0f, 0.0f, 0.0f),
    rw::math::vpu::Vector4(1.0f, 0.0f, 0.0f, 0.0f),
    rw::math::vpu::Vector4(1.0f, 0.0f, 0.0f, 0.0f),
    rw::math::vpu::Vector4(1.0f, 0.0f, 0.0f, 0.0f),

    rw::math::vpu::Vector4(0.0f, 0.0f, -1.0f, 0.0f),
    rw::math::vpu::Vector4(0.0f, 0.0f, -1.0f, 0.0f),
    rw::math::vpu::Vector4(0.0f, 0.0f, -1.0f, 0.0f),
    rw::math::vpu::Vector4(0.0f, 0.0f, -1.0f, 0.0f),

    rw::math::vpu::Vector4(0.0f, -1.0f, 0.0f, 0.0f),
    rw::math::vpu::Vector4(0.0f, -1.0f, 0.0f, 0.0f),
    rw::math::vpu::Vector4(0.0f, -1.0f, 0.0f, 0.0f),
    rw::math::vpu::Vector4(0.0f, -1.0f, 0.0f, 0.0f),

    rw::math::vpu::Vector4(0.0f, 1.0f, 0.0f, 0.0f),
    rw::math::vpu::Vector4(0.0f, 1.0f, 0.0f, 0.0f),
    rw::math::vpu::Vector4(0.0f, 1.0f, 0.0f, 0.0f),
    rw::math::vpu::Vector4(0.0f, 1.0f, 0.0f, 0.0f)
};

/// The eight corners of the unit box (for line boxes).
rw::math::vpu::Vector4 kUnitLineBoxVerts[8] = {
    rw::math::vpu::Vector4(-1.0f, -1.0f, -1.0f, 1.0f),
    rw::math::vpu::Vector4(-1.0f, -1.0f, 1.0f, 1.0f),
    rw::math::vpu::Vector4(-1.0f, 1.0f, 1.0f, 1.0f),
    rw::math::vpu::Vector4(-1.0f, 1.0f, -1.0f, 1.0f),
    rw::math::vpu::Vector4(1.0f, -1.0f, -1.0f, 1.0f),
    rw::math::vpu::Vector4(1.0f, -1.0f, 1.0f, 1.0f),
    rw::math::vpu::Vector4(1.0f, 1.0f, 1.0f, 1.0f),
    rw::math::vpu::Vector4(1.0f, 1.0f, -1.0f, 1.0f)
};

/**
  \brief Draws printf-style text at a 3D position in the debug font: projected with the game camera,
         scaled (and faded) from full size at the camera down to nothing at cullDist, and culled beyond
         cullDist (when it is above 0) or behind the camera.
  \param pos        World position.
  \param cullDist   Distance at which the text vanishes, or 0 or less for no culling.
  \param rgba       Colour (its alpha is replaced by the fade).
  \param fmt        Format.
  \param arguments  Format arguments.
*/
// 0x82F3BDD8
#line 711
void Text3D::VDrawText3D(const rw::math::vpu::Vector3 &pos, float cullDist, xcore::tRGBA rgba, const char *fmt, char *arguments) const
{
    rw::math::vpu::Vector4 loc(pos, 1.0f);
    char textString[kMax3DTextLength];

    vsprintf(textString, fmt, arguments);
    const unsigned int length = strlen(textString);

#line 721
    XCORE_ASSERT(length < kMax3DTextLength);
    if (length == 0)
        return;

    loc = loc * GfxMan->GetCamera(CAMERAIDX_GAMEVIEWPORT1).GetViewProjectionMatrix();
    const float z = loc.GetZ();
    if ((cullDist > 0.0f && z > cullDist) || z < 0.0f)
        return;

    // Clip space to screen pixels (y down).
    const float screenX = (static_cast<float>(loc.GetX()) / static_cast<float>(loc.GetW()) + 1.0f) * 0.5f * static_cast<float>(GfxMan->GetScreenWidth());
    const float screenY = (1.0f - (static_cast<float>(loc.GetY()) / static_cast<float>(loc.GetW()) + 1.0f) * 0.5f) * static_cast<float>(GfxMan->GetScreenHeight());

    const rw::math::vpu::Vector2 oldScale = GfxMan->fontMan->GetDebugFont()->GetScale();
    const eCAMERAIDX oldCamera = GfxMan->GetCurrentCameraIndex();
    const xcore::tRGBA oldColour = GfxMan->fontMan->GetDebugFont()->GetColor();
    GfxMan->SetCurrentCameraIndex(CAMERAIDX_ORTHO_SCREENSPACE);

    // 1 at the camera, 0 at cullDist, clamped to [0, 1].
    float scale = z / (cullDist * -1.0f) + 1.0f;
    scale = Math::Fsel(-scale, 0.0f, scale);
    scale = Math::Fsel(1.0f - scale, scale, 1.0f);
    rgba.Alpha() = scale;

    GfxMan->fontMan->GetDebugFont()->SetColor(rgba);
    GfxMan->fontMan->GetDebugFont()->SetScale(scale, scale);
    GfxMan->fontMan->GetDebugFont()->Text(screenX, screenY, z, textString);
    GfxMan->fontMan->GetDebugFont()->SetScale(oldScale);
    GfxMan->fontMan->GetDebugFont()->SetColor(oldColour);
    GfxMan->SetCurrentCameraIndex(oldCamera);
}

/**
  \brief Builds the unit shapes (sphere, quarter sphere, circles, tube, cone, hemisphere) and gets the
         debug font. The shapes' index lists are checked against their sizes.
*/
// 0x82EF8FB0
#line 767
void InitDebugDraw()
{
    kDebugFont = GfxMan->fontMan->GetDebugFont();

    // Sphere: a pole at +y, kSphereRings rings of kSegments vertices, a pole at -y.
    kUnitSphereNormals = kUnitSphereVerts;
    kUnitSphereVerts[0] = rw::math::vpu::Vector4(0.0f, 1.0f, 0.0f, 1.0f);
    for (int ring = 0; ring < kSphereRings; ++ring)
    {
        float phi = (float)(ring + 1) * 0.44879895f;       // pi / 7
        const float cosPhi = rw::math::vpu::Cos(phi);
        const float sinPhi = rw::math::vpu::Sin(phi);
        for (int segment = 0; segment < kSegments; ++segment)
        {
            float theta = (float)segment * 0.5235988f;     // pi / 6
            const float x = rw::math::vpu::Cos(theta) * sinPhi;
            const float z = rw::math::vpu::Sin(theta) * sinPhi;
            kUnitSphereVerts[1 + ring * kSegments + segment] = rw::math::vpu::Vector4(x, cosPhi, z, 1.0f);
        }
    }
    kUnitSphereVerts[73] = rw::math::vpu::Vector4(0.0f, -1.0f, 0.0f, 1.0f);

    // The fans around the poles, then a quad (two triangles) per segment between neighbouring rings.
    int iIndex = 0;
    for (int segment = 1; segment <= kSegments; ++segment)
    {
        kUnitSphereIndices[iIndex++] = 0;
        kUnitSphereIndices[iIndex++] = segment;
        kUnitSphereIndices[iIndex++] = segment % kSegments + 1;
    }
    for (int segment = 1; segment <= kSegments; ++segment)
    {
        kUnitSphereIndices[iIndex++] = 73;
        kUnitSphereIndices[iIndex++] = segment + 60;
        kUnitSphereIndices[iIndex++] = segment % kSegments + 61;
    }
    for (int ringStart = 1; ringStart < 61; ringStart += kSegments)
    {
        const int nextRingStart = ringStart + kSegments;
        for (int segment = 0; segment < kSegments; ++segment)
        {
            const int next = (segment + 1) % kSegments;
            kUnitSphereIndices[iIndex++] = ringStart + segment;
            kUnitSphereIndices[iIndex++] = ringStart + next;
            kUnitSphereIndices[iIndex++] = nextRingStart + next;
            kUnitSphereIndices[iIndex++] = nextRingStart + next;
            kUnitSphereIndices[iIndex++] = ringStart + segment + kSegments;
            kUnitSphereIndices[iIndex++] = ringStart + segment;
        }
    }
#line 841
    XCORE_ASSERT(iIndex == kNumSphereIndices);

    // Quarter sphere: the centre, a pole at +y, kQuarterSphereRings rings of kQuarterSphereRingVerts
    // vertices, a pole at -y.
    kUnitQuarterSphereNormals = kUnitQuarterSphereVerts;
    kUnitQuarterSphereVerts[0] = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f);
    kUnitQuarterSphereVerts[1] = rw::math::vpu::Vector4(0.0f, 1.0f, 0.0f, 1.0f);
    for (int ring = 0; ring < kQuarterSphereRings; ++ring)
    {
        float phi = (float)ring * 0.3926991f;              // pi / 8
        const float cosPhi = rw::math::vpu::Cos(phi);
        for (int vertex = 1; vertex < kQuarterSphereRingVerts + 1; ++vertex)
        {
            float theta = rw::math::fpu::HALF_PI - (float)vertex * 0.3926991f;
            const float z = rw::math::vpu::Cos(theta) * cosPhi;
            const float y = rw::math::vpu::Sin(theta) * cosPhi;
            kUnitQuarterSphereVerts[2 + ring * kQuarterSphereRingVerts + (vertex - 1)] = rw::math::vpu::Vector4(cosPhi, y, z, 1.0f);
        }
    }
    kUnitQuarterSphereVerts[37] = rw::math::vpu::Vector4(0.0f, -1.0f, 0.0f, 1.0f);

    // The quarter sphere's first 24 triangles are listed by hand.
#define QUARTER_TRIANGLE(a, b, c) \
    kUnitQuarterSphereIndices[iIndex++] = a; \
    kUnitQuarterSphereIndices[iIndex++] = b; \
    kUnitQuarterSphereIndices[iIndex++] = c
    iIndex = 0;
    QUARTER_TRIANGLE(1, 1, 2);
    QUARTER_TRIANGLE(1, 2, 3);
    QUARTER_TRIANGLE(1, 3, 4);
    QUARTER_TRIANGLE(1, 4, 5);
    QUARTER_TRIANGLE(7, 3, 2);
    QUARTER_TRIANGLE(7, 4, 3);
    QUARTER_TRIANGLE(7, 5, 4);
    QUARTER_TRIANGLE(7, 6, 5);
    QUARTER_TRIANGLE(0, 1, 2);
    QUARTER_TRIANGLE(0, 2, 3);
    QUARTER_TRIANGLE(0, 3, 4);
    QUARTER_TRIANGLE(0, 4, 5);
    QUARTER_TRIANGLE(0, 5, 6);
    QUARTER_TRIANGLE(0, 6, 7);
    QUARTER_TRIANGLE(0, 7, 8);
    QUARTER_TRIANGLE(0, 7, 9);
    QUARTER_TRIANGLE(0, 1, 6);
    QUARTER_TRIANGLE(0, 5, 6);
    QUARTER_TRIANGLE(0, 9, 10);
    QUARTER_TRIANGLE(0, 13, 14);
    QUARTER_TRIANGLE(0, 17, 18);
    QUARTER_TRIANGLE(0, 21, 22);
    QUARTER_TRIANGLE(0, 25, 26);
    QUARTER_TRIANGLE(0, 31, 30);
#undef QUARTER_TRIANGLE
    // Then strips between rings; ring 0's first triangles are degenerate (shipped behaviour).
    for (int ring = 0; ring < 6; ++ring)
    {
        int lower = 2;
        int upper = ring + 3;
        for (int quad = 0; quad < 4; ++quad)
        {
            kUnitQuarterSphereIndices[iIndex++] = lower;
            kUnitQuarterSphereIndices[iIndex++] = upper - ring - 1;
            kUnitQuarterSphereIndices[iIndex++] = upper;
            kUnitQuarterSphereIndices[iIndex++] = lower;
            kUnitQuarterSphereIndices[iIndex++] = lower + ring;
            kUnitQuarterSphereIndices[iIndex++] = upper;
            lower += ring;
            upper += ring + 1;
        }
    }
#line 937
    XCORE_ASSERT(iIndex == kNumQuarterSphereIndices);

    // Circles in the xz plane: the disc's centre and kSegments + 1 points (the first one repeated) for
    // the fan; the same points for the line strip.
    kUnitCircleFlatVerts[0] = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f);
    for (int segment = 0; segment < kSegments; ++segment)
    {
        float theta = (float)segment * 0.5235988f;
        const rw::math::vpu::VecFloat angle = theta;
        const rw::math::vpu::Vector2 sinCos(rw::math::vpu::Sin(angle), rw::math::vpu::Cos(angle));
        kUnitCircleFlatVerts[1 + segment] = rw::math::vpu::Vector4(sinCos.GetY(), 0.0f, sinCos.GetX(), 1.0f);
        kUnitCircleWireVerts[segment] = rw::math::vpu::Vector4(sinCos.GetY(), 0.0f, sinCos.GetX(), 1.0f);
    }
    {
        float theta = 0.0f;
        const rw::math::vpu::VecFloat angle = theta;
        const rw::math::vpu::Vector2 sinCos(rw::math::vpu::Sin(angle), rw::math::vpu::Cos(angle));
        kUnitCircleWireVerts[kSegments] = rw::math::vpu::Vector4(sinCos.GetY(), 0.0f, sinCos.GetX(), 1.0f);
        kUnitCircleFlatVerts[1 + kSegments] = rw::math::vpu::Vector4(sinCos.GetY(), 0.0f, sinCos.GetX(), 1.0f);
    }

    // Tube along z (length 1, centred on the origin): a ring at z = +0.5, then one at z = -0.5.
    for (int segment = 0; segment < kSegments; ++segment)
    {
        float theta = (float)segment * 0.5235988f;
        const float x = rw::math::vpu::Cos(theta);
        const float y = rw::math::vpu::Sin(theta);
        kUnitTubeVerts[segment] = rw::math::vpu::Vector4(x, y, 0.5f, 0.0f);
        kUnitTubeVerts[segment + kSegments] = rw::math::vpu::Vector4(x, y, -0.5f, 0.0f);
    }
    iIndex = 0;
    for (int segment = 0; segment < kSegments; ++segment)
    {
        const int next = (segment + 1) % kSegments;
        kUnitTubeIndices[iIndex++] = segment;
        kUnitTubeIndices[iIndex++] = next;
        kUnitTubeIndices[iIndex++] = next + kSegments;
        kUnitTubeIndices[iIndex++] = next + kSegments;
        kUnitTubeIndices[iIndex++] = segment + kSegments;
        kUnitTubeIndices[iIndex++] = segment;
    }
#line 993
    XCORE_ASSERT(iIndex == kNumTubeIndices);
    // The normals point straight out (the vertex with z = 0); then the vertices become points (w = 1).
    for (int vertex = 0; vertex < 2 * kSegments; ++vertex)
    {
        rw::math::vpu::Vector4 normal = kUnitTubeVerts[vertex];
        normal.Z() = 0.0f;
        kUnitTubeNormals[vertex] = rw::math::vpu::Normalize(normal);
        kUnitTubeVerts[vertex].W() = 1.0f;
    }

    // Cone: the apex at the origin (repeated per segment), then a ring of kSegments at y = 1.
    for (int segment = 0; segment < kSegments; ++segment)
    {
        float theta = (float)segment * 0.5235988f;
        const float x = rw::math::vpu::Cos(theta);
        kUnitConeVerts[segment] = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f);
        const float z = rw::math::vpu::Sin(theta);
        kUnitConeVerts[segment + kSegments] = rw::math::vpu::Vector4(x, 1.0f, z, 1.0f);
    }
    iIndex = 0;
    for (int segment = kSegments; segment < 2 * kSegments; ++segment)
    {
        kUnitConeIndices[iIndex++] = 0;
        kUnitConeIndices[iIndex++] = segment;
        kUnitConeIndices[iIndex++] = (segment - (kSegments - 1)) % kSegments + kSegments;
    }
#line 1032
    XCORE_ASSERT(iIndex == kNumConeIndices);

    // Hemisphere: a pole at +z and kHemiSphereRings rings of kSegments vertices. Its index list covers
    // a third ring that is never built (those vertices stay zero; shipped behaviour).
    kUnitHemiSphereVerts[0] = rw::math::vpu::Vector4(0.0f, 0.0f, 1.0f, 1.0f);
    for (int ring = 0; ring < kHemiSphereRings; ++ring)
    {
        float phi = (float)(ring + 1) * 0.5235988f;        // pi / 6
        const float cosPhi = rw::math::vpu::Cos(phi);
        const float sinPhi = rw::math::vpu::Sin(phi);
        for (int segment = 0; segment < kSegments; ++segment)
        {
            float theta = (float)segment * 0.5235988f;
            const float x = rw::math::vpu::Cos(theta) * sinPhi;
            const float y = rw::math::vpu::Sin(theta) * sinPhi;
            kUnitHemiSphereVerts[1 + ring * kSegments + segment] = rw::math::vpu::Vector4(x, y, cosPhi, 1.0f);
        }
    }
#if !defined(EA_PLATFORM_XENON)
    // PC: the third ring the index list names is never built, so its vertices stay (0, 0, 0, 0). Xenos
    // drops primitives with a clip-space w of 0; D3D12 / Vulkan keep them and the vertex lands at an
    // undefined spot of the screen: every capsule / hemisphere (sign-up markers, AI paths) drew lines
    // across the scene and solid fans. A copy of the second ring makes those triangles and edges
    // degenerate: nothing is drawn for them, as on the console.
    for (int segment = 0; segment < kSegments; ++segment)
        kUnitHemiSphereVerts[1 + kHemiSphereRings * kSegments + segment] = kUnitHemiSphereVerts[1 + (kHemiSphereRings - 1) * kSegments + segment];
#endif
    iIndex = 0;
    for (int segment = 1; segment <= kSegments; ++segment)
    {
        kUnitHemiSphereIndices[iIndex++] = 0;
        kUnitHemiSphereIndices[iIndex++] = segment;
        kUnitHemiSphereIndices[iIndex++] = segment % kSegments + 1;
    }
    for (int ringStart = 1; ringStart < 25; ringStart += kSegments)
    {
        const int nextRingStart = ringStart + kSegments;
        for (int segment = 0; segment < kSegments; ++segment)
        {
            const int next = (segment + 1) % kSegments;
            kUnitHemiSphereIndices[iIndex++] = ringStart + segment;
            kUnitHemiSphereIndices[iIndex++] = ringStart + next;
            kUnitHemiSphereIndices[iIndex++] = nextRingStart + next;
            kUnitHemiSphereIndices[iIndex++] = nextRingStart + next;
            kUnitHemiSphereIndices[iIndex++] = ringStart + segment + kSegments;
            kUnitHemiSphereIndices[iIndex++] = ringStart + segment;
        }
    }
#line 1089
    XCORE_ASSERT(iIndex == kNumHemiSphereIndices);
}

} // namespace Debug
} // namespace Render
} // namespace Sk8
