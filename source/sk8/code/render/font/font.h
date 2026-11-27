// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render::cFont: a bitmap font (glyph table and texture) that draws, formats and measures text on screen.

#ifndef RENDER_FONT_FONT_H
#define RENDER_FONT_FONT_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdarg.h>
#include <stdio.h>

#include "renderengine/device.h"
#include "renderengine/texture2d.h"
#include "renderengine/vertexiterator.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/matrix44_operation_platform_inline.h"
#include "rw/math/vpu/detail/matrix44_type_inline.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/vector2.h"
#include "xcore/containers/xstring.h"
#include "xcore/impl/colour.h"
#include "xcore/impl/rect.h"

namespace Sk8 {
namespace Render {

struct tShape;

} // namespace Render
} // namespace Sk8

class cEffectList;
namespace renderengine {

class VertexDescriptor;

} // namespace renderengine

namespace xcore {

struct tRect;

} // namespace xcore

namespace Sk8 {
namespace Render {

/// Bitmap font loaded from a font file: a table of glyphs (metrics and texture coordinates) and the texture
/// they sit in. Draws text (optionally with a drop shadow) at a position, scaled by a base scale times the
/// current scale, centered or right-aligned, and measures text extents. Used for debug text, menus and HUD
/// overlays.
class cFont
{
public:
    /// One character of the font: its code, size and texture position, and the pen advance and offsets.
    struct tGlyph
    {
        unsigned short code;
        float width;
        float height;
        float u;
        float v;
        float advance;
        float xoffset;
        float yoffset;
    };

    /// Pixel format of the font texture: 8-bit luminance or 32-bit ARGB.
    enum eFONTTYPE
    {
        FONTTYPE_INVALID = 0,
        FONTTYPE_8BIT = 1,
        FONTTYPE_32BIT = 2,
    };

    typedef renderengine::VertexIterator2<renderengine::VertexTypeFloat3,renderengine::VertexTypeFloat2> VertexIterator32;
private:
    int m_numGlyphs;
    cFont::tGlyph *m_glyphs;
    int m_firstCode;
    int m_lastLinearCode;
    int m_maxCharHeight;
    rw::math::vpu::Vector2 m_offset;
    float m_UVScaleX;
    float m_UVScaleY;
    bool m_drawShadow;
    bool m_testDepth;
    bool m_writeDepth;
    rw::math::vpu::Vector2 m_shadowOffset;
    rw::math::vpu::Vector2 m_baseScale;
    float m_scaleX;
    float m_scaleY;
    xcore::tRGBA m_color;
    xcore::tRGBA m_shadowColor;
    xcore::tRGBA m_colorToUse;
    xcore::tRGBA m_outlineColor;
    rw::math::vpu::Matrix44 m_mat;
    rw::math::vpu::Matrix44 m_matTranspose;
    cFont::eFONTTYPE m_fontType;
    cEffectList *m_fontEffectList;
    renderengine::VertexDescriptor *m_vertexDescriptor;
    renderengine::Texture *m_texture;

public:
    cFont(const char *name);

    cFont();

    ~cFont();

    void LoadFont(const char *name, const float uvPadding);

    void Purge();

    // 0x82F08AF0
    void SetBaseScale(const rw::math::vpu::Vector2 &scale)
    {
        m_baseScale = scale;
        ClearScale();
    }

    // 0x838314F8
    const rw::math::vpu::Vector2 &GetBaseScale() const
    {
        return m_baseScale;
    }

    /// Sets the current scale to the base scale times (sx, sy).
    // 0x82A75688
    void SetScale(float sx, float sy)
    {
        m_scaleX = m_baseScale.X() * sx;
        m_scaleY = m_baseScale.Y() * sy;
    }

    /// Sets the current scale to the base scale times scale.
    // 0x82A75730
    void SetScale(const rw::math::vpu::Vector2 &scale)
    {
        m_scaleX = m_baseScale.X() * scale.X();
        m_scaleY = m_baseScale.Y() * scale.Y();
    }

    /// Resets the current scale to the base scale.
    // 0x82BF3020
    void ClearScale()
    {
        m_scaleX = m_baseScale.X();
        m_scaleY = m_baseScale.Y();
    }

    /// The current scale relative to the base scale (what SetScale was given).
    // 0x82A75798
    rw::math::vpu::Vector2 GetScale() const
    {
        return rw::math::vpu::Vector2(m_scaleX / m_baseScale.X(), m_scaleY / m_baseScale.Y());
    }

    /// Sets the transformation applied to the text (its transpose is kept as well).
    // 0x83831508
    void SetTransformationMatrix(const rw::math::vpu::Matrix44 &m)
    {
        m_mat = m;
        m_matTranspose = rw::math::vpu::Transpose(m);
    }

    rw::math::vpu::Matrix44 &GetTransformationMatrix();

    // 0x83831558
    void ClearTransformationMatrix()
    {
        m_mat = rw::math::vpu::GetMatrix44_Identity();
        m_matTranspose = rw::math::vpu::GetMatrix44_Identity();
    }

    // 0x8288A280
    void SetColor(const xcore::tRGBA &clr)
    {
        m_color = clr;
    }

    // 0x82EF50B8
    xcore::tRGBA GetColor() const
    {
        return m_color;
    }

    // 0x82880588
    void SetDrawShadow(bool ds)
    {
        m_drawShadow = ds;
    }

    void SetShadowColor(const xcore::tRGBA &);

    xcore::tRGBA GetShadowColour() const;

    void SetShadowOffset(const rw::math::vpu::Vector2 &);

    void ClearShadowOffset();

    const rw::math::vpu::Vector2 &GetShadowOffset() const;

    // 0x82DF1838
    void SetTestDepth(bool test)
    {
        m_testDepth = test;
    }

    bool GetTestDepth();

    // 0x82DF1848
    void SetWriteDepth(bool write)
    {
        m_writeDepth = write;
    }

    bool GetWriteDepth();

    /// Height of the tallest character at the base scale.
    // 0x82ADED48
    float GetMaxCharHeight() const
    {
        return m_baseScale.Y() * (float)m_maxCharHeight;
    }

    float CharAdvance(char c, bool baseScale) const;

    // 0x82BFDD58
    void Print(float x, float y, const char *str)
    {
        Text(x, y, str);
    }

    void Printf(float x, float y, const char *fmt, ...);

    /// Draws a string of T (char or unsigned short characters) at (x, y), depth 1.
    // 0x82A2CA30: Text<char>
    template <typename T>
    void Text(float x, float y, const T *txt)
    {
        Text(x, y, 1.0f, txt);
    }

    template <typename T>
    void Text(float x, float y, float z, const T *str);

    void Text(float, float, const rw::math::vpu::Vector2 &, const char *);

    void Textf(float, float, const rw::math::vpu::Vector2 &, const char *, ...);

    void Textf(float, float, float, float, const char *, ...);

    /**
      \brief Formats text (vsprintf style) and draws it at (x, y).
      \param x    Left edge.
      \param y    Top edge.
      \param fmt  Format string; the arguments follow.
    */
    // 0x82880598
    void Textf(float x, float y, const char *fmt, ...)
    {
        va_list va;
        va_start(va, fmt);
        VTextf(x, y, fmt, va);
        va_end(va);
    }

    void VTextf(float, float, const rw::math::vpu::Vector2 &, const char *, char *);

    void VTextf(float, float, float, float, const char *, char *);

    void VTextf(float x, float y, const char *fmt, char *va);

    void CenterText(float, float, const rw::math::vpu::Vector2 &, const char *);

    void CenterText(float, float, float, float, const char *);

    void CenterText(float x, float y, float z, const char *txt);

    void CenterText(float x, float y, const char *txt);

    void CenterTextf(float, float, const rw::math::vpu::Vector2 &, const char *, ...);

    /**
      \brief Formats text and draws it centered on (x, y), scaled by (sx, sy) times the base scale; the scale
             is reset to the base scale afterwards.
      \param x    Horizontal center.
      \param y    Vertical position.
      \param sx   Horizontal scale.
      \param sy   Vertical scale.
      \param fmt  Format string; the arguments follow.
    */
    // 0x82BF3060
    void CenterTextf(float x, float y, float sx, float sy, const char *fmt, ...)
    {
        va_list va;
        va_start(va, fmt);
        SetScale(sx, sy);
        VCenterTextf(x, y, fmt, va);
        va_end(va);
        ClearScale();
    }

    /**
      \brief Formats text and draws it centered on (x, y).
      \param x    Horizontal center.
      \param y    Vertical position.
      \param fmt  Format string; the arguments follow.
    */
    // 0x82BEA060
    void CenterTextf(float x, float y, const char *fmt, ...)
    {
        va_list va;
        va_start(va, fmt);
        VCenterTextf(x, y, fmt, va);
        va_end(va);
    }

    void VCenterTextf(float, float, const rw::math::vpu::Vector2 &, const char *, char *);

    void VCenterTextf(float, float, float, float, const char *, char *);

    void VCenterTextf(float x, float y, const char *fmt, char *va);

    void RightText(float, float, const rw::math::vpu::Vector2 &, const char *);

    void RightText(float, float, float, float, const char *);

    void RightText(float x, float y, const char *txt);

    void RightTextf(float, float, const rw::math::vpu::Vector2 &, const char *, ...);

    void RightTextf(float, float, float, float, const char *, ...);

    /**
      \brief Formats text and draws it right-aligned to x.
      \param x    Right edge.
      \param y    Vertical position.
      \param fmt  Format string; the arguments follow.
    */
    // 0x82BEA0B0
    void RightTextf(float x, float y, const char *fmt, ...)
    {
        va_list va;
        va_start(va, fmt);
        VRightTextf(x, y, fmt, va);
        va_end(va);
    }

    void VRightTextf(float, float, const rw::math::vpu::Vector2 &, const char *, char *);

    void VRightTextf(float, float, float, float, const char *, char *);

    void VRightTextf(float x, float y, const char *fmt, char *va);

    const cFont::tGlyph *FindChar(int c) const;

    template <typename T>
    float TextExtent(float sx, float sy, const T *str) const;

    template <typename T>
    float TextExtent(float sx, float sy, const T *str, xcore::tRect *rect) const;

    /// Width of a string of T at the current scale.
    // 0x82A750B0: TextExtent<char>
    // 0x83841308: TextExtent<unsigned short> (an unoptimized copy)
    template <typename T>
    float TextExtent(const T *str) const
    {
        return TextExtent(m_scaleX, m_scaleY, str);
    }

    /// Width of a string of T at the current scale; rect (if not NULL) receives its bounding box.
    // 0x830B4AA8: TextExtent<char>
    template <typename T>
    float TextExtent(const T *str, xcore::tRect *rect) const
    {
        return TextExtent(m_scaleX, m_scaleY, str, rect);
    }

    float TextExtentf(const char *fmt, ...) const;

private:
    void LinkFont(const char *data, const float uvPadding);

    void DownloadTexture(const char *data);

    void DownloadTexture_L8(renderengine::Texture2D::Parameters &textureParameters, tShape *shape);

    void DownloadTexture_ARGB8888(renderengine::Texture2D::Parameters &textureParameters, tShape *shape);

    void Drawstring(float x, float y, float z, const unsigned short *str, const bool shadow, const bool outline);

    void Drawstring(float x, float y, float z, const char *str, const bool shadow, const bool outline);

    template <typename T>
    void DrawstringLocal(float x, float y, float z, const T *str, const bool shadow, const bool outline);

    void InitGraphics();

    unsigned int StringLength(unsigned short *string) const;

    unsigned int StringLength(char *string) const;
};

const void *tShape_data(const tShape *shp);

void vformatf(const char *fmt, char *va, xcore::xstring<37,0> &out);

extern cFont::tGlyph tMissingCharGlyph;

/**
  \brief Width of a string from the left-most to the right-most glyph edge, at the scale (sx, sy).
  \param sx   Horizontal scale.
  \param sy   Vertical scale (unused: the extent is horizontal only).
  \param str  Characters (char or unsigned short), zero-terminated; codes the font lacks are skipped.
  \return     The width.
*/
// 0x82A70DA0: TextExtent<char>
// 0x83841180: TextExtent<unsigned short> (an unoptimized copy)
template <typename T>
inline float cFont::TextExtent(float sx, float sy, const T *str) const
{
    float x = 0.0f;
    float rX = 0.0f;
    float rW = 0.0f;

    while (*str != 0)
    {
        const tGlyph *c = FindChar(*str);
        if (c != NULL)
        {
            // Left-most and right-most glyph edges so far, then the pen advance.
            rX = (rX < x + c->xoffset * sx) ? rX : x + c->xoffset * sx;
            rW = (rW > x + (c->xoffset + c->width) * sx) ? rW : x + (c->xoffset + c->width) * sx;
            x += c->advance * sx;
        }

        ++str;
    }

    return rW - rX;
}

/**
  \brief Draws a string at (x, y, z), offset by the font offset at the current scale, after its drop shadow
         when shadows are on.
  \param x    Left edge.
  \param y    Top edge.
  \param z    Depth.
  \param str  Characters (char or unsigned short), zero-terminated.
*/
// 0x82A29360: Text<char>
// 0x83841348: Text<unsigned short> (an unoptimized copy)
template <typename T>
inline void cFont::Text(float x, float y, float z, const T *str)
{
    float xPos = x + m_offset.X() * m_scaleX;
    float yPos = y + m_offset.Y() * m_scaleY;

    if (m_drawShadow)
    {
        float xPosShadow = xPos + m_shadowOffset.X();
        float yPosShadow = yPos + m_shadowOffset.Y();
        Drawstring(xPosShadow, yPosShadow, z, str, true, false);
    }

    Drawstring(xPos, yPos, z, str, false, false);
}

/**
  \brief Bounding box of a string at the scale (sx, sy): left-most and top-most glyph edges in rect->X and
         rect->Y, width and height in rect->W and rect->H.
  \param sx    Horizontal scale.
  \param sy    Vertical scale.
  \param str   Characters (char or unsigned short), zero-terminated; codes the font lacks are skipped.
  \param rect  Receives the box; NULL when only the width is wanted.
  \return      The width.
*/
// 0x830A5798: TextExtent<char>
template <typename T>
inline float cFont::TextExtent(float sx, float sy, const T *str, xcore::tRect *rect) const
{
    xcore::tRect temp(0.0f, 0.0f, 0.0f, 0.0f);
    if (rect == NULL)
        rect = &temp;

    rect->X = 0.0f;
    rect->Y = 0.0f;
    rect->W = 0.0f;
    rect->H = 0.0f;

    float x = 0.0f;
    while (*str != 0)
    {
        const tGlyph *c = FindChar(*str);
        if (c != NULL)
        {
            // Grow the box (W and H hold the right and bottom edges until the end) to the glyph.
            rect->X = (rect->X < x + c->xoffset * sx) ? rect->X : x + c->xoffset * sx;
            rect->Y = (rect->Y < c->yoffset * sy) ? rect->Y : c->yoffset * sy;
            rect->W = (rect->W > x + (c->xoffset + c->width) * sx) ? rect->W : x + (c->xoffset + c->width) * sx;
            rect->H = (rect->H > (c->yoffset + c->height) * sy) ? rect->H : (c->yoffset + c->height) * sy;
            x += c->advance * sx;
        }

        ++str;
    }

    rect->W -= rect->X;
    rect->H -= rect->Y;
    return rect->W;
}

/**
  \brief Formats text (vsprintf style, into a 4096-byte static buffer) and prints it at (x, y).
  \param x    Left edge.
  \param y    Top edge.
  \param fmt  Format string; the arguments follow.
*/
// 0x82A2DF18
inline void cFont::Printf(float x, float y, const char *fmt, ...)
{
    static char buf[4096];

    va_list va;
    va_start(va, fmt);
    vsprintf(buf, fmt, va);
    va_end(va);

    Print(x, y, buf);
}

} // namespace Render
} // namespace Sk8

#endif // RENDER_FONT_FONT_H
