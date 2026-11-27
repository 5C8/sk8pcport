// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::SkateAptString: text string of the Apt front end drawn with the game's fonts.

#ifndef FE_SK8APTSTRING_H
#define FE_SK8APTSTRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "apt.h"  // AptAllocateStringParameters, AptStringAlignment
#include "xcore/impl/colour.h"
#include "xcore/impl/rect.h"

namespace Sk8 {
namespace Render {

class cFont;

} // namespace Render

namespace FE {

/// Text string of the Apt (Flash) front end drawn with the game's font (272 bytes): the constructor takes the text of
/// an AptAllocateStringParameters (a leading # marks a literal string, anything else is a localizer key) as 16 bit
/// characters in LineBuffer and breaks multi-line strings at spaces and ^ into up to 20 lines (LineOffsets), Draw
/// renders the lines with the font offsets and scale of the font file mapping and the last transform and colours (the
/// second Draw caches them first), FixSingleLine cuts a line at the box width using the font's character advances,
/// StringLength counts the 16 bit characters; ExternalUse and RequestedDelete are flags of the Apt string interface.
class SkateAptString
{
    Sk8::Render::cFont *Font;
    xcore::tRect TextPos;
    AptStringAlignment Alignment;
    xcore::tRGBA FontColour;
    float FontHeight;
    float LineHeightScale;
    float LineXOffset;
    float LineYOffset;
    int MaxVisibleLines;
    int NumLines;
    unsigned short *LineOffsets[20];
    unsigned short *LineBuffer;
    rw::math::vpu::Matrix44 LastTransform;
    xcore::tRGBA LastColourScale;
    xcore::tRGBA LastColourTranslate;
    bool ExternalUse;
    bool RequestedDelete;

public:
    SkateAptString(AptAllocateStringParameters *pASP, Sk8::Render::cFont *pFont, float lineXOffset, float lineYOffset, float lineHeightScale);

    ~SkateAptString();

private:
    float FixSingleLine(unsigned short *pString, float boxWidth);

    unsigned int StringLength(unsigned short *string) const;

public:
    void Draw(Sk8::Render::cFont *pFont, float alpha, bool overrideZDepth, float zDepth);

    void Draw(const rw::math::vpu::Matrix44 &textTransform, xcore::tRGBA &colourScale, xcore::tRGBA &colourTranslate, bool overrideZDepth, float zDepth);

    void SetRequestingDelete();

    bool HasRequestedDelete() const;

    void SetExternalUse(bool);

    bool IsExternallyUsed() const;

    xcore::tRGBA GetFontColour();
};

} // namespace FE
} // namespace Sk8

#endif // FE_SK8APTSTRING_H
