// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Debug drawing primitives (flat and wire boxes, spheres, tubes, capsules, arrows, lines, text) built on SimpleDraw.

#ifndef RENDER_DEBUGDRAW_H
#define RENDER_DEBUGDRAW_H

#if defined _MSC_VER
    #pragma once
#endif

#include "simpledraw.h"
#include "xcore/impl/colour.h"

#include <stdarg.h>
#include "receffects/receffectdefines.h"
namespace Sk8 {
namespace Render {

class cFont;

namespace Debug {

/// The debug draw primitives: each builds its SimpleDraw geometry (filled "Flat" or outlined "Wire")
/// from the unit shapes below in its constructor, transformed and coloured, and draws it with Draw.
/// Capsules and fat triangles are made of tubes, hemispheres and spheres.
class FlatArrow
{
    rw::math::vpu::Vector4 verts[9];
    Sk8::Render::SimpleDraw::TriList mArrow;

public:
    FlatArrow(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, const xcore::tRGBA c);

    // 0x82A19130
    void Draw()
    {
        mArrow.Draw();
    }
};

class FlatBox
{
    Sk8::Render::SimpleDraw::TriListIndexedN mBox;

public:
    FlatBox(const rw::math::vpu::Matrix44 &m, const rw::math::vpu::Vector3 &size, const xcore::tRGBA c);

    // 0x82A19018
    void Draw()
    {
        mBox.Draw();
    }
};

class FlatHemisphere
{
    Sk8::Render::SimpleDraw::TriListIndexedN mHemisphere;

public:
    FlatHemisphere(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c);

    // 0x82A19060
    void Draw()
    {
        mHemisphere.Draw();
    }
};

class FlatTube
{
    Sk8::Render::SimpleDraw::TriListIndexedN mTube;

public:
    FlatTube(const rw::math::vpu::Vector4 &start, const rw::math::vpu::Vector4 &end, const float radius, const xcore::tRGBA c);

    FlatTube(const rw::math::vpu::Matrix44 &mtx, const float radius, const float length, const xcore::tRGBA c);

    // 0x82A19080
    void Draw()
    {
        mTube.Draw();
    }
};

class FlatCapsule
{
    FlatTube mTube;
    FlatHemisphere mCap0;
    FlatHemisphere mCap1;

public:
    FlatCapsule(const rw::math::vpu::Vector4 &start, const rw::math::vpu::Vector4 &end, const float radius, const xcore::tRGBA c);

    FlatCapsule(const rw::math::vpu::Matrix44 &mtx, const float radius, const float length, const xcore::tRGBA c);

    // 0x82A19090
    void Draw()
    {
        mTube.Draw();
        mCap0.Draw();
        mCap1.Draw();
    }
};

class FlatCircle
{
    Sk8::Render::SimpleDraw::TriFan mCircle;

public:
    FlatCircle(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c);

    // 0x82A19070
    void Draw()
    {
        mCircle.Draw();
    }
};

class FlatQuarterSphere
{
    Sk8::Render::SimpleDraw::TriListIndexedN mQuarterSphere;

public:
    FlatQuarterSphere(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c);

    // 0x82A19050
    void Draw()
    {
        mQuarterSphere.Draw();
    }
};

class FlatSphere
{
    Sk8::Render::SimpleDraw::TriListIndexedN mSphere;

public:
    FlatSphere(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c);

    // 0x82A19040
    void Draw()
    {
        mSphere.Draw();
    }
};

class FlatTriangle
{
    rw::math::vpu::Vector4 verts[6];
    Sk8::Render::SimpleDraw::TriList mTriangle;
    FlatTube mTube0;
    FlatTube mTube1;
    FlatTube mTube2;
    FlatSphere mSphere0;
    FlatSphere mSphere1;
    FlatSphere mSphere2;
    bool mIsFat;

public:
    FlatTriangle(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, float radius, const xcore::tRGBA c);

    void Draw();
};

/// Draws printf-style text at a 3D position, culled beyond a distance; Text3D is the implementation.
class I3DTextRenderer
{
public:
    // 0x82A19150
    I3DTextRenderer()
    {
    }

    // 0x82A19168
    virtual ~I3DTextRenderer()
    {
    }

    // 0x82A1DA48
    virtual void DrawText3D(const rw::math::vpu::Vector3 &pos, float cullDist, xcore::tRGBA rgba, const char *fmt, ...) const
    {
        va_list arguments;

        va_start(arguments, fmt);
        VDrawText3D(pos, cullDist, rgba, fmt, arguments);
        va_end(arguments);
    }

    virtual void VDrawText3D(const rw::math::vpu::Vector3 &pos, float cullDist, xcore::tRGBA rgba, const char *fmt, char *arguments) const = 0;
};

class Line
{
    Sk8::Render::SimpleDraw::Line mLine;

public:
    Line(const rw::math::vpu::Vector4 &start, const rw::math::vpu::Vector4 &end, const xcore::tRGBA c);

    // 0x82A19010
    void Draw()
    {
        mLine.Draw();
    }
};

class NonUniformFlatBox
{
    rw::math::vpu::Vector4 mVerts[24];
    Sk8::Render::SimpleDraw::TriListIndexedN mBox;

public:
    NonUniformFlatBox(const rw::math::vpu::Vector3 *verts, const xcore::tRGBA c);

    // 0x82A19020
    void Draw()
    {
        mBox.Draw();
    }
};

class NonUniformWireBox
{
    rw::math::vpu::Vector4 mVerts[8];
    Sk8::Render::SimpleDraw::LineListIndexed mBox;

public:
    NonUniformWireBox(const rw::math::vpu::Vector3 *verts, const xcore::tRGBA c);

    // 0x82A19030
    void Draw()
    {
        mBox.Draw();
    }
};

/// 2D debug text with an outline, and plain 2D debug text (shadow, scale); 128 characters at most.
class OutlinedText
{
    float mX;
    float mY;
    xcore::tRGBA mTextColor;
    xcore::tRGBA mOutlineColor;
    char mText[128];

public:
    OutlinedText(float x, float y, const xcore::tRGBA textColor, const xcore::tRGBA outlineColor, const char *text);

    void Draw();
};

class Text
{
    float mX;
    float mY;
    xcore::tRGBA mColour;
    bool mShadow;
    float mScale;
    char mText[128];

public:
    Text(float x, float y, const xcore::tRGBA c, bool shadow, float scale, const char *text);

    void Draw();
};

/// The 3D text renderer of the debug draw (kDebugFont).
class Text3D : public I3DTextRenderer
{
public:
    // 0x82A191E0
    Text3D()
    {
    }

    // 0x82A191F8
    virtual ~Text3D()
    {
    }

    virtual void VDrawText3D(const rw::math::vpu::Vector3 &pos, float cullDist, xcore::tRGBA rgba, const char *fmt, char *arguments) const;
};

class WireArrow
{
    rw::math::vpu::Vector4 verts[8];
    Sk8::Render::SimpleDraw::LineStrip mArrow;

public:
    WireArrow(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, const xcore::tRGBA c);

    // 0x82A19140
    void Draw()
    {
        mArrow.Draw();
    }
};

class WireBox
{
    Sk8::Render::SimpleDraw::LineListIndexed mBox;

public:
    WireBox(const rw::math::vpu::Matrix44 &m, const rw::math::vpu::Vector3 &size, const xcore::tRGBA c);

    // 0x82880500
    void Draw()
    {
        mBox.Draw();
    }
};

class WireHemisphere
{
    Sk8::Render::SimpleDraw::LineListIndexed mHemisphere;

public:
    WireHemisphere(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c);

    // 0x82A19068
    void Draw()
    {
        mHemisphere.Draw();
    }
};

class WireTube
{
    Sk8::Render::SimpleDraw::LineListIndexed mTube;

public:
    WireTube(const rw::math::vpu::Vector4 &start, const rw::math::vpu::Vector4 &end, const float radius, const xcore::tRGBA c);

    WireTube(const rw::math::vpu::Matrix44 &mtx, const float radius, const float length, const xcore::tRGBA c);

    // 0x82A19088
    void Draw()
    {
        mTube.Draw();
    }
};

class WireCapsule
{
    WireTube mTube;
    WireHemisphere mCap0;
    WireHemisphere mCap1;

public:
    WireCapsule(const rw::math::vpu::Vector4 &start, const rw::math::vpu::Vector4 &end, const float radius, const xcore::tRGBA c);

    WireCapsule(const rw::math::vpu::Matrix44 &mtx, const float radius, const float length, const xcore::tRGBA c);

    // 0x82A190E0
    void Draw()
    {
        mTube.Draw();
        mCap0.Draw();
        mCap1.Draw();
    }
};

class WireCircle
{
    Sk8::Render::SimpleDraw::LineStrip mCircle;

public:
    WireCircle(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c);

    // 0x82A19078
    void Draw()
    {
        mCircle.Draw();
    }
};

class WireEllipsoid
{
    Sk8::Render::SimpleDraw::LineListIndexed mEllipsoid;

public:
    WireEllipsoid(const rw::math::vpu::Matrix44 &m, const rw::math::vpu::Vector3 &radius, const xcore::tRGBA c);

    // 0x828BB870
    void Draw()
    {
        mEllipsoid.Draw();
    }
};

class WireQuarterSphere
{
    Sk8::Render::SimpleDraw::LineListIndexed mQuarterSphere;

public:
    WireQuarterSphere(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c);

    // 0x82A19058
    void Draw()
    {
        mQuarterSphere.Draw();
    }
};

class WireSphere
{
    Sk8::Render::SimpleDraw::LineListIndexed mSphere;

public:
    WireSphere(const rw::math::vpu::Matrix44 &m, const float radius, const xcore::tRGBA c);

    // 0x82A19048
    void Draw()
    {
        mSphere.Draw();
    }
};

class WireTriangle
{
    rw::math::vpu::Vector4 verts[8];
    Sk8::Render::SimpleDraw::LineStrip mTriangle;
    WireTube mTube0;
    WireTube mTube1;
    WireTube mTube2;
    WireSphere mSphere0;
    WireSphere mSphere1;
    WireSphere mSphere2;
    bool mIsFat;

public:
    WireTriangle(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, float radius, const xcore::tRGBA c);

    void Draw();
};

void InitDebugDraw();

// The unit shapes the primitives are built from, and the debug font.

extern rw::math::vpu::Vector4 kUnitSphereVerts[74];
extern rw::math::vpu::Vector4 *kUnitSphereNormals;
extern unsigned int kUnitSphereIndices[432];
extern rw::math::vpu::Vector4 kUnitQuarterSphereVerts[38];
extern rw::math::vpu::Vector4 *kUnitQuarterSphereNormals;
extern unsigned int kUnitQuarterSphereIndices[216];
extern rw::math::vpu::Vector4 kUnitHemiSphereVerts[37];
extern rw::math::vpu::Vector4 *kUnitHemiSphereNormals;
extern unsigned int kUnitHemiSphereIndices[180];
extern rw::math::vpu::Vector4 kUnitCircleFlatVerts[14];
extern rw::math::vpu::Vector4 kUnitCircleWireVerts[13];
extern unsigned int kUnitBoxIndices[36];
extern unsigned int kUnitLineBoxIndices[24];
extern rw::math::vpu::Vector4 kUnitTubeVerts[24];
extern rw::math::vpu::Vector4 kUnitTubeNormals[24];
extern unsigned int kUnitTubeIndices[72];
extern rw::math::vpu::Vector4 kUnitConeVerts[24];
extern unsigned int kUnitConeIndices[36];
extern Sk8::Render::cFont *kDebugFont;
extern rw::math::vpu::Vector4 kUnitBoxVerts[24];
extern rw::math::vpu::Vector4 kUnitBoxNormals[24];
extern rw::math::vpu::Vector4 kUnitLineBoxVerts[8];

} // namespace Debug
} // namespace Render
} // namespace Sk8

#endif // RENDER_DEBUGDRAW_H
