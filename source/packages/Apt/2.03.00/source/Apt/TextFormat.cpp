// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TextFormat: making text formats (from new TextFormat's arguments, or as a copy) and merging the
/// set fields of one into another.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary and Apt 3.02.02
/// TextFormat.cpp (without leading and tracking). The destructor (0x83A09678) is the compiler's.

#include "_Apt.h"
#include "TextFormat.h"

/**
  \brief Makes a text format from the arguments of new TextFormat (undefined font and alignment
         leave them unset; bold, italic and underline are set only for 0 or 1).
*/
// 0x83A23BB8
TextFormat::TextFormat(AptValue *pFName, float fFonstSize, unsigned int nFontColor, int isBold, int isItalic, int isUnderline, int nUrl, int nTarget,
                       AptValue *pStringAlignment, int nLMargin, int nRMargin, int nIndentation, int nLeading)
{
    fSize = fFonstSize;
    nColor = nFontColor;
    nFontStyle = AptFontStyle_None;

    if (isBold == 0)
    {
        nFontStyle |= AptFontStyle_isBoldSet;
    }
    if (isBold == 1)
    {
        nFontStyle |= (AptFontStyle_Bold | AptFontStyle_isBoldSet);
    }

    if (isItalic == 0)
    {
        nFontStyle |= AptFontStyle_isItalicSet;
    }
    if (isItalic == 1)
    {
        nFontStyle |= (AptFontStyle_Italic | AptFontStyle_isItalicSet);
    }

    if (isUnderline == 0)
    {
        nFontStyle |= AptFontStyle_isUnderlineSet;
    }
    if (isUnderline == 1)
    {
        nFontStyle |= (AptFontStyle_Underline | AptFontStyle_isUnderlineSet);
    }

    nIndent = nIndentation;
    nLeftMargin = nLMargin;
    nRightMargin = nRMargin;

    if (!pFName->isUndefined())
    {
        pFName->toString(pFontName);
    }

    if (!pStringAlignment->isUndefined())
    {
        EAStringC szBuf;
        pStringAlignment->toString(szBuf);

        if (szBuf == "left" || szBuf == "true")
        {
            eAlignment = AptStringAlignment_Left;
        }
        else if (szBuf == "center")
        {
            eAlignment = AptStringAlignment_Center;
        }
        else if (szBuf == "right")
        {
            eAlignment = AptStringAlignment_Right;
        }
        else    // "false", "none" or anything else
        {
            eAlignment = AptStringAlignment_None;
        }
    }
    else
    {
        eAlignment = AptStringAlignment_None;
    }
}

/**
  \brief Makes a text format with nothing set, then takes the set fields of another.
  \param pNewTextObj  The other text format.
*/
// 0x83A0FE30
TextFormat::TextFormat(const TextFormat *pNewTextObj) :
    pFontName(""),
    fSize(-1.0f),
    nColor(-1),
    eAlignment(AptStringAlignment_None),
    nFontStyle(AptFontStyle_None),
    nIndent(-1),
    nLeftMargin(-1),
    nRightMargin(-1)
{
    copyTextFormatObj(pNewTextObj);
}

/**
  \brief Takes the set fields of another text format.
  \param pNewTextObj  The other text format.
*/
// 0x83A07598
void TextFormat::copyTextFormatObj(const TextFormat *pNewTextObj)
{
    if (pNewTextObj->eAlignment != AptStringAlignment_None)
    {
        eAlignment = pNewTextObj->eAlignment;
    }
    if (pNewTextObj->nColor != -1)
    {
        nColor = pNewTextObj->nColor;
    }
    if (pNewTextObj->pFontName != "")
    {
        pFontName = pNewTextObj->pFontName;
    }
    if (pNewTextObj->fSize != -1)
    {
        fSize = pNewTextObj->fSize;
    }
    if (pNewTextObj->nFontStyle != AptFontStyle_None)
    {
        nFontStyle = pNewTextObj->nFontStyle;
    }
    if (pNewTextObj->nIndent != -1)
    {
        nIndent = pNewTextObj->nIndent;
    }
    if (pNewTextObj->nLeftMargin != -1)
    {
        nLeftMargin = pNewTextObj->nLeftMargin;
    }
    if (pNewTextObj->nRightMargin != -1)
    {
        nRightMargin = pNewTextObj->nRightMargin;
    }
}
