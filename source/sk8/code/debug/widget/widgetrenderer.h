// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Debug::WidgetRenderer: debug widget drawing helpers (2D text, rectangles and lines, 3D spheres and lines).

#ifndef DEBUG_WIDGET_WIDGETRENDERER_H
#define DEBUG_WIDGET_WIDGETRENDERER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"
#include "xcore/impl/colour.h"

namespace Sk8 {
namespace Debug {

/// Static drawing helpers of the debug widgets: formatted 2D text, 2D rectangle and line, 3D sphere (wire and flat
/// colours) and 3D line.
class WidgetRenderer
{
public:
    static void DrawText2D(int x, int y, const xcore::tRGBA rgba, const char *fmt, ...);

    static void DrawRectangle(const rw::math::vpu::Vector2 &topLeft, const rw::math::vpu::Vector2 &bottomRight, const xcore::tRGBA rgba);

    static void DrawLine2D(const rw::math::vpu::Vector2 &start, const rw::math::vpu::Vector2 &end, const xcore::tRGBA rgba);

    static void DrawSphere(const rw::math::vpu::Vector3 &pos, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA);

    static void DrawLine3D(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, xcore::tRGBA rgba);
};

} // namespace Debug
} // namespace Sk8

#endif // DEBUG_WIDGET_WIDGETRENDERER_H
