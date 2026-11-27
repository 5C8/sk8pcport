// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The debug widget renderer: immediate text, rectangles, lines and spheres for the debug menus.

#include "widgetrenderer.h"

#include "receffects/statedefinitions.h"
#include "receffects/stateman.h"
#include "render/debugdraw.h"
#include "render/debugobjects.h"
#include "render/graphicsman.h"
#include "render/postprocessor.h"
#include "render/renderman.h"
#include "render/simpledraw.h"

#include <stdarg.h>
#include <stdio.h>

/// A colour this transparent is not drawn at all.
#define WIDGET_MIN_ALPHA 0.001f

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

namespace Sk8 {
namespace Debug {

/**
  \brief Draws formatted text in screen space, without shadow, at scale 1.
  \param x     Left, in pixels.
  \param y     Top, in pixels.
  \param rgba  Colour.
  \param fmt   printf format, followed by its arguments.
*/
// 0x82A2EAE8
void WidgetRenderer::DrawText2D(int x, int y, const xcore::tRGBA rgba, const char *fmt, ...)
{
    char textString[256];
    va_list arguments;
    va_start(arguments, fmt);
    vsprintf(textString, fmt, arguments);
    va_end(arguments);

    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);
    Render::Debug::Text text((float)x, (float)y, rgba, false, 1.0f, textString);
    text.Draw();
}

/**
  \brief Fills a screen-space rectangle, alpha blended.
  \param topLeft      Top left corner, in pixels.
  \param bottomRight  Bottom right corner, in pixels.
  \param rgba         Colour.
*/
// 0x82A2EBD0
void WidgetRenderer::DrawRectangle(const rw::math::vpu::Vector2 &topLeft, const rw::math::vpu::Vector2 &bottomRight, const xcore::tRGBA rgba)
{
    // Corners in drawing order, the first repeated at the end to close an outline.
    rw::math::vpu::Vector4 verts[5];
    verts[0] = verts[4] = rw::math::vpu::Vector4(topLeft.GetX().GetFloat(), topLeft.GetY().GetFloat(), 1.0f, 1.0f);
    verts[1] = rw::math::vpu::Vector4(topLeft.GetX().GetFloat(), bottomRight.GetY().GetFloat(), 1.0f, 1.0f);
    verts[2] = rw::math::vpu::Vector4(bottomRight.GetX().GetFloat(), bottomRight.GetY().GetFloat(), 1.0f, 1.0f);
    verts[3] = rw::math::vpu::Vector4(bottomRight.GetX().GetFloat(), topLeft.GetY().GetFloat(), 1.0f, 1.0f);

    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);
    AutoDepthState depthState(States::ZTestEnable_ZWriteEnable);
    AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
    Render::SimpleDraw::QuadList flatRect(4, verts, rgba);
    flatRect.Draw();
}

/**
  \brief Draws a screen-space line.
  \param start  Start, in pixels.
  \param end    End, in pixels.
  \param rgba   Colour.
*/
// 0x82A2EDF8
void WidgetRenderer::DrawLine2D(const rw::math::vpu::Vector2 &start, const rw::math::vpu::Vector2 &end, const xcore::tRGBA rgba)
{
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);
    const rw::math::vpu::Vector4 start4(start.GetX().GetFloat(), start.GetY().GetFloat(), 0.0f, 1.0f);
    const rw::math::vpu::Vector4 end4(end.GetX().GetFloat(), end.GetY().GetFloat(), 0.0f, 1.0f);
    Render::Debug::Line line(start4, end4, rgba);
    line.Draw();
}

/**
  \brief Draws a sphere in the game view: its wireframe and its fill, each unless its colour is transparent.
  \param pos       Centre.
  \param radius    Radius.
  \param wireRGBA  Wireframe colour.
  \param flatRGBA  Fill colour.
*/
// 0x82A2EF20
void WidgetRenderer::DrawSphere(const rw::math::vpu::Vector3 &pos, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA)
{
    const bool drawWire = wireRGBA.Alpha() >= WIDGET_MIN_ALPHA;
    const bool drawFlat = flatRGBA.Alpha() >= WIDGET_MIN_ALPHA;
    rw::math::vpu::Matrix44 mat(rw::math::vpu::GetMatrix44_Identity());
    mat.Pos() = rw::math::vpu::Vector4(pos, 1.0f);

    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    if (drawWire)
    {
        Render::Debug::WireSphere wireSphere(mat, radius, wireRGBA);
        wireSphere.Draw();
    }
    if (drawFlat)
    {
        Render::Debug::FlatSphere flatSphere(mat, radius, flatRGBA);
        flatSphere.Draw();
    }
}

/**
  \brief Draws a line in the game view.
  \param start  Start, in world space.
  \param end    End, in world space.
  \param rgba   Colour.
*/
// 0x82A2F128
void WidgetRenderer::DrawLine3D(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, xcore::tRGBA rgba)
{
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    const rw::math::vpu::Vector4 start4(start, 1.0f);
    const rw::math::vpu::Vector4 end4(end, 1.0f);
    Render::Debug::Line line(start4, end4, rgba);
    line.Draw();
}

} // namespace Debug
} // namespace Sk8
