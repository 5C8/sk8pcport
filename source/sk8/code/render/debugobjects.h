// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Debug render objects: text lines, line lists and triangle meshes drawn for debugging.

#ifndef RENDER_DEBUGOBJECTS_H
#define RENDER_DEBUGOBJECTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread_spinlock.h"
#include "interfaces/irenderobject.h"
#include "rw/core/stdc/string.h"
#include "rw/math/vpu/vector2.h"
#include "xcore/impl/colour.h"

namespace Sk8 {
namespace Render {
namespace Debug {

/// Base of the debug render objects: flat and wireframe colours, base size, line width and a
/// selection flag.
class DebugRenderObject : public Sk8::Render::IRenderObject
{
protected:
    xcore::tRGBA mFlatColor;
    xcore::tRGBA mWireColor;
private:
    float mBaseSize;
    int mLineSize;
    bool mSelected;

public:
    DebugRenderObject();

    void SetFlatColor(xcore::tRGBA);

    // 0x82AD4120
    void SetWireColor(xcore::tRGBA c)
    {
        mWireColor = c;
    }

    void SetDrawBaseSize(float);

    void SetLineSize(int);

    int GetLineSize();
};

/// A debug text line "<token> <value>" drawn at a screen position; the text can be changed from any
/// thread (a spin lock guards it).
class DebugString : public Sk8::Render::IRenderObject
{
public:
    // Initialized in-class: the symbols are COMDAT data (0x82032D58, among EASTL class constants).
    static const unsigned int MAX_TOKEN_SIZE = 128;
    static const unsigned int MAX_STRING_SIZE = 256;
private:
    EA::Thread::SpinLock mSpinLock;
    volatile bool mVisible;
    char mToken[128];
    char mString[256];

public:
    // 0x82A2BD60
    DebugString(const char *const s)
        : mVisible(true)
    {
        mToken[0] = 0;
        mString[0] = 0;
        SetText(s);
        SetValue("");
    }

    void Draw(const rw::math::vpu::Vector2 &pos);

    void Show();

    void Hide();

    // 0x82A25C18
    void SetText(const char *const s)
    {
        mSpinLock.Lock();
        rw::core::stdc::StringnCopy(mToken, s, MAX_TOKEN_SIZE);
        mSpinLock.Unlock();
    }

    // 0x82A25C68
    void SetValue(const char *value)
    {
        mSpinLock.Lock();
        rw::core::stdc::Snprintf(mString, MAX_STRING_SIZE, "%s %s", mToken, value);
        mSpinLock.Unlock();
    }

    void SetValue(float);
};

/// Debug triangle mesh with a colour per vertex (Gouraud shaded).
class GoraudMesh : public DebugRenderObject
{
    EA::Thread::SpinLock mLock;
    unsigned int mNumTriangles;
    unsigned int mVertsArraySize;
    unsigned int mIndicesArraySize;
    rw::math::vpu::Vector4 *mVerts;
    rw::math::vpu::Vector4 *mNormals;
    unsigned int *mIndices;
    xcore::tRGBA *mColours;
    unsigned int mNumVerts;
    unsigned int mNumIndices;

public:
    GoraudMesh(unsigned int numVertices, unsigned int numTriangles);

    virtual ~GoraudMesh();

    virtual void Draw();

    bool DebugDraw();

    int AddVertex(const rw::math::vpu::Vector3 &vert, xcore::tRGBA colour);

    void AddTriangle(unsigned int index1, unsigned int index2, unsigned int index3);

    void InitVertices(rw::math::vpu::Vector3 *vert, xcore::tRGBA *colour);
};

/// Debug list of line segments.
class LineList : public DebugRenderObject
{
    EA::Thread::SpinLock mLock;
    unsigned int mNumVerts;
    unsigned int mVertsArraySize;
    rw::math::vpu::Vector4 *mVerts;

public:
    LineList(unsigned int numVertices);

    virtual ~LineList();

    virtual void Draw();

    void AddLine(const rw::math::vpu::Vector3 &vertstart, const rw::math::vpu::Vector3 &vertend);
};

/// Debug triangle mesh drawn in the object's flat and wireframe colours.
class Mesh : public DebugRenderObject
{
    EA::Thread::SpinLock mLock;
    unsigned int mNumTriangles;
    unsigned int mVertsArraySize;
    unsigned int mIndicesArraySize;
    rw::math::vpu::Vector4 *mVerts;
    rw::math::vpu::Vector4 *mNormals;
    unsigned int *mIndices;
    unsigned int mNumVerts;
    unsigned int mNumIndices;

public:
    Mesh(unsigned int numVertices, unsigned int numTriangles);

    virtual ~Mesh();

    virtual void Draw();

    bool DebugDraw();

    int AddVertex(const rw::math::vpu::Vector3 &vert);

    void AddTriangle(unsigned int index1, unsigned int index2, unsigned int index3);

    void InitVertices(rw::math::vpu::Vector3 *vert);

    // 0x82D04E90
    unsigned int GetNumTriangles()
    {
        return mNumTriangles;
    }
};

} // namespace Debug
} // namespace Render
} // namespace Sk8

class cDepthStencilStateHandle;

namespace States {

extern cDepthStencilStateHandle *ZTestEnable_ZWriteEnable;

} // namespace States

#endif // RENDER_DEBUGOBJECTS_H
