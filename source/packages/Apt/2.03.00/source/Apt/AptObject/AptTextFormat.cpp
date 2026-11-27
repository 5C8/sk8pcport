// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptTextFormat: the ActionScript TextFormat object's properties (align, bold, color, font,
/// indent, italic, margins, size, underline), read and written through its TextFormat.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary; Apt 3.02.02
/// AptObject/AptTextFormat.cpp is the model. The binary's asserts name this file
/// "AptObject\AptTextFormat.cpp" (a relative path; #line gives it with the binary's lines).
/// Version 2.03 has no leading or tracking (leading is accepted and ignored) and asserts that the
/// size is at most 127.

#include "_Apt.h"
#include "_AptValue.h"
#include "AptObject/AptTextFormat.h"
#include "AptObject/AptTextFormatMembers.h"
#include "AptValue/aptstring.h"
#include "AptValue/aptinteger.h"
#include "AptValue/aptfloat.h"
#include "AptValue/aptboolean.h"
#include "string/StringPool.h"

static const int AptTextFormat_align = 1;
static const int AptTextFormat_blockIndent = 2;
static const int AptTextFormat_bold = 3;
static const int AptTextFormat_bullet = 4;
static const int AptTextFormat_color = 5;
static const int AptTextFormat_font = 6;
static const int AptTextFormat_indent = 7;
static const int AptTextFormat_italic = 8;
static const int AptTextFormat_leading = 9;
static const int AptTextFormat_leftMargin = 10;
static const int AptTextFormat_rightMargin = 11;
static const int AptTextFormat_tabStops = 12;
static const int AptTextFormat_target = 13;
static const int AptTextFormat_size = 14;
static const int AptTextFormat_underline = 15;
static const int AptTextFormat_url = 16;

/**
  \brief Reads a TextFormat property; unset ones are undefined.
  \param pContext  The context (NULL: no property).
  \param pName     The property name.
  \return          The value, gpUndefinedValue, or NULL for an unknown name.
*/
// 0x83A178D8
AptValue *AptTextFormat::objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const
{
    TextFormatMembers *pProp = pContext ? TextFormatMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case (AptTextFormat_align):
            {
                AptString *pTemp = AptString::Create();
                switch (mTextFormat.eAlignment)
                {
                    case AptStringAlignment_Left:
                    {
                        pTemp->cpy(StringPool::GetString(SC_left));
                    }
                    break;
                    case AptStringAlignment_Right:
                    {
                        pTemp->cpy(StringPool::GetString(SC_right));
                    }
                    break;
                    case AptStringAlignment_Center:
                    {
                        pTemp->cpy(StringPool::GetString(SC_center));
                    }
                    break;
                    case AptStringAlignment_None:
                    {
                        return gpUndefinedValue;
                    }
                    break;
                    default:
                    {
                        return gpUndefinedValue;
                    }
                }
                return pTemp;
            }
            break;

            case AptTextFormat_bold:
            {
                if ((mTextFormat.nFontStyle & AptFontStyle_isBoldSet) != AptFontStyle_isBoldSet)
                {
                    return gpUndefinedValue;
                }
                bool bIsBold = false;
                if ((mTextFormat.nFontStyle & AptFontStyle_Bold) == AptFontStyle_Bold)
                {
                    bIsBold = true;
                }
                return AptBoolean::Create(bIsBold);
            }
            break;

            case AptTextFormat_color:
            {
                if (mTextFormat.nColor == -1)
                {
                    return gpUndefinedValue;
                }
                return AptInteger::Create(mTextFormat.nColor & 0xffffff);
            }
            break;

            case AptTextFormat_font:
            {
                // No font: undefined, not an empty string.
                if (mTextFormat.pFontName.IsEmpty())
                    return gpUndefinedValue;

                AptString *pString = AptString::Create();
                pString->cpy(mTextFormat.pFontName);
                return pString;
            }
            break;

            case AptTextFormat_indent:
            {
                if (mTextFormat.nIndent == -1)
                {
                    return gpUndefinedValue;
                }
                return AptInteger::Create(mTextFormat.nIndent);
            }
            break;

            case AptTextFormat_italic:
            {
                if ((mTextFormat.nFontStyle & AptFontStyle_isItalicSet) != AptFontStyle_isItalicSet)
                {
                    return gpUndefinedValue;
                }
                bool bIsItalic = false;
                if ((mTextFormat.nFontStyle & AptFontStyle_Italic) == AptFontStyle_Italic)
                {
                    bIsItalic = true;
                }
                return AptBoolean::Create(bIsItalic);
            }
            break;

            case AptTextFormat_leftMargin:
            {
                if (mTextFormat.nLeftMargin == -1)
                {
                    return gpUndefinedValue;
                }
                return AptInteger::Create(mTextFormat.nLeftMargin);
            }
            break;

            case AptTextFormat_rightMargin:
            {
                if (mTextFormat.nRightMargin == -1)
                {
                    return gpUndefinedValue;
                }
                return AptInteger::Create(mTextFormat.nRightMargin);
            }
            break;

            case AptTextFormat_size:
            {
                if (mTextFormat.fSize == -1.f)
                {
                    return gpUndefinedValue;
                }
#line 181 "AptObject\\AptTextFormat.cpp"
                APT_ASSERT(mTextFormat.fSize <= 127.0f && "Flash locks textformat's size property to 127. It is recommended to reduce the size.");
                return AptFloat::Create(mTextFormat.fSize);
            }
            break;

            case AptTextFormat_underline:
            {
                if ((mTextFormat.nFontStyle & AptFontStyle_isUnderlineSet) != AptFontStyle_isUnderlineSet)
                {
                    return gpUndefinedValue;
                }
                bool bIsUnderline = false;
                if ((mTextFormat.nFontStyle & AptFontStyle_Underline) == AptFontStyle_Underline)
                {
                    bIsUnderline = true;
                }
                return AptBoolean::Create(bIsUnderline);
            }
        }
    }

#line 205 "AptObject\\AptTextFormat.cpp"
    APT_ASSERT(!pName->EqualNoCase("blockIndent") && "TextFormat: blockIndent is unimplemented property.\n");
    APT_ASSERT(!pName->EqualNoCase("bullet") && "TextFormat: bullet is unimplemented property.\n");
    APT_ASSERT(!pName->EqualNoCase("leading") && "TextFormat: leading is unimplemented property.\n");
    APT_ASSERT(!pName->EqualNoCase("tabStops") && "TextFormat: tabStops is unimplemented property.\n");
    APT_ASSERT(!pName->EqualNoCase("target") && "TextFormat: target is unimplemented property.\n");
    APT_ASSERT(!pName->EqualNoCase("url") && "TextFormat: url is unimplemented property.\n");

    return 0;
}

/**
  \brief Writes a TextFormat property (the unimplemented ones are accepted and ignored).
  \param pContext  The context (NULL: no property).
  \param pName     The property name.
  \param pValue    The value.
  \return          true for a TextFormat property.
*/
// 0x83A24A48
bool AptTextFormat::objectMemberSet(AptValue *const pContext, const EAStringC *const pName, AptValue *const pValue)
{
    TextFormatMembers *pProp = pContext ? TextFormatMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case (AptTextFormat_align):
            {
                EAStringC szBuf;
                pValue->toString(szBuf);
                if (szBuf == "left" || szBuf == "true")
                {
                    mTextFormat.eAlignment = AptStringAlignment_Left;
                }
                else if (szBuf == "center")
                {
                    mTextFormat.eAlignment = AptStringAlignment_Center;
                }
                else if (szBuf == "right")
                {
                    mTextFormat.eAlignment = AptStringAlignment_Right;
                }
                else if (szBuf == "false" || szBuf == "none")
                {
                    mTextFormat.eAlignment = AptStringAlignment_None;
                }
                return (true);
            }

            case (AptTextFormat_color):
            {
                mTextFormat.nColor = (pValue->toInteger() & 0xffffff);
                return (true);
            }

            case (AptTextFormat_font):
            {
                pValue->toString(mTextFormat.pFontName);
                return (true);
            }

            case (AptTextFormat_blockIndent):
            {
                return (true);
            }

            case (AptTextFormat_bold):
            {
                EAStringC szBuf;
                pValue->toString(szBuf);
                if (szBuf == "true")
                {
                    mTextFormat.nFontStyle |= AptFontStyle_isBoldSet;
                    mTextFormat.nFontStyle |= AptFontStyle_Bold;
                }
                if (szBuf == "false")
                {
                    mTextFormat.nFontStyle |= AptFontStyle_isBoldSet;
                    if ((mTextFormat.nFontStyle & AptFontStyle_Bold) == AptFontStyle_Bold)
                    {
                        mTextFormat.nFontStyle ^= AptFontStyle_Bold;
                    }
                }
                return (true);
            }

            case (AptTextFormat_bullet):
            {
                return (true);
            }

            case (AptTextFormat_indent):
            {
                mTextFormat.nIndent = pValue->toInteger();
                return (true);
            }

            case (AptTextFormat_italic):
            {
                EAStringC szBuf;
                pValue->toString(szBuf);
                if (szBuf == "true")
                {
                    mTextFormat.nFontStyle |= AptFontStyle_isItalicSet;
                    mTextFormat.nFontStyle |= AptFontStyle_Italic;
                }
                else if (szBuf == "false")
                {
                    mTextFormat.nFontStyle |= AptFontStyle_isItalicSet;
                    if ((mTextFormat.nFontStyle & AptFontStyle_Italic) == AptFontStyle_Italic)
                    {
                        mTextFormat.nFontStyle ^= AptFontStyle_Italic;
                    }
                }
                else    // anything else (undefined ...) clears italic
                {
                    mTextFormat.nFontStyle |= AptFontStyle_Italic;
                    mTextFormat.nFontStyle ^= AptFontStyle_Italic;
                }
                return (true);
            }

            case (AptTextFormat_leading):
            {
                return (true);
            }

            case (AptTextFormat_leftMargin):
            {
                mTextFormat.nLeftMargin = pValue->toInteger();
                return (true);
            }

            case (AptTextFormat_rightMargin):
            {
                mTextFormat.nRightMargin = pValue->toInteger();
                return (true);
            }

            case (AptTextFormat_tabStops):
            case (AptTextFormat_target):
            {
                return (true);
            }

            case (AptTextFormat_underline):
            {
                EAStringC szBuf;
                pValue->toString(szBuf);
                if (szBuf == "true")
                {
                    mTextFormat.nFontStyle |= AptFontStyle_isUnderlineSet;
                    mTextFormat.nFontStyle |= AptFontStyle_Underline;
                }
                else if (szBuf == "false")
                {
                    mTextFormat.nFontStyle |= AptFontStyle_isUnderlineSet;
                    if ((mTextFormat.nFontStyle & AptFontStyle_Underline) == AptFontStyle_Underline)
                    {
                        mTextFormat.nFontStyle ^= AptFontStyle_Underline;
                    }
                }
                else    // anything else (undefined ...) toggles underline
                {
                    mTextFormat.nFontStyle |= AptFontStyle_isUnderlineSet;
                    mTextFormat.nFontStyle ^= AptFontStyle_Underline;
                }
                return (true);
            }

            case (AptTextFormat_url):
            {
                return (true);
            }

            case (AptTextFormat_size):
            {
#line 389 "AptObject\\AptTextFormat.cpp"
                APT_ASSERT(pValue->toFloat() <= 127.0f && "Flash locks textformat's size property to 127. It is recommended to reduce the size.");
                mTextFormat.fSize = pValue->toFloat();
                return (true);
            }
        }
    }

    if ((pName->EqualNoCase("blockIndent")) ||
        (pName->EqualNoCase("bullet")) ||
        (pName->EqualNoCase("leading")) ||
        (pName->EqualNoCase("tabStops")) ||
        (pName->EqualNoCase("target")) ||
        (pName->EqualNoCase("url")))
    {
        AptDebuggerPrint(kAptDebugMsgWarningLvl, "TextFormat: Incorrect case or unimplemented property '%s'.\n", pName->c_str());
#line 417 "AptObject\\AptTextFormat.cpp"
        APT_ASSERT(0);
    }

    return (false);
}
