// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE widescreen marker widget: marks the left and right edges of the 640x480 frame.

#include "icewidgetwidescrmarker.h"

#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/icecolor.h"
#include "ICE/runtime/common/interfaces/iicerender.h"
#include "ICE/runtime/common/icemath.h"  // ICE::Poly

/**
  \brief Draws two 2-pixel wide black bars just outside the 640x480 frame, one left of x = 0 and one
         right of x = 640, over the full frame height.
*/
// 0x839460C8
void ICEWidgetWideScrMarker::Render()
{
    ICE::Poly poly;

    // Left bar, x -2..0.
    poly.Vertices[1].x = poly.Vertices[2].x = 0.0f;
    poly.Vertices[0].x = poly.Vertices[3].x = -2.0f;
    poly.Vertices[0].y = poly.Vertices[1].y = 0.0f;
    poly.Vertices[2].y = poly.Vertices[3].y = 480.0f;
    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 1.0f;
    TheICERenderer->RenderPoly(&poly, &BlackAlpha, &BlackAlpha, ICE::eAlpha, NULL);

    // Right bar, x 640..642.
    poly.Vertices[0].y = poly.Vertices[1].y = 0.0f;
    poly.Vertices[2].y = poly.Vertices[3].y = 480.0f;
    poly.Vertices[0].x = poly.Vertices[3].x = 642.0f;
    poly.Vertices[1].x = poly.Vertices[2].x = 640.0f;
    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 1.0f;
    TheICERenderer->RenderPoly(&poly, &BlackAlpha, &BlackAlpha, ICE::eAlpha, NULL);
}
