// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Debug render objects: text lines, line lists and triangle meshes drawn for debugging.
#include "debugobjects.h"
#include "debugdraw.h"
#include "graphicsman.h"
#include "postprocessor.h"
#include "renderman.h"
#include "simpledraw.h"
#include "debug/debugoverlay.h"
#include "receffects/statedefinitions.h"
#include "receffects/stateman.h"
#include "render/materials/gameeffects.h"
#include "scaffold/profiling/impl/profileimpl.h"
#if !defined(EA_PLATFORM_XENON)
#include "sk8pc/options.h"   // GetDebugOverlays (PC)
#endif

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;
typedef cStateHandle<cRasterizerStateDefinition, renderengine::RasterizerState>::AutoSetAndRestore AutoRasterizerState;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlayHolder;

namespace States {

cDepthStencilStateHandle *ZTestEnable_ZWriteEnable;

} // namespace States

namespace Sk8 {
namespace Render {
namespace Debug {

enum
{
    kDebugLineWidth = 1,    ///< Line width of the DebugDraw overlay lines.
    kDebugLineLife = 200    ///< How long the DebugDraw overlay lines stay (overlay ticks).
};

/**
  \brief Blue flat colour, white wireframe colour, 2-pixel lines, no base size.
*/
// 0x82EFA478
#line 17
DebugRenderObject::DebugRenderObject()
: mFlatColor(xcore::tRGBA::kBlue),
      mWireColor(xcore::tRGBA::kWhite),
      mBaseSize(0.0f),
      mLineSize(2)
{
}

/**
  \brief Draws the text at a screen position: a black copy, then the white text one pixel to the
         lower right of it.
  \param pos  Screen position.
*/
// 0x82F3D6D0
#line 21
void DebugString::Draw(const rw::math::vpu::Vector2 &pos)
{
    if (!mVisible)
        return;
#if !defined(EA_PLATFORM_XENON)
    if (!sk8pc::GetDebugOverlays())   // PC: the debug overlays are off unless enabled
        return;
#endif

    mSpinLock.Lock();
    Sk8::Render::GfxMan->SetCurrentCameraIndex(CAMERAIDX_ORTHO_SCREENSPACE);

    Text t(pos.GetX(), pos.GetY(), xcore::tRGBA::kBlack, false, 1.0f, mString);
    t.Draw();

    Text t2(pos.GetX() + 1.0f, pos.GetY() + 1.0f, xcore::tRGBA::kWhite, false, 1.0f, mString);
    t2.Draw();

    mSpinLock.Unlock();
}

/**
  \brief Allocates room for the vertices, one normal per triangle and three indices per triangle.
  \param numVertices   Vertex capacity.
  \param numTriangles  Triangle capacity.
*/
// 0x82EFA538
#line 42
Mesh::Mesh(unsigned int numVertices, unsigned int numTriangles)
{
    mNumTriangles = 0;
    mNumVerts = 0;
    mNumIndices = 0;
    mVertsArraySize = numVertices;
    mIndicesArraySize = numTriangles * 3;
    mVerts = new (kMemCategory_Debug, "Debug::Mesh", EA::Allocator::MEM_TEMP) rw::math::vpu::Vector4[numVertices];
    mNormals = new (kMemCategory_Debug, "Debug::Mesh", EA::Allocator::MEM_TEMP) rw::math::vpu::Vector4[numTriangles];
    mIndices = new (kMemCategory_Debug, "Debug::Mesh", EA::Allocator::MEM_TEMP) unsigned int[mIndicesArraySize];
}

// 0x82EE86F8
#line 49
Mesh::~Mesh()
{
    delete[] mVerts;
    delete[] mNormals;
    delete[] mIndices;
}

/**
  \brief Adds a vertex.
  \param vert  Position.
  \return      The vertex's index.
*/
// 0x82EFA770
#line 56
int Mesh::AddVertex(const rw::math::vpu::Vector3 &vert)
{
    mLock.Lock();
    XCORE_ASSERT(mNumVerts < mVertsArraySize);
    const int index = mNumVerts;
    mVerts[mNumVerts++] = rw::math::vpu::Vector4(vert, 1.0f);
    mLock.Unlock();
    return index;
}

/**
  \brief Fills the empty mesh with vertices up to its capacity.
  \param vert  mVertsArraySize positions.
*/
// 0x82EFA830
#line 66
void Mesh::InitVertices(rw::math::vpu::Vector3 *vert)
{
    mLock.Lock();
    XCORE_ASSERT(mNumVerts == 0);
    while (mNumVerts < mVertsArraySize)
        mVerts[mNumVerts++] = rw::math::vpu::Vector4(*vert++, 1.0f);
    mLock.Unlock();
}

/**
  \brief Adds a triangle and its face normal.
  \param index1  First vertex.
  \param index2  Second vertex.
  \param index3  Third vertex.
*/
// 0x82EFA918
#line 77
void Mesh::AddTriangle(unsigned int index1, unsigned int index2, unsigned int index3)
{
    mLock.Lock();
    XCORE_ASSERT(mNumIndices < mIndicesArraySize);
    mIndices[mNumIndices++] = index1;
    mIndices[mNumIndices++] = index2;
    mIndices[mNumIndices++] = index3;

    const rw::math::vpu::Vector3 v1(mVerts[index1].mV);
    const rw::math::vpu::Vector3 v2(mVerts[index2].mV);
    const rw::math::vpu::Vector3 v3(mVerts[index3].mV);
    const rw::math::vpu::Vector3 normal = rw::math::vpu::Normalize(rw::math::vpu::Cross(v1 - v2, v3 - v1));
    mNormals[mNumTriangles++] = rw::math::vpu::Vector4(normal, 1.0f);
    mLock.Unlock();
}

/**
  \brief Draws the triangles' edges (blue) and face normals (green) as debug overlay lines. The
         vertices are taken three per triangle in order; the index list is not used.
  \return  true.
*/
// 0x82F0CE08
#line 92
bool Mesh::DebugDraw()
{
    mLock.Lock();
    Sk8::Debug::DebugOverlay &overlay = DebugOverlayHolder::Get();

    rw::math::vpu::Vector3 a1(0.0f, 0.0f, 0.0f);
    rw::math::vpu::Vector3 a2(0.0f, 0.0f, 0.0f);
    rw::math::vpu::Vector3 a3(0.0f, 0.0f, 0.0f);
    rw::math::vpu::Vector3 normal(0.0f, 0.0f, 0.0f);
    rw::math::vpu::Vector3 nEnd(0.0f, 0.0f, 0.0f);
    for (unsigned int i = 0; i < mNumTriangles; ++i)
    {
        const rw::math::vpu::Vector4 &faceNormal = mNormals[i];
        const unsigned int first = i * 3;
        a1.SetX(mVerts[first].GetX());
        a1.SetY(mVerts[first].GetY());
        a1.SetZ(mVerts[first].GetZ());
        a2.SetX(mVerts[first + 1].GetX());
        a2.SetY(mVerts[first + 1].GetY());
        a2.SetZ(mVerts[first + 1].GetZ());
        a3.SetX(mVerts[first + 2].GetX());
        a3.SetY(mVerts[first + 2].GetY());
        a3.SetZ(mVerts[first + 2].GetZ());
        normal.SetX(faceNormal.GetX());
        normal.SetY(faceNormal.GetY());
        normal.SetZ(faceNormal.GetZ());
        nEnd = a1 - normal;

        overlay.DrawLine3D(a1, a2, kDebugLineWidth, xcore::tRGBA::kBlue, kDebugLineLife);
        overlay.DrawLine3D(a2, a3, kDebugLineWidth, xcore::tRGBA::kBlue, kDebugLineLife);
        overlay.DrawLine3D(a1, a3, kDebugLineWidth, xcore::tRGBA::kBlue, kDebugLineLife);
        overlay.DrawLine3D(a1, nEnd, kDebugLineWidth, xcore::tRGBA::kGreen, kDebugLineLife);
    }

    mLock.Unlock();
    return true;
}

/**
  \brief Draws the mesh in its flat colour, depth tested and written, without blending, in the
         wireframe rasterizer state; the previous states are restored after.
*/
// 0x82F2DE90
#line 145
void Mesh::Draw()
{
    mLock.Lock();
    {
        AutoRasterizerState rasterizerState(States::RasterizerState_Wireframe);
        AutoDepthState depthState(States::ZTestEnable_ZWriteEnable);
        AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);
        SimpleDraw::TriListIndexedN draw(mNumVerts, mVerts, mNumIndices, mIndices, mNormals, mFlatColor);
        draw.Draw();
    }
    mLock.Unlock();
}

/**
  \brief Allocates room for the vertices and their colours (opaque white), one normal per
         triangle and three indices per triangle.
  \param numVertices   Vertex capacity.
  \param numTriangles  Triangle capacity.
*/
// 0x82EFAAD0
#line 184
GoraudMesh::GoraudMesh(unsigned int numVertices, unsigned int numTriangles)
{
    mNumTriangles = 0;
    mNumVerts = 0;
    mNumIndices = 0;
    mVertsArraySize = numVertices;
    mIndicesArraySize = numTriangles * 3;
    mVerts = new (kMemCategory_Debug, "Debug::GoraudMesh", EA::Allocator::MEM_TEMP) rw::math::vpu::Vector4[numVertices];
    mNormals = new (kMemCategory_Debug, "Debug::GoraudMesh", EA::Allocator::MEM_TEMP) rw::math::vpu::Vector4[numTriangles];
    mIndices = new (kMemCategory_Debug, "Debug::GoraudMesh", EA::Allocator::MEM_TEMP) unsigned int[mIndicesArraySize];
    mColours = new (kMemCategory_Debug, "Debug::GoraudMesh", EA::Allocator::MEM_TEMP) xcore::tRGBA[mVertsArraySize];
}

// 0x82EE8768
#line 192
GoraudMesh::~GoraudMesh()
{
    delete[] mVerts;
    delete[] mNormals;
    delete[] mIndices;
    delete[] mColours;
}

/**
  \brief Adds a vertex.
  \param vert    Position.
  \param colour  Colour.
  \return        The vertex's index.
*/
// 0x82EFADA0
#line 200
int GoraudMesh::AddVertex(const rw::math::vpu::Vector3 &vert, xcore::tRGBA colour)
{
    mLock.Lock();
    XCORE_ASSERT(mNumVerts < mVertsArraySize);
    const int index = mNumVerts;
    mColours[mNumVerts] = colour;
    mVerts[mNumVerts++] = rw::math::vpu::Vector4(vert, 1.0f);
    mLock.Unlock();
    return index;
}

/**
  \brief Fills the empty mesh with vertices and colours up to its capacity.
  \param vert    mVertsArraySize positions.
  \param colour  mVertsArraySize colours.
*/
// 0x82EFAE88
#line 211
void GoraudMesh::InitVertices(rw::math::vpu::Vector3 *vert, xcore::tRGBA *colour)
{
    mLock.Lock();
    XCORE_ASSERT(mNumVerts == 0);
    while (mNumVerts < mVertsArraySize)
    {
        mColours[mNumVerts] = colour[mNumVerts];
        mVerts[mNumVerts++] = rw::math::vpu::Vector4(*vert++, 1.0f);
    }
    mLock.Unlock();
}

/**
  \brief Adds a triangle and its face normal.
  \param index1  First vertex.
  \param index2  Second vertex.
  \param index3  Third vertex.
*/
// 0x82EFAF88
#line 223
void GoraudMesh::AddTriangle(unsigned int index1, unsigned int index2, unsigned int index3)
{
    mLock.Lock();
    XCORE_ASSERT(mNumIndices < mIndicesArraySize);
    mIndices[mNumIndices++] = index1;
    mIndices[mNumIndices++] = index2;
    mIndices[mNumIndices++] = index3;

    const rw::math::vpu::Vector3 v1(mVerts[index1].mV);
    const rw::math::vpu::Vector3 v2(mVerts[index2].mV);
    const rw::math::vpu::Vector3 v3(mVerts[index3].mV);
    const rw::math::vpu::Vector3 normal = rw::math::vpu::Normalize(rw::math::vpu::Cross(v1 - v2, v3 - v1));
    mNormals[mNumTriangles++] = rw::math::vpu::Vector4(normal, 1.0f);
    mLock.Unlock();
}

/**
  \brief Draws the triangles' edges (blue) and face normals (green) as debug overlay lines, as
         Mesh::DebugDraw does (vertices three per triangle in order).
  \return  true.
*/
// 0x82F0D200
#line 238
bool GoraudMesh::DebugDraw()
{
    mLock.Lock();
    Sk8::Debug::DebugOverlay &overlay = DebugOverlayHolder::Get();

    rw::math::vpu::Vector3 a1(0.0f, 0.0f, 0.0f);
    rw::math::vpu::Vector3 a2(0.0f, 0.0f, 0.0f);
    rw::math::vpu::Vector3 a3(0.0f, 0.0f, 0.0f);
    rw::math::vpu::Vector3 normal(0.0f, 0.0f, 0.0f);
    rw::math::vpu::Vector3 nEnd(0.0f, 0.0f, 0.0f);
    for (unsigned int i = 0; i < mNumTriangles; ++i)
    {
        const rw::math::vpu::Vector4 &faceNormal = mNormals[i];
        const unsigned int first = i * 3;
        a1.SetX(mVerts[first].GetX());
        a1.SetY(mVerts[first].GetY());
        a1.SetZ(mVerts[first].GetZ());
        a2.SetX(mVerts[first + 1].GetX());
        a2.SetY(mVerts[first + 1].GetY());
        a2.SetZ(mVerts[first + 1].GetZ());
        a3.SetX(mVerts[first + 2].GetX());
        a3.SetY(mVerts[first + 2].GetY());
        a3.SetZ(mVerts[first + 2].GetZ());
        normal.SetX(faceNormal.GetX());
        normal.SetY(faceNormal.GetY());
        normal.SetZ(faceNormal.GetZ());
        nEnd = a1 - normal;

        overlay.DrawLine3D(a1, a2, kDebugLineWidth, xcore::tRGBA::kBlue, kDebugLineLife);
        overlay.DrawLine3D(a2, a3, kDebugLineWidth, xcore::tRGBA::kBlue, kDebugLineLife);
        overlay.DrawLine3D(a1, a3, kDebugLineWidth, xcore::tRGBA::kBlue, kDebugLineLife);
        overlay.DrawLine3D(a1, nEnd, kDebugLineWidth, xcore::tRGBA::kGreen, kDebugLineLife);
    }

    mLock.Unlock();
    return true;
}

/**
  \brief Draws the mesh in its vertex colours, depth tested and written, without blending; the
         previous states are restored after.
*/
// 0x82F2DFD0
#line 289
void GoraudMesh::Draw()
{
    mLock.Lock();
    {
        AutoDepthState depthState(States::ZTestEnable_ZWriteEnable);
        AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);
        SimpleDraw::Draw_TriListIndexedNC draw(mNumVerts, mVerts, mNumIndices, mIndices, mNormals, mColours);
    }
    mLock.Unlock();
}

/**
  \brief Allocates room for the line vertices (two per line).
  \param numVertices  Vertex capacity.
*/
// 0x82EFB140
#line 320
LineList::LineList(unsigned int numVertices)
{
    mVertsArraySize = numVertices;
    mNumVerts = 0;
    mVerts = new (kMemCategory_Debug, "Debug::LineList", EA::Allocator::MEM_TEMP) rw::math::vpu::Vector4[numVertices];
}

// 0x82EE87E0
#line 325
LineList::~LineList()
{
    delete[] mVerts;
    mVerts = NULL;
}

/**
  \brief Draws the lines in the wireframe colour, depth tested and written, without blending; the
         previous states are restored after.
*/
// 0x82F2E0C0
#line 331
void LineList::Draw()
{
    mLock.Lock();
    {
        AutoDepthState depthState(States::ZTestEnable_ZWriteEnable);
        AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);
        SimpleDraw::Draw_LineList(mNumVerts, mVerts, mWireColor);
    }
    mLock.Unlock();
}

/**
  \brief Adds a line.
  \param vertstart  Start point.
  \param vertend    End point.
*/
// 0x82EFB300
#line 339
void LineList::AddLine(const rw::math::vpu::Vector3 &vertstart, const rw::math::vpu::Vector3 &vertend)
{
    mLock.Lock();
    XCORE_ASSERT(mNumVerts< mVertsArraySize);
    mVerts[mNumVerts++] = rw::math::vpu::Vector4(vertstart, 1.0f);
    XCORE_ASSERT(mNumVerts< mVertsArraySize);
    mVerts[mNumVerts++] = rw::math::vpu::Vector4(vertend, 1.0f);
    mLock.Unlock();
}

} // namespace Debug
} // namespace Render
} // namespace Sk8
