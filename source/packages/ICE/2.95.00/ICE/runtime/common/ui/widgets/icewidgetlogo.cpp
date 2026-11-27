// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE logo widget: the pulsing ICE logo drawn in the corner of the ICE editor.

#include "icewidgetlogo.h"

#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/interfaces/iicerender.h"
#include "ICE/runtime/common/icemath.h"  // ICE::Poly

// Outline of the logo, centred on (0, 0) with y up, and its faces: quads of vertex indices, or
// triangles where p3 is -1.
static const ICE::Vertex verts[39] = {
    { -20.7932167f, -12.1381073f },
    { -19.9298744f, -12.6135254f },
    { -6.54638958f, 6.46817017f },
    { -12.7200041f, 6.46817017f },
    { -11.9861784f, 7.76351929f },
    { -5.98550701f, 7.76351929f },
    { -2.27240276f, 12.5990601f },
    { -9.0075407f, 12.6135254f },
    { 3.66418076f, 2.0942688f },
    { 4.16509628f, 1.99436951f },
    { 6.81921005f, 6.20152283f },
    { 6.96941757f, 9.45713806f },
    { 5.41704941f, 10.3590546f },
    { -4.40008926f, 4.39834595f },
    { -8.45703506f, -2.71438599f },
    { -9.60907364f, -9.12571716f },
    { -6.45404434f, -10.377655f },
    { 2.86285019f, -5.16867065f },
    { 2.6623497f, -3.11471558f },
    { -5.35162735f, -6.0196228f },
    { -4.65088272f, -2.56417847f },
    { -1.29468155f, 2.8453064f },
    { 2.36193466f, 5.14938354f },
    { 4.26501083f, 5.44979858f },
    { 9.2735033f, -3.81612825f },
    { 9.17290783f, -1.56165814f },
    { 15.98524f, 1.99436975f },
    { 20.7932129f, 7.85447598f },
    { 20.1420937f, 11.6613073f },
    { 15.3844137f, 10.5595655f },
    { 5.56658268f, -0.710720301f },
    { 5.71747684f, -5.56899405f },
    { 10.5254526f, -7.82277584f },
    { 19.2408524f, -1.51205015f },
    { 18.6400299f, 0.19120574f },
    { 16.2557678f, 7.60508442f },
    { 18.1667023f, 7.80664825f },
    { 11.1798162f, 1.69625676f },
    { 17.9573212f, 6.68563557f }
};
static const ICE::Quad faces[19] = {
    { 1, 2, 3, 0 },
    { 5, 6, 7, 4 },
    { 17, 18, 19, 16 },
    { 15, 16, 19, 14 },
    { 14, 19, 20, 13 },
    { 13, 20, 21, 12 },
    { 12, 21, 22, 23 },
    { 11, 12, 23, 10 },
    { 9, 10, 23, 8 },
    { 33, 34, 24, -1 },
    { 24, 31, 32, 33 },
    { 24, 25, 30, 31 },
    { 27, 28, 29, -1 },
    { 35, 36, 29, -1 },
    { 37, 35, 29, 30 },
    { 38, 37, 26, 27 },
    { 36, 27, 29, -1 },
    { 37, 30, 25, 26 },
    { 38, 27, 36, -1 }
};

/// Beats of one pulse of the logo (the beat counter wraps at this).
enum { kBeatsPerPulse = 60 };

/**
  \brief The logo at its default position, top right of the screen.
*/
// 0x839463A0
ICEWidgetLogo::ICEWidgetLogo()
: mX(600.0f),
  mY(35.0f),
  mBeatCount(0)
{
}

/**
  \brief Draws the logo's faces, scaled by a pulse of the beat counter, and advances the counter.
*/
// 0x839463C8
void ICEWidgetLogo::Render()
{
    // Scale 0.8 for half of each pulse, rising to 1.0 and back in the other half.
    float pulse = ICE::Max(0.0f, ICE::Sin(ICE::RevToAng(mBeatCount * (1.0f / kBeatsPerPulse))));
    ICE::Poly poly;
    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 1.0f;
    float scale = pulse * 0.2f + 0.8f;
    mBeatCount = (mBeatCount + 1) % kBeatsPerPulse;

    for (int faceIndex = 0; faceIndex < (int)(sizeof(faces) / sizeof(faces[0])); ++faceIndex)
    {
        const ICE::Quad &face = faces[faceIndex];
        // The logo's origin is 16 pixels left of and above (mX, mY); screen y points down.
        float originX = mX - 16.0f;
        float originY = mY - 16.0f;
        if (face.p3 < 0)
        {
            // A triangle: the fourth vertex repeats the first.
            poly.Vertices[0].x = poly.Vertices[3].x = verts[face.p0].x * scale + originX;
            poly.Vertices[0].y = originY - verts[face.p0].y * scale;
            poly.Vertices[1].x = verts[face.p1].x * scale + originX;
            poly.Vertices[1].y = originY - verts[face.p1].y * scale;
            poly.Vertices[2].x = verts[face.p2].x * scale + originX;
            poly.Vertices[2].y = originY - verts[face.p2].y * scale;
            poly.Vertices[3].y = poly.Vertices[0].y;
        }
        else
        {
            poly.Vertices[0].x = verts[face.p0].x * scale + originX;
            poly.Vertices[0].y = originY - verts[face.p0].y * scale;
            poly.Vertices[1].x = verts[face.p1].x * scale + originX;
            poly.Vertices[1].y = originY - verts[face.p1].y * scale;
            poly.Vertices[2].x = verts[face.p2].x * scale + originX;
            poly.Vertices[2].y = originY - verts[face.p2].y * scale;
            poly.Vertices[3].x = verts[face.p3].x * scale + originX;
            poly.Vertices[3].y = originY - verts[face.p3].y * scale;
        }
        ICE::Vector4 color(128.0f, 128.0f, 128.0f, 255.0f);
        TheICERenderer->RenderPoly(&poly, &color, &color, ICE::eAlpha, NULL);
    }
}
