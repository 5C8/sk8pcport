// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cRGBTitleMenuItem: a menu title row showing a caption and a swatch of the colour it edits.

#include "rgbtitle.h"

#include "render/font/font.h"
#include "render/simpledraw.h"
#include "util/menu/menu.h"
#include "util/menu/menusys.h"
#include "rw/math/fpu/scalar.h"
#include "xcore/impl/rect.h"

// The colour swatch at the right end of the row.
static const float kRGBTitleBoxW = 20.0f;
static const float kRGBTitleBoxH = 17.0f;

// 0x830A1B38
cRGBTitleMenuItem::cRGBTitleMenuItem(const char *cap, xcore::tRGBA *c)
    : cMenuItem(-1)
    , Color(c)
    , Caption(cap)
{
}

// 0x830A1B98
int cRGBTitleMenuItem::canHaveFocus()
{
    return 0;
}

/**
  \brief Sizes the row: the caption plus padding, at least kMinMenuWidth wide, and room for the
         swatch (padding on both sides, a gap and the swatch's width); at least as high as the
         swatch plus padding.
  \return  The row's size (X and Y 0).
*/
// 0x830B8930
xcore::tRect cRGBTitleMenuItem::preRender()
{
    const char *caption = Caption;
    xcore::tRect size;
    size.X = size.Y = 0.0f;
    size.H = getFont().GetMaxCharHeight();
    size.W = (caption != NULL) ? getFont().TextExtent(caption) : 0.0f;

    // The binary adds the folded constants 50.0 and 27.0.
    size.H += kMenuWidthPad;
    size.W = rw::math::Max(size.W, kMinMenuWidth) + (3.0f * kMenuWidthPad + kRGBTitleBoxW);
    size.H = rw::math::Max(size.H, kRGBTitleBoxH + kMenuWidthPad);
    return size;
}

/**
  \brief Draws the caption, then the swatch (a quad in the current colour) at the right edge.
  \param rect                The row's rectangle.
  \param forceSelectedStyle  Draw the caption in the selected style.
*/
// 0x830C16D0
void cRGBTitleMenuItem::renderForced(const xcore::tRect &rect, bool forceSelectedStyle)
{
    textRender(rect, Caption, NULL, NULL, forceSelectedStyle);

    const float left = rect.X + rect.W - kMenuWidthPad - kRGBTitleBoxW;
    const float top = rect.Y + 7.0f;
    const rw::math::vpu::Vector4 verts[4] =
    {
        rw::math::vpu::Vector4(left, top, 1.0f, 1.0f),
        rw::math::vpu::Vector4(left, top + kRGBTitleBoxH, 1.0f, 1.0f),
        rw::math::vpu::Vector4(left + kRGBTitleBoxW, top, 1.0f, 1.0f),
        rw::math::vpu::Vector4(left + kRGBTitleBoxW, top + kRGBTitleBoxH, 1.0f, 1.0f),
    };
    Sk8::Render::SimpleDraw::TriStrip drawMe(4, verts, *Color);
    drawMe.Draw();
}
