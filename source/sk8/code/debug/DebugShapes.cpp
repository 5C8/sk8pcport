// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The debug shapes' pools and drawing: each shape draws its parameters with the render debug primitives.

#include "debugshapes.h"

#include "receffects/stateman.h"
#include "render/debugdraw.h"
#include "render/debugobjects.h"
#include "render/postprocessor.h"
#include "render/renderman.h"
#include "render/RenderView.h"
#include "scaffold/core/memory/memcategories.h"

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

namespace Sk8 {
namespace Debug {

/** \brief Creates the shapes' pools.
    QuarterSphere's is not created: the overlay never draws one. */
// 0x82A34D90
void Shape::InitAll()
{
    Line3D::Init();
    Line2D::Init();
    Sphere::Init();
    Circle::Init();
    Box::Init();
    NonUniformBox::Init();
    Rectangle::Init();
    Arrow::Init();
    Cylinder::Init();
    Capsule::Init();
    Triangle::Init();
    Axes::Init();
    Text3D::Init();
    Text2D::Init();
    Text2DOutlined::Init();
    Line3D_Screen_01::Init();
    Triangle3D_Screen_01::Init();
}

/** \brief Draws a serialized frame: shape types, each followed by the shape's parameters (QuarterSphere asserts). */
// 0x82A32A28
void Shape::DrawAll(const void *begin, const void *end)
{
    AutoDepthState depthState(States::ZTestEnable_ZWriteEnable);
    AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
    const void *ptr = begin;
    while (ptr != end)
    {
        XCORE_ASSERT(ptr < end);
        switch (*PtrUtil::GetPtr<eDebugShapeType>(ptr, 1))
        {
            case kDebugShape_Line3D:               Line3D::DrawFromPtr(ptr); break;
            case kDebugShape_Line2D:               Line2D::DrawFromPtr(ptr); break;
            case kDebugShape_Sphere:               Sphere::DrawFromPtr(ptr); break;
            case kDebugShape_Circle:               Circle::DrawFromPtr(ptr); break;
            case kDebugShape_Box:                  Box::DrawFromPtr(ptr); break;
            case kDebugShape_NonUniformBox:        NonUniformBox::DrawFromPtr(ptr); break;
            case kDebugShape_Rectangle:            Rectangle::DrawFromPtr(ptr); break;
            case kDebugShape_Arrow:                Arrow::DrawFromPtr(ptr); break;
            case kDebugShape_Cylinder:             Cylinder::DrawFromPtr(ptr); break;
            case kDebugShape_Capsule:              Capsule::DrawFromPtr(ptr); break;
            case kDebugShape_Axes:                 Axes::DrawFromPtr(ptr); break;
            case kDebugShape_Text3D:               Text3D::DrawFromPtr(ptr); break;
            case kDebugShape_Text2D:               Text2D::DrawFromPtr(ptr); break;
            case kDebugShape_Text2DOutlined:       Text2DOutlined::DrawFromPtr(ptr); break;
            case kDebugShape_Triangle:             Triangle::DrawFromPtr(ptr); break;
            case kDebugShape_Line3D_Screen_01:     Line3D_Screen_01::DrawFromPtr(ptr); break;
            case kDebugShape_Triangle3D_Screen_01: Triangle3D_Screen_01::DrawFromPtr(ptr); break;

            // No case for QuarterSphere: it lands here.
            default:
                XCORE_ASSERT(0);
                break;
        }
    }
}

} // namespace Debug
} // namespace Sk8

/// Defines a shape's allocator name, its Init (creates the shape's pool of POOLSIZE objects per block, growing when
/// full) and opens the definition of its Draw.
#define DEBUG_SHAPE_IMPL(NAME, POOLSIZE) \
    template <> const char *SingletonHolder<SmallObjectAllocator<Sk8::Debug::NAME>, DynamicMemorySingletonTypeTraits<SmallObjectAllocator<Sk8::Debug::NAME> > >::sName = "Sk8::Debug::" #NAME "::TheAllocator"; \
    void Sk8::Debug::NAME::Init() { TheAllocator::Instance().Init(POOLSIZE, SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_Debug), kSmallObjectAllocatorGrowOnFull); } \
    void Sk8::Debug::NAME::Draw(const Data &data)

/// The alpha below which a colour is not drawn.
#define DEBUG_SHAPE_MIN_ALPHA 0.001f

// 0x8445F0A4, 0x82A32D40, 0x82A2F2C8
DEBUG_SHAPE_IMPL(Line3D, 1024)
{
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    Render::Debug::Line line(data.mStart, data.mEnd, data.mColour);
    line.Draw();
}

// 0x8445F0A8, 0x82A32DD8, 0x82A2F350
DEBUG_SHAPE_IMPL(Line2D, 256)
{
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);
    Render::Debug::Line line(data.mStart, data.mEnd, data.mColour);
    line.Draw();
}

// 0x8445F0AC, 0x82A32E70, 0x82A2F3D8
DEBUG_SHAPE_IMPL(Sphere, 256)
{
    const bool drawWire = data.mWireColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    const bool drawFlat = data.mFlatColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    if (drawWire)
    {
        Render::Debug::WireSphere wireSphere(data.mMat, data.mRadius, data.mWireColour);
        wireSphere.Draw();
    }
    if (drawFlat)
    {
        Render::Debug::FlatSphere flatSphere(data.mMat, data.mRadius, data.mFlatColour);
        flatSphere.Draw();
    }
}

// 0x8445F0B0, 0x82A32F08, 0x82A2F540
DEBUG_SHAPE_IMPL(QuarterSphere, 256)
{
    const bool drawWire = data.mWireColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    const bool drawFlat = data.mFlatColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    if (drawWire)
    {
        Render::Debug::WireQuarterSphere wireSphere(data.mMat, data.mRadius, data.mWireColour);
        wireSphere.Draw();
    }
    if (drawFlat)
    {
        Render::Debug::FlatQuarterSphere flatSphere(data.mMat, data.mRadius, data.mFlatColour);
        flatSphere.Draw();
    }
}

// 0x8445F0B4, 0x82A32FA0, 0x82A2F6A8
DEBUG_SHAPE_IMPL(Circle, 64)
{
    const bool drawWire = data.mWireColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    const bool drawFlat = data.mFlatColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    if (drawWire)
    {
        Render::Debug::WireCircle wireCircle(data.mMat, data.mRadius, data.mWireColour);
        wireCircle.Draw();
    }
    if (drawFlat)
    {
        Render::Debug::FlatCircle flatCircle(data.mMat, data.mRadius, data.mFlatColour);
        flatCircle.Draw();
    }
}

// 0x8445F0B8, 0x82A33038, 0x82A2F810
DEBUG_SHAPE_IMPL(Box, 64)
{
    const bool drawWire = data.mWireColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    const bool drawFlat = data.mFlatColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    if (drawWire)
    {
        Render::Debug::WireBox wireBox(data.mMat, data.mSize, data.mWireColour);
        wireBox.Draw();
    }
    if (drawFlat)
    {
        Render::Debug::FlatBox flatBox(data.mMat, data.mSize, data.mFlatColour);
        flatBox.Draw();
    }
}

// 0x8445F0BC, 0x82A330D0, 0x82A2F978
DEBUG_SHAPE_IMPL(NonUniformBox, 64)
{
    const bool drawWire = data.mWireColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    const bool drawFlat = data.mFlatColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    if (drawWire)
    {
        Render::Debug::NonUniformWireBox wireBox(data.mVerts, data.mWireColour);
        wireBox.Draw();
    }
    if (drawFlat)
    {
        Render::Debug::NonUniformFlatBox flatBox(data.mVerts, data.mFlatColour);
        flatBox.Draw();
    }
}

// 0x8445F0C0, 0x82A33168, 0x82A2FAD8
DEBUG_SHAPE_IMPL(Rectangle, 64)
{
    const bool drawWire = data.mWireColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    const bool drawFlat = data.mFlatColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);
    // The outline runs through all five corners (back to the first); the fill takes the first four.
    if (drawWire)
    {
        Render::SimpleDraw::LineStrip wireRect(5, data.mVerts, data.mWireColour);
        wireRect.Draw();
    }
    if (drawFlat)
    {
        Render::SimpleDraw::QuadList flatRect(4, data.mVerts, data.mFlatColour);
        flatRect.Draw();
    }
}

// 0x8445F0C4, 0x82A33200, 0x82A2FC58
DEBUG_SHAPE_IMPL(Arrow, 256)
{
    const bool drawWire = data.mWireRGBA.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    const bool drawFlat = data.mFlatRGBA.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    if (drawWire)
    {
        Render::Debug::WireArrow wireArrow(data.mStartPos, data.mEndPos, data.mWireRGBA);
        wireArrow.Draw();
    }
    if (drawFlat)
    {
        Render::Debug::FlatArrow flatArrow(data.mStartPos, data.mEndPos, data.mFlatRGBA);
        flatArrow.Draw();
    }
}

// 0x8445F0C8, 0x82A33298, 0x82A2FDC0
DEBUG_SHAPE_IMPL(Cylinder, 64)
{
    const bool drawWire = data.mWireColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    const bool drawFlat = data.mFlatColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    if (drawFlat)
    {
        Render::Debug::FlatTube flatTube(data.mMat, data.mRadius, data.mLength, data.mFlatColour);
        flatTube.Draw();
    }
    if (drawWire)
    {
        Render::Debug::WireTube wireTube(data.mMat, data.mRadius, data.mLength, data.mWireColour);
        wireTube.Draw();
    }
}

// 0x8445F0CC, 0x82A33330, 0x82A2FF38
DEBUG_SHAPE_IMPL(Capsule, 64)
{
    // Binary bug, kept: the wire capsule is drawn in the flat colour too.
    const bool drawWire = data.mWireColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    const bool drawFlat = data.mFlatColour.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    if (drawFlat)
    {
        Render::Debug::FlatCapsule flatCapsule(data.mMat, data.mRadius, data.mLength, data.mFlatColour);
        flatCapsule.Draw();
    }
    if (drawWire)
    {
        Render::Debug::WireCapsule wireCapsule(data.mMat, data.mRadius, data.mLength, data.mFlatColour);
        wireCapsule.Draw();
    }
}

// 0x8445F0D0, 0x82A333C8, 0x82A300F8
DEBUG_SHAPE_IMPL(Axes, 128)
{
    // Each pair of line points takes its axis colour: x red, y green, z blue.
    static const xcore::tRGBA AxisColors[6] =
    {
        xcore::tRGBA::kRed, xcore::tRGBA::kRed, xcore::tRGBA::kGreen, xcore::tRGBA::kGreen, xcore::tRGBA::kBlue, xcore::tRGBA::kBlue
    };
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    Render::SimpleDraw::LineListColoured Axis(6, data.mLines, AxisColors);
    Axis.Draw();
}

// 0x8445F0D4, 0x82A33460, 0x82A30210
DEBUG_SHAPE_IMPL(Triangle, 128)
{
    // Binary bug, kept: the flat triangle is gated by the wire colour's alpha and the wire one by the flat colour's.
    const bool drawWire = data.mFlatRGBA.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    const bool drawFlat = data.mWireRGBA.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    if (drawFlat)
    {
        Render::Debug::FlatTriangle flatTriangle(data.mP1, data.mP2, data.mP3, data.mRadius, data.mFlatRGBA);
        flatTriangle.Draw();
    }
    if (drawWire)
    {
        Render::Debug::WireTriangle wireTriangle(data.mP1, data.mP2, data.mP3, data.mRadius, data.mWireRGBA);
        wireTriangle.Draw();
    }
}

// 0x8445F0D8, 0x82A334F8, 0x82A30390
DEBUG_SHAPE_IMPL(Text2D, 64)
{
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);
    Render::Debug::Text text(data.mX, data.mY, data.mColour, data.mShadow, data.mScale, data.mText);
    text.Draw();
}

// 0x8445F0DC, 0x82A33590, 0x82A30420
DEBUG_SHAPE_IMPL(Text2DOutlined, 32)
{
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);
    Render::Debug::OutlinedText text(data.mX, data.mY, data.mTextColor, data.mOutlineColor, data.mText);
    text.Draw();
}

// 0x8445F0E0, 0x82A33628, 0x82A26610
DEBUG_SHAPE_IMPL(Text3D, 32)
{
    // The text is passed as the format string (a '%' in it is read as a conversion).
    Render::Debug::Text3D text;
    const rw::math::vpu::Vector3 pos(data.mPos.GetX(), data.mPos.GetY(), data.mPos.GetZ());
    text.DrawText3D(pos, data.mCullDistance, data.mColour, data.mText);
}

// 0x8445F0E4, 0x82A336C0, 0x82A304C0
DEBUG_SHAPE_IMPL(Line3D_Screen_01, 1024)
{
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);
    Render::Debug::Line line(data.mStart, data.mEnd, data.mColour);
    line.Draw();
}

// 0x8445F0E8, 0x82A33758, 0x82A30548
DEBUG_SHAPE_IMPL(Triangle3D_Screen_01, 128)
{
    // Binary bug, kept (as Triangle): each part is gated by the other colour's alpha.
    const bool drawWire = data.mFlatRGBA.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    const bool drawFlat = data.mWireRGBA.Alpha() >= DEBUG_SHAPE_MIN_ALPHA;
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);
    if (drawFlat)
    {
        Render::Debug::FlatTriangle flatTriangle(data.mP1, data.mP2, data.mP3, data.mRadius, data.mFlatRGBA);
        flatTriangle.Draw();
    }
    if (drawWire)
    {
        Render::Debug::WireTriangle wireTriangle(data.mP1, data.mP2, data.mP3, data.mRadius, data.mWireRGBA);
        wireTriangle.Draw();
    }
}

#undef DEBUG_SHAPE_MIN_ALPHA
#undef DEBUG_SHAPE_IMPL
