// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptString: the ActionScript string value: its native methods (charAt ... toUpperCase, found by
/// objectMemberLookup through the gperf table of AptStringMembers.h) and its recycling through
/// StringPool's free list (Create / Destroy).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (names of locals are
/// reconstructions); Apt 3.02.02 AptValue/AptString.cpp is the model and gives the definition
/// order. The binary's asserts name this file "AptValue\AptString.cpp" (a relative path); the
/// #line directives give that name and the binary's lines. Version 2.03 differences from 3.02.02:
/// charCodeAt returns the code as a string, lastIndexOf takes an undefined second argument as 0,
/// the case conversions have no game callback, printf uses vsprintf, no update lock.

#include <stdio.h>
#include <stdarg.h>

#include "_Apt.h"
#include "_AptValue.h"
#include "AptValue/aptstring.h"
#include "AptValue/aptarray.h"
#include "AptValue/aptinteger.h"
#include "AptValue/AptValueVector.h"
#include "AptValue/AptStringMembers.h"
#include "string/StringPool.h"

#include "AptValue/AptString.inl"

// StringMembers indexes of the properties (AptStringMembers.h).
static const int AptString_length = 1;
static const int AptString_charAt = 2;
static const int AptString_charCodeAt = 3;
static const int AptString_concat = 4;
static const int AptString_fromCharCode = 5;
static const int AptString_indexOf = 6;
static const int AptString_lastIndexOf = 7;
static const int AptString_slice = 8;
static const int AptString_split = 9;
static const int AptString_substr = 10;
static const int AptString_substring = 11;
static const int AptString_toLowerCase = 12;
static const int AptString_toUpperCase = 13;

/**
  \brief Releases the native method objects (shutdown).
*/
// 0x839E8940
void AptString::CleanNativeFunctions()
{
    NATIVE_MEMBER_FUNCTION_DESTROY(charAt);
    NATIVE_MEMBER_FUNCTION_DESTROY(charCodeAt);
    NATIVE_MEMBER_FUNCTION_DESTROY(concat);
    NATIVE_MEMBER_FUNCTION_DESTROY(fromCharCode);
    NATIVE_MEMBER_FUNCTION_DESTROY(indexOf);
    NATIVE_MEMBER_FUNCTION_DESTROY(lastIndexOf);
    NATIVE_MEMBER_FUNCTION_DESTROY(slice);
    NATIVE_MEMBER_FUNCTION_DESTROY(split);
    NATIVE_MEMBER_FUNCTION_DESTROY(substr);
    NATIVE_MEMBER_FUNCTION_DESTROY(substring);
    NATIVE_MEMBER_FUNCTION_DESTROY(toLowerCase);
    NATIVE_MEMBER_FUNCTION_DESTROY(toUpperCase);
}

// String.charAt(index): the character at an index, or undefined.
// 0x83A19160
NATIVE_MEMBER_FUNCTION(AptString, charAt)
{
    AptValue *pIndex = gAptActionInterpreter.stackAt(0);
    int nIndex = pIndex->toInteger();
    EAStringC *pLocalString = pThis->c_string()->GetInternalString();

    if (nIndex < 0)
    {
        return gpUndefinedValue;
    }
    else
    {
        const char *pBuffer = pLocalString->UTF8_GetBuffer(nIndex);
        if (pBuffer == NULL)
        {
            return (gpUndefinedValue);
        }
        EAStringC localString;
        localString.UTF8_Append(pBuffer, 1);    // only one UTF-8 character
        AptString *pReturnedString = AptString::Create();
        pReturnedString->cpy(&localString);
        return (pReturnedString);
    }
}

// String.charCodeAt(index): the character code at an index (as a string in this version), or
// undefined.
// 0x83A19250
NATIVE_MEMBER_FUNCTION(AptString, charCodeAt)
{
    AptValue *pIndex = gAptActionInterpreter.stackAt(0);
    int nIndex = pIndex->toInteger();
    EAStringC *pLocalString = pThis->c_string()->GetInternalString();

    if (nIndex < 0)
    {
        return gpUndefinedValue;
    }
    else
    {
        const char *pBuffer = pLocalString->UTF8_GetBuffer(nIndex);
        if (pBuffer == NULL)
        {
            return (gpUndefinedValue);
        }
        int unicode = EAStringC::UTF8_GetCharacter(pBuffer);
        char szCode[12];   // size UNPROVEN (8 to 12 give the binary's frame)
        sprintf(szCode, "%d", unicode);
        EAStringC sCode(szCode);
        AptString *pReturnedString = AptString::Create();
        pReturnedString->cpy(&sCode);
        return (pReturnedString);
    }
}

// String.concat(...): the string followed by the arguments as strings.
// 0x83A25CF0
NATIVE_MEMBER_FUNCTION(AptString, concat)
{
    EAStringC sResult;
    pThis->toString(sResult);

    for (int i = 0; i < nParams; i++)
    {
        EAStringC sAdd;
        AptValue *pVal = gAptActionInterpreter.stackAt(i);
        pVal->toString(sAdd);
        sResult += sAdd;
    }

    AptString *pStr = AptString::Create();
    pStr->str = sResult;
    return pStr;
}

// String.fromCharCode(...): the string of the character codes.
// 0x83A19328
NATIVE_MEMBER_FUNCTION(AptString, fromCharCode)
{
    EAStringC localString(2 * nParams);     // expect mostly 2-byte codes
    AptValue *pAptCode;
    int i;
    int unicode;

    for (i = 0; i < nParams; ++i)
    {
        pAptCode = gAptActionInterpreter.stackAt(i);
        unicode = pAptCode->toInteger();
        EAStringC strOneCode;
        strOneCode.UTF8_Initialize(unicode);
        localString += strOneCode;
    }

    AptString *pReturnedString = AptString::Create();
    pReturnedString->cpy(&localString);
    return (pReturnedString);
}

// String.indexOf(text [, start]): the character index of a text, or -1.
// 0x83A25E20
NATIVE_MEMBER_FUNCTION(AptString, indexOf)
{
    EAStringC sString;
    EAStringC sLookFor;
    int nStartOffsset = 0;
    pThis->toString(sString);

    if (nParams == 0) return gpUndefinedValue;

    AptValue *pLookFor = gAptActionInterpreter.stackAt(0);
    pLookFor->toString(sLookFor);

    if (nParams == 2)
    {
        AptValue *pStartOffset = gAptActionInterpreter.stackAt(1);
#line 190 "AptValue\\AptString.cpp"
        APT_ASSERT(pStartOffset->isInteger() || pStartOffset->isFloat());
        nStartOffsset = pStartOffset->toInteger();
        if (nStartOffsset < 0)
            nStartOffsset = 0;      // what the Flash player does
    }
    return (AptInteger::Create(sString.UTF8_Find(sLookFor, nStartOffsset)));
}

// String.lastIndexOf(text [, last]): the byte index of the last occurrence, or -1.
// 0x83A25F30
NATIVE_MEMBER_FUNCTION(AptString, lastIndexOf)
{
    EAStringC sString;
    EAStringC sLookFor;
    int iLastIdx = 0;
    pThis->toString(sString);

    if (nParams == 0)
    {
        return gpUndefinedValue;
    }

    AptValue *pLookFor = gAptActionInterpreter.stackAt(0);
    pLookFor->toString(sLookFor);

    if (nParams > 1)
    {
        iLastIdx = gAptActionInterpreter.stackAt(1)->toInteger();  // the last position searched
    }
    else
    {
        iLastIdx = sString.GetLength();     // search the whole string
    }

    return (AptInteger::Create(sString.LastIndexOf(sLookFor, iLastIdx)));
}

// String.slice(start [, end]): the characters from start to end (negative: from the end).
// 0x83A26000
NATIVE_MEMBER_FUNCTION(AptString, slice)
{
    EAStringC sString;
    int nStart = -1;
    int nEnd = 9999999;

    if (nParams == 0) return gpUndefinedValue;

    if (nParams >= 1)
    {
        AptValue *pStart = gAptActionInterpreter.stackAt(0);
        nStart = pStart->toInteger();
    }
    if (nParams >= 2)
    {
        AptValue *pEnd = gAptActionInterpreter.stackAt(1);
        nEnd = pEnd->toInteger();
    }

    pThis->toString(sString);
    int nStrLen = sString.UTF8_Size();
    if (nStart < 0) nStart = nStrLen + nStart;      // negative: from the end
    if (nEnd < 0) nEnd = nStrLen + nEnd;
    if (nStart < 0) nStart = 0;                     // past the start: 0 (what Flash does)
    if (nEnd < 0) nEnd = 0;
    if (nStart >= nStrLen) nStart = nStrLen;
    if (nEnd >= nStrLen) nEnd = nStrLen;

    EAStringC newString;
    newString = sString.UTF8_Mid(nStart, nEnd - nStart);
    AptString *pSubStr = AptString::Create();
    pSubStr->str = newString;
    return (pSubStr);
}

// String.split([separator [, limit]]): an array of the parts (of the characters for an empty
// separator; of the whole string without arguments).
// 0x83A26168
NATIVE_MEMBER_FUNCTION(AptString, split)
{
    AptArray *pArray = new AptArray();
    if (nParams == 0)
    {
        pArray->set(0, pThis);
    }
    else if (nParams >= 1)
    {
        EAStringC sSeps;
        AptValue *pStr = gAptActionInterpreter.stackAt(0);
        int nLimit = 999999;
        pStr->toString(sSeps);

        if (nParams >= 2)
        {
            nLimit = gAptActionInterpreter.stackAt(1)->toInteger();
        }

        EAStringC localString(*pThis->c_string()->GetInternalString());

        // the byte size: separators are searched as bytes
        int nSepSize = sSeps.Size();

        if (nSepSize == 0)
        {
            // no separator: one character per element
            int iChar, i;
            const char *pBuffer = localString.c_str();
            for (i = 0; i < nLimit; ++i)
            {
                pBuffer = EAStringC::UTF8_ReadCharacter(pBuffer, &iChar);
                if (iChar == 0)
                {
                    break;
                }
                EAStringC subString;
                subString.UTF8_Initialize(iChar);
                AptString *pTemp = AptString::Create();
                pTemp->cpy(subString);
                pArray->set(i, pTemp);
            }
        }
        else
        {
            int index;
            int lastIndex = 0;
            int i = 0;
            const char *pLocalBuffer = localString.c_str();
            for (; i < nLimit; )
            {
                // the byte search works in ASCII and UTF-8
                index = localString.Find(sSeps, lastIndex);
                if (index == -1)
                {
                    AptString *pTemp = AptString::Create();
                    EAStringC subString;
                    if (lastIndex != index)
                    {
                        // Binary bug, kept: index is -1 here, so the size is negative (taken as
                        // unsigned, Append stops at the end of the text).
                        subString.Append(localString.c_str() + lastIndex, index - lastIndex);
                    }
                    pTemp->cpy(&subString);
                    pArray->set(i, pTemp);
                    break;
                }
                AptString *pTemp = AptString::Create();
                EAStringC subString;
                // Append with a size: the part has no terminating zero
                subString.Append(pLocalBuffer + lastIndex, index - lastIndex);
                pTemp->cpy(&subString);
                pArray->set(i, pTemp);
                ++i;
                lastIndex = index + nSepSize;
            }
        }
    }

    return pArray;
}

// String.substr(start [, length]): length characters from start (negative: from the end).
// 0x83A26440
NATIVE_MEMBER_FUNCTION(AptString, substr)
{
    EAStringC sString;
    int nStart = -1;
    int nLength = 9999999;

    if (nParams == 0) return gpUndefinedValue;

    if (nParams >= 1)
    {
        AptValue *pStart = gAptActionInterpreter.stackAt(0);
        nStart = pStart->toInteger();
    }
    if (nParams >= 2)
    {
        AptValue *pLength = gAptActionInterpreter.stackAt(1);
        nLength = pLength->toInteger();
    }

    pThis->toString(sString);
    int nStrLen = sString.UTF8_Size();
    if (nStart < 0)
    {
        nStart = nStrLen + nStart;
    }

    AptString *pSubStr = AptString::Create();
    pSubStr->str = sString.UTF8_Mid(nStart, nLength);
    return pSubStr;
}

// String.substring(start [, end]): the characters between two indexes (in either order).
// 0x83A26548
NATIVE_MEMBER_FUNCTION(AptString, substring)
{
    EAStringC sString;
    int nStart = -1;
    int nEnd = 9999999;
    if (nParams == 0)
    {
        return gpUndefinedValue;
    }
    if (nParams >= 1)
    {
        AptValue *pStart = gAptActionInterpreter.stackAt(0);
        nStart = pStart->toInteger();
    }
    if (nParams >= 2)
    {
        AptValue *pEnd = gAptActionInterpreter.stackAt(1);
        nEnd = pEnd->toInteger();
    }

    if (nStart > nEnd)
    {
        int nTemp = nEnd;
        nEnd = nStart;
        nStart = nTemp;
    }

    if (nStart < 0)
    {
        nStart = 0;
    }
    if (nEnd < 0)
    {
        nEnd = 0;
    }

    if (nStart > nEnd)
    {
        int nTemp = nEnd;
        nEnd = nStart;
        nStart = nTemp;
    }

    pThis->toString(sString);
    AptString *pSubStr = AptString::Create();
    pSubStr->str = sString.UTF8_Mid(nStart, nEnd - nStart);
    return pSubStr;
}

// String.toLowerCase(): the string in lower case.
// 0x83A26678
NATIVE_MEMBER_FUNCTION(AptString, toLowerCase)
{
    EAStringC sNew;
    pThis->toString(sNew);
    sNew.UTF8_MakeLower();
    AptString *pStr = AptString::Create();
    pStr->str = sNew;
    return pStr;
}

// String.toUpperCase(): the string in upper case.
// 0x83A266F0
NATIVE_MEMBER_FUNCTION(AptString, toUpperCase)
{
    EAStringC sNew;
    pThis->toString(sNew);
    sNew.UTF8_MakeUpper();
    AptString *pStr = AptString::Create();
    pStr->str = sNew;
    return pStr;
}

/**
  \brief Looks up a property of a string: length or a native method (made on first use). A name
         that matches only without case asserts.
  \param pContext  The string value.
  \param pName     The property name.
  \return          The property, or NULL.
*/
// 0x83A26768
AptValue *AptString::objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const
{
    StringMembers *pProp = pContext ? StringMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case (AptString_length):
            {
                EAStringC sBuf;
                pContext->toString(sBuf);
                return AptInteger::Create(sBuf.UTF8_Size());
            }
            break;
            case AptString_charAt:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(charAt);
            }
            break;
            case AptString_charCodeAt:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(charCodeAt);
            }
            break;
            case AptString_concat:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(concat);
            }
            break;
            case AptString_fromCharCode:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(fromCharCode);
            }
            break;
            case AptString_indexOf:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(indexOf);
            }
            break;
            case AptString_lastIndexOf:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(lastIndexOf);
            }
            break;
            case AptString_slice:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(slice);
            }
            break;
            case AptString_split:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(split);
            }
            break;
            case AptString_substr:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(substr);
            }
            break;
            case AptString_substring:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(substring);
            }
            break;
            case AptString_toLowerCase:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(toLowerCase);
            }
            break;
            case AptString_toUpperCase:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(toUpperCase);
            }
        }
    }

    if (
        (pName->EqualNoCase("length")) ||
        (pName->EqualNoCase("charAt")) ||
        (pName->EqualNoCase("charCodeAt")) ||
        (pName->EqualNoCase("concat")) ||
        (pName->EqualNoCase("fromCharCode")) ||
        (pName->EqualNoCase("indexOf")) ||
        (pName->EqualNoCase("lastIndexOf")) ||
        (pName->EqualNoCase("slice")) ||
        (pName->EqualNoCase("split")) ||
        (pName->EqualNoCase("substr")) ||
        (pName->EqualNoCase("substring")) ||
        (pName->EqualNoCase("toLowerCase")) ||
        (pName->EqualNoCase("toUpperCase"))
        )
    {
        AptDebuggerPrint(kAptDebugMsgWarningLvl, "AptString: Incorrect case for '%s'.\n", pName->c_str());
#line 577 "AptValue\\AptString.cpp"
        APT_ASSERT(0);
    }

    // NULL, not undefined: the member was not found.
    return NULL;
}

/**
  \brief Makes the string formatted text (at most 2048 bytes).
  \param szFormat  The format.
*/
// 0x83A0A598
void AptString::printf(const char *szFormat, ...)
{
    static char szBuf[2048];
    va_list arg;

    va_start(arg, szFormat);
    vsprintf(szBuf, szFormat, arg);
    va_end(arg);

    str = szBuf;
}

/**
  \brief A string value: a recycled one from StringPool's free list (cleared, keeping its
         buffer, and queued for release), else a new one.
  \param szValue  The text.
  \return         The string value.
*/
// 0x83A11BA0
AptString *AptString::Create(const char *szValue)
{
    if (StringPool::spFirstFree != NULL)
    {
        AptString *pNewString = StringPool::spFirstFree;
        // a string with no references
#line 633 "AptValue\\AptString.cpp"
        APT_ASSERT(pNewString->getVtblIndex() == AptVFT_StringValue);

        APT_ASSERT(pNewString->getRefCount() == 0);
        // it may still be on the deferred vector: set the release-at-end flag
        pNewString->SetReleaseAtEnd();

        // queue it for release, so it is recycled if not kept
        gpValuesToRelease->PushValue(pNewString);

        if (pNewString->str.IsEmpty() == false)
        {
            // clear the text but keep the buffer for the next use
            pNewString->str.ReserveSize(0);
        }

        StringPool::spFirstFree = pNewString->mpNext;

        if (szValue[0] != '\0')
            pNewString->cpy(szValue);

        return (pNewString);
    }
    return (new AptString(szValue));
}

/**
  \brief Puts the string on StringPool's free list for Create to recycle (dropping a buffer
         bigger than MAX_SIZE_KEPT_TEMP_STRING).
*/
// 0x83A11D68
void AptString::Destroy()
{
    mpNext = StringPool::spFirstFree;
    StringPool::spFirstFree = this;

    if (str.IsEnoughSize(MAX_SIZE_KEPT_TEMP_STRING + 1))
    {
        // Temporary strings must not all grow to the size of the biggest strings handled:
        // release the buffer.
        str.Clear();
    }
}
