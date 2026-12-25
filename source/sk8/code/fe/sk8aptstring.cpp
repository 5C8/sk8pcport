// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::SkateAptString: a text string of the Apt (Flash) front end drawn with the game's font, broken into lines
/// for multi-line text fields.

#include "sk8aptstring.h"

#include "Localizer/localizer.hpp"
#include "render/font/font.h"
#include "render/graphicsman.h"
#include "fe/apt/aptconstants.h"
#include "fe/apt/aptintegration.h"

namespace Sk8 {
namespace FE {

/// Most lines a multi-line string is broken into (the size of LineOffsets).
#define MAX_LINES 20

// 0x837BD360
/**
  \brief Takes the text of a string field: a leading # marks a literal string, anything else is a localization
         key. Multi-line fields are broken at spaces (when a line grows wider than the field) and at ^ (always).
  \param pASP             The string field; gets back the text width and height, the line count and (unless
                          the box has no alignment) the box size.
  \param pFont            The font the text is measured with.
  \param lineXOffset      Horizontal offset of the lines.
  \param lineYOffset      Vertical offset of the lines.
  \param lineHeightScale  Scale of the line height.
*/
#line 27
SkateAptString::SkateAptString(AptAllocateStringParameters *pASP, Sk8::Render::cFont *pFont, float lineXOffset, float lineYOffset, float lineHeightScale)
: Font(pFont), TextPos(), Alignment(pASP->eAlignment), FontColour(), FontHeight(pASP->fFontHeight), LineHeightScale(lineHeightScale), LineXOffset(lineXOffset), LineYOffset(lineYOffset), NumLines(1), LineBuffer(NULL), LastTransform(), LastColourScale(), LastColourTranslate(), RequestedDelete(false)
{
    XCORE_ASSERT(pASP->szString);

    unsigned short *pLocalizedString = NULL;
    char *packedString = const_cast<char *>(pASP->szString);
    if (pASP->szString[0] != '#')
    {

        unsigned int hash = EA::Localizer::LocalizerManager::StringHash(pASP->szString);
        packedString = EA::Localizer::LocalizerManager::GetPackedString(hash, true);
        SK8_ONLINE(if (const char *online = Sk8Online::MenuText(pASP->szString, pASP->nColour)) packedString = const_cast<char *>(online);)
    }
    else
    {
        // A literal string: skip the #.
        packedString = const_cast<char *>(pASP->szString) + 1;
    }

    int length = rw::core::stdc::StringLength(packedString) + 1;
    pLocalizedString = new (kMemCategory_FE, "apt-string", EA::Allocator::MEM_PERM) unsigned short[length];
    EA::Localizer::LocalizerManager::PackedToUCS2(pLocalizedString, length, packedString);

    XCORE_ASSERT(pLocalizedString);
    LineBuffer = pLocalizedString;

    FontColour = AptIntegration::ConvertColour(pASP->nColour);

    float textBoxWidth = pASP->x1 - pASP->x0;
    float textBoxHeight = pASP->y1 - pASP->y0;
    rw::math::vpu::Vector2 baseScale = pFont->GetBaseScale();
    float stringHeight = pFont->GetMaxCharHeight() * FontHeight;


    if (pASP->bMultiline)
    {

        LineOffsets[0] = LineBuffer;

        int curLine = 1;
        unsigned int lastPossibleBreakLocation = 0;
        float curLineTextExtent = 0.0f;

        bool doBreak = false;

        unsigned int curChar = 0;
        unsigned int lineBufferLength = StringLength(LineBuffer);

        // The current line, copied out to be measured.
        unsigned short *localLineBuffer = new (kMemCategory_FE, "apt-string", 0) unsigned short[length];
        int localOffset = 0;

        while (curChar < lineBufferLength)
        {
            if (LineBuffer[curChar] == '^')
            {
                lastPossibleBreakLocation = curChar;
                doBreak = true;
            }
            else if (LineBuffer[curChar] == ' ')
            {
                lastPossibleBreakLocation = curChar;
            }


            for (unsigned int c = 0; c < curChar + 1 - localOffset; ++c)
            {
                localLineBuffer[c] = LineBuffer[localOffset + c];
            }
            localLineBuffer[curChar + 1 - localOffset] = 0;
            curLineTextExtent = pFont->TextExtent(FontHeight * baseScale.GetX(), FontHeight * baseScale.GetY(), localLineBuffer);

            if (curLineTextExtent > textBoxWidth && lastPossibleBreakLocation != 0)
            {
                doBreak = true;
            }

            if (doBreak)
            {
                XCORE_ASSERT(curLine < MAX_LINES);
                XCORE_ASSERT(lastPossibleBreakLocation != 0);
                LineBuffer[lastPossibleBreakLocation] = 0;


                if (lastPossibleBreakLocation == lineBufferLength)
                {
                    break;
                }


                localOffset = lastPossibleBreakLocation + 1;
                LineOffsets[curLine] = &LineBuffer[lastPossibleBreakLocation + 1];
                curLine++;
                curLineTextExtent = 0.0f;
                lastPossibleBreakLocation = 0;
                doBreak = false;
            }

            curChar++;
        }

        delete[] localLineBuffer;

        MaxVisibleLines = curLine;















    }
    else
    {
        float stringWidth = pFont->TextExtent(FontHeight * baseScale.GetX(), FontHeight * baseScale.GetY(), pLocalizedString);

        // Without box alignment the line is cut to the box; else the box takes the text's width.
        if (pASP->eBoxAlignment == AptStringAlignment_None)
        {
            stringWidth = FixSingleLine(LineBuffer, textBoxWidth);
        }
        else
        {
            textBoxWidth = stringWidth;
        }


        XCORE_ASSERT(this->NumLines == 1);
        LineOffsets[0] = LineBuffer;
        MaxVisibleLines = NumLines;
    }

    TextPos = xcore::tRect(pASP->x0, pASP->y0, textBoxWidth, textBoxHeight);



    pASP->nMaxScroll = MaxVisibleLines;
    pASP->fTextWidth = textBoxWidth;
    pASP->fTextHeight = stringHeight;
    pASP->fStrLen = textBoxWidth;


    if (pASP->eBoxAlignment != AptStringAlignment_None)
    {
        pASP->x1 = pASP->x0 + textBoxWidth;
        pASP->y1 = pASP->y0 + textBoxHeight;
    }

    LastTransform = rw::math::vpu::GetMatrix44_Identity();
    LastColourScale = xcore::tRGBA(1.0f, 0.0f, 0.0f, 1.0f);
    LastColourTranslate = xcore::tRGBA(1.0f, 0.0f, 0.0f, 1.0f);

}

// 0x837BDBF8
/**
  \brief Keeps the transform and colours and the offsets and line height scale of the font's file mapping, then
         draws the string.
  \param textTransform    The text transform.
  \param colourScale      The colour scale.
  \param colourTranslate  The colour translation.
  \param overrideZDepth   Passed on (unused).
  \param zDepth           Passed on (unused).
*/
#line 189
void SkateAptString::Draw(const rw::math::vpu::Matrix44 &textTransform, xcore::tRGBA &colourScale, xcore::tRGBA &colourTranslate, bool overrideZDepth, float zDepth)
{

    LastTransform = textTransform;
    LastColourScale = colourScale;
    LastColourTranslate = colourTranslate;

    Sk8::Render::cFont *pFont = Font;


    const Sk8::Render::tFontFileMapping *fileMapping = Sk8::Render::GfxMan->fontMan->GetFontFileMapping(pFont);
    LineXOffset = fileMapping->offsetX;
    LineYOffset = fileMapping->offsetY;
    LineHeightScale = fileMapping->scaleLineHeight;


    Draw(pFont, -1.0f, overrideZDepth, zDepth);
}

// 0x837BDCE0
/**
  \brief Draws the lines with the last transform and colours, aligned in the text box.
  \param pFont           The font.
  \param alpha           The alpha to draw with; -1 keeps the colour's.
  \param overrideZDepth  Unused.
  \param zDepth          Unused.
*/
#line 209
void SkateAptString::Draw(Sk8::Render::cFont *pFont, float alpha, bool overrideZDepth, float zDepth)
{
    xcore::tRGBA colour = FontColour * LastColourScale + LastColourTranslate;

    if (alpha != -1.0f)
    {
        colour.Alpha() = alpha;
    }


    pFont->SetColor(colour);
    pFont->SetScale(FontHeight, FontHeight);
    pFont->SetTransformationMatrix(LastTransform);

    float lineHeight = pFont->GetMaxCharHeight() * FontHeight * LineHeightScale;

    int lineCount = 0;

    float xPos = 0.0f;
    float yPos = 0.0f;

    while (lineCount < MaxVisibleLines)
    {
        unsigned short *pLine = LineOffsets[lineCount];



        switch (Alignment)
        {
        case AptStringAlignment_Right:
            {
                xPos = TextPos.X + LineXOffset + (TextPos.W - pFont->TextExtent(pLine));
                break;
            }

        case AptStringAlignment_Center:
            {
                xPos = TextPos.X + LineXOffset + 0.5f * (TextPos.W - pFont->TextExtent(pLine));
                break;
            }

        case AptStringAlignment_Justify:
            {
                XCORE_ASSERT_MSG(false, "We don't support justified text");
                break;
            }

        case AptStringAlignment_None:
            {
                xPos = TextPos.X + LineXOffset + 0.5f * (TextPos.W - pFont->TextExtent(pLine));
                break;
            }

        case AptStringAlignment_Left:
        default:
            {
                xPos = TextPos.X + LineXOffset;
                break;
            }
        }



        yPos = FontHeight + TextPos.Y + LineYOffset + lineHeight * lineCount;

        pFont->SetTestDepth(true);
        pFont->Text(xPos, yPos, kDepthGeoNormal, pLine);
        pFont->SetTestDepth(false);

        lineCount++;
    }

    pFont->ClearTransformationMatrix();
}

// 0x837BE028
/**
  \brief Cuts a line where it gets wider than a box.
  \param pString   The line (cut in place).
  \param boxWidth  The box width.
  \return          The width of the line kept.
*/
#line 284
float SkateAptString::FixSingleLine(unsigned short *pString, float boxWidth)
{
    int index = 0;
    float pixels = 0.0f;
    float advance = 0.0f;

    while (pString[index] != 0)
    {
        // The font advances only know 8 bit characters.
        advance = Font->CharAdvance(static_cast<char>(pString[index]), true) * FontHeight;
        pixels += advance;



        if (pixels > boxWidth)
        {
            pString[index] = 0;
            return pixels - advance;
        }
        index++;
    }

    return pixels;
}

// 0x837BE120
/**
  \brief The number of 16 bit characters of a string.
  \param string  The string.
  \return        The length.
*/
#line 309
unsigned int SkateAptString::StringLength(unsigned short *string) const
{
    unsigned int length = 0;
    while (*string != 0)
    {
        string++;
        length++;
    }
    return length;
}

// 0x837BE168
#line 320
SkateAptString::~SkateAptString()
{
    XCORE_ASSERT(this->LineBuffer);
    delete[] LineBuffer;
}

} // namespace FE
} // namespace Sk8
