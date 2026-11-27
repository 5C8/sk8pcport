// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lion text tokeniser: the member type tables, sLionMemberToken's per-type operations, the
/// argument parser and cLionTokenTable.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and constants are reconstructions; the warnings sit on the lines the binary
/// passes, through #line).

#include "liontokeniser.h"
#include "lionsmallalloc.h"
#include "ext-include/common/colour.h"
#include "ext-include/common/elfhash.h"
#include "ext-include/maths/quat.h"
#include "xcore/impl/print.h"
#include "xcore/impl/util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// The member of type `type` at mOffset in the structure at `base`, as element `index` of an array of
/// that type (MATRIX, QUAT and VECTOR members are handled as arrays of floats).
#define LION_MEMBER(type, base, index) (((type *)((char *)(base) + mOffset))[index])

#define LION_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define LION_MAX(a, b) (((a) > (b)) ? (a) : (b))

/// Classes of characters for cLionArgsParser::BuildArgs (gLionTokeniserCharTypeTable).
enum
{
    eCHAR_NORMAL = 0,           ///< Part of an argument.
    eCHAR_QUOTE = 1,            ///< '"': starts or ends a quoted argument.
    eCHAR_END_OF_LINE = 2,      ///< '\n', '\r': ends the parse.
    eCHAR_SEPARATOR = 3,        ///< ','
    eCHAR_SYMBOL = 4,           ///< '<', '>', '=', '{', '}': an argument of its own.
    eCHAR_WHITE_SPACE = 5       ///< Other characters up to ' '.
};

/// cLionArgsParser::BuildArgs states.
enum
{
    eSTATE_BETWEEN_ARGS = 0,
    eSTATE_IN_ARG = 1
};

sKeyString gLionMemberTypeNameStrings[eLMT_COUNT] =
{
    { eLMT_NONE, "none", 0 },
    { eLMT_U8, "U8", 0 },
    { eLMT_S8, "S8", 0 },
    { eLMT_U16, "U16", 0 },
    { eLMT_S16, "S16", 0 },
    { eLMT_U32, "U32", 0 },
    { eLMT_S32, "S32", 0 },
    { eLMT_FP32, "FP32", 0 },
    { eLMT_CALLBACK, "CALLBACK", 0 },
    { eLMT_FLAG, "FLAG", 0 },
    { eLMT_HASH, "HASH", 0 },
    { eLMT_RGBA, "RGBA", 0 },
    { eLMT_STRING, "STRING", 0 },
    { eLMT_MATRIX, "MATRIX", 0 },
    { eLMT_QUAT, "QUAT", 0 },
    { eLMT_VECTOR, "VECTOR", 0 },
};

sKeyValue gLionMemberTypeSizes[eLMT_COUNT] =
{
    { eLMT_NONE, 0 },
    { eLMT_U8, 1 },
    { eLMT_S8, 1 },
    { eLMT_U16, 2 },
    { eLMT_S16, 2 },
    { eLMT_U32, 4 },
    { eLMT_S32, 4 },
    { eLMT_FP32, 4 },
    { eLMT_CALLBACK, 4 },
    { eLMT_FLAG, 4 },
    { eLMT_HASH, 4 },
    { eLMT_RGBA, 4 },
    { eLMT_MATRIX, 64 },
    { eLMT_QUAT, 16 },
    { eLMT_STRING, 4 },
    { eLMT_VECTOR, 16 },
};

cKeyValueTable gLionMemberTypeSizeTable(gLionMemberTypeSizes, eLMT_COUNT);
cKeyStringTable gLionMemberTypeNameTable(gLionMemberTypeNameStrings, eLMT_COUNT);

unsigned char gLionTokeniserCharMap[256];
unsigned char gLionTokeniserCharTypeTable[256];
unsigned short gLionTokeniserCharTypeTableBuiltFlag;

/**
  \brief How far a value is from an estimate, relative to the range it lies in:
         |(aC - aD) / (aB - aA)|, or |aC - aD| when either difference is 0.
*/
static inline float LionMemberError(const float aA, const float aB, const float aC, const float aD)
{
    const float range = aB - aA;
    float error = aC - aD;

    if (range != 0.0f && error != 0.0f)
    {
        error /= range;
    }

    return fabs_f(error);
}

/**
  \brief Fills gLionTokeniserCharTypeTable (the eCHAR_* class of each character) and
         gLionTokeniserCharMap (each character upper-cased).
*/
// 0x831DFA70
void LionTokeniser_BuildCharTypeTable()
{
    for (unsigned short c = 0; c < 256; ++c)
    {
        unsigned int type;

        if (c == '\n' || c == '\r')
        {
            type = eCHAR_END_OF_LINE;
        }
        else if (c == '"')
        {
            type = eCHAR_QUOTE;
        }
        else if (c == ',')
        {
            type = eCHAR_SEPARATOR;
        }
        else if (c == '<' || c == '>' || c == '=' || c == '{' || c == '}')
        {
            type = eCHAR_SYMBOL;
        }
        else
        {
            type = (c <= ' ') ? eCHAR_WHITE_SPACE : eCHAR_NORMAL;
        }

        gLionTokeniserCharTypeTable[c] = type;
        gLionTokeniserCharMap[c] = (c >= 'a' && c <= 'z') ? (unsigned char)(c - ('a' - 'A')) : (unsigned char)c;
    }

    gLionTokeniserCharTypeTableBuiltFlag = 1;
}

// 0x831DFB50
unsigned int sLionMemberToken::GetSize() const
{
    return gLionMemberTypeSizeTable.GetValue(mType);
}

// 0x831DFB68
const char *sLionMemberToken::GetTypeName() const
{
    return gLionMemberTypeNameTable.GetpString(mType);
}

// 0x831DFB80
void *sLionMemberToken::GetpData(void *apBase)
{
    return (char *)apBase + mOffset;
}

/**
  \brief Compares the member in two structures.
  \param apBaseA  The first structure.
  \param apBaseB  The second structure.
  \return         true when they are equal: FLAG by its bit, STRING case-insensitively (or the same
                  pointer), VECTOR by x, y and z, anything else byte by byte.
*/
// 0x831DFB90
bool sLionMemberToken::AreEqual(const void *apBaseA, const void *apBaseB) const
{
    bool equal = false;

    if (apBaseA == NULL || apBaseB == NULL)
    {
        return equal;
    }

    if (mType == eLMT_FLAG)
    {
        return (LION_MEMBER(unsigned int, apBaseA, 0) & mFlagMask) == (LION_MEMBER(unsigned int, apBaseB, 0) & mFlagMask);
    }

    if (mType == eLMT_STRING)
    {
        const char *pStringA = LION_MEMBER(const char *, apBaseA, 0);
        const char *pStringB = LION_MEMBER(const char *, apBaseB, 0);

        if (pStringA == pStringB)
        {
            return true;
        }

        if (pStringA != NULL && pStringB != NULL)
        {
            return xcore::stricmp(pStringA, pStringB) == 0;
        }

        return equal;
    }

    if (mType == eLMT_VECTOR)
    {
        return LION_MEMBER(float, apBaseA, 0) == LION_MEMBER(float, apBaseB, 0) &&
               LION_MEMBER(float, apBaseA, 1) == LION_MEMBER(float, apBaseB, 1) &&
               LION_MEMBER(float, apBaseA, 2) == LION_MEMBER(float, apBaseB, 2);
    }

    equal = true;

    for (unsigned short byte = 0; byte < GetSize(); ++byte)
    {
        if (LION_MEMBER(unsigned char, apBaseA, byte) != LION_MEMBER(unsigned char, apBaseB, byte))
        {
            equal = false;
        }
    }

    return equal;
}

/**
  \brief Copies a value into the member.
  \param apBase   The structure.
  \param apValue  The value (GetSize() bytes).
*/
// 0x831DFD10
void sLionMemberToken::SetData(void *apBase, const void *apValue)
{
    if (apBase != NULL && apValue != NULL)
    {
        memcpy((char *)apBase + mOffset, apValue, GetSize());
    }
}

/**
  \brief Stores the smaller of the member in two structures into a third (per component for RGBA,
         MATRIX, QUAT and VECTOR; VECTOR only x, y and z; FLAG by its bit, the whole word copied).
         Other types copy the first structure's bytes from its start (not the member's), as the
         shipped code does.
*/
// 0x831DFD68
void sLionMemberToken::Min(const void *apBaseA, const void *apBaseB, void *apOut) const
{
    if (apBaseA == NULL || apBaseB == NULL || apOut == NULL)
    {
        return;
    }

    switch (mType)
    {
    case eLMT_U8:
        LION_MEMBER(unsigned char, apOut, 0) = LION_MIN(LION_MEMBER(unsigned char, apBaseA, 0), LION_MEMBER(unsigned char, apBaseB, 0));
        break;

    case eLMT_S8:
        LION_MEMBER(signed char, apOut, 0) = LION_MIN(LION_MEMBER(signed char, apBaseA, 0), LION_MEMBER(signed char, apBaseB, 0));
        break;

    case eLMT_U16:
        LION_MEMBER(unsigned short, apOut, 0) = LION_MIN(LION_MEMBER(unsigned short, apBaseA, 0), LION_MEMBER(unsigned short, apBaseB, 0));
        break;

    case eLMT_S16:
        LION_MEMBER(short, apOut, 0) = LION_MIN(LION_MEMBER(short, apBaseA, 0), LION_MEMBER(short, apBaseB, 0));
        break;

    case eLMT_U32:
        LION_MEMBER(unsigned int, apOut, 0) = LION_MIN(LION_MEMBER(unsigned int, apBaseA, 0), LION_MEMBER(unsigned int, apBaseB, 0));
        break;

    case eLMT_S32:
        LION_MEMBER(int, apOut, 0) = LION_MIN(LION_MEMBER(int, apBaseA, 0), LION_MEMBER(int, apBaseB, 0));
        break;

    case eLMT_FP32:
        LION_MEMBER(float, apOut, 0) = LION_MIN(LION_MEMBER(float, apBaseA, 0), LION_MEMBER(float, apBaseB, 0));
        break;

    case eLMT_FLAG:
        LION_MEMBER(unsigned int, apOut, 0) = ((LION_MEMBER(unsigned int, apBaseA, 0) & mFlagMask) < (LION_MEMBER(unsigned int, apBaseB, 0) & mFlagMask))
                                                  ? LION_MEMBER(unsigned int, apBaseA, 0)
                                                  : LION_MEMBER(unsigned int, apBaseB, 0);
        break;

    case eLMT_RGBA:
        for (int channel = 0; channel < 4; ++channel)
        {
            LION_MEMBER(unsigned char, apOut, channel) = LION_MIN(LION_MEMBER(unsigned char, apBaseA, channel), LION_MEMBER(unsigned char, apBaseB, channel));
        }
        break;

    case eLMT_MATRIX:
        for (int element = 0; element < 16; ++element)
        {
            LION_MEMBER(float, apOut, element) = LION_MIN(LION_MEMBER(float, apBaseA, element), LION_MEMBER(float, apBaseB, element));
        }
        break;

    case eLMT_QUAT:
        for (int component = 0; component < 4; ++component)
        {
            LION_MEMBER(float, apOut, component) = LION_MIN(LION_MEMBER(float, apBaseA, component), LION_MEMBER(float, apBaseB, component));
        }
        break;

    case eLMT_VECTOR:
        for (int component = 0; component < 3; ++component)
        {
            LION_MEMBER(float, apOut, component) = LION_MIN(LION_MEMBER(float, apBaseA, component), LION_MEMBER(float, apBaseB, component));
        }
        break;

    default:
        memcpy(apOut, apBaseA, GetSize());
        break;
    }
}

/**
  \brief Stores the larger of the member in two structures into a third (as Min).
*/
// 0x831E0298
void sLionMemberToken::Max(const void *apBaseA, const void *apBaseB, void *apOut) const
{
    if (apBaseA == NULL || apBaseB == NULL || apOut == NULL)
    {
        return;
    }

    switch (mType)
    {
    case eLMT_U8:
        LION_MEMBER(unsigned char, apOut, 0) = LION_MAX(LION_MEMBER(unsigned char, apBaseA, 0), LION_MEMBER(unsigned char, apBaseB, 0));
        break;

    case eLMT_S8:
        LION_MEMBER(signed char, apOut, 0) = LION_MAX(LION_MEMBER(signed char, apBaseA, 0), LION_MEMBER(signed char, apBaseB, 0));
        break;

    case eLMT_U16:
        LION_MEMBER(unsigned short, apOut, 0) = LION_MAX(LION_MEMBER(unsigned short, apBaseA, 0), LION_MEMBER(unsigned short, apBaseB, 0));
        break;

    case eLMT_S16:
        LION_MEMBER(short, apOut, 0) = LION_MAX(LION_MEMBER(short, apBaseA, 0), LION_MEMBER(short, apBaseB, 0));
        break;

    case eLMT_U32:
        LION_MEMBER(unsigned int, apOut, 0) = LION_MAX(LION_MEMBER(unsigned int, apBaseA, 0), LION_MEMBER(unsigned int, apBaseB, 0));
        break;

    case eLMT_S32:
        LION_MEMBER(int, apOut, 0) = LION_MAX(LION_MEMBER(int, apBaseA, 0), LION_MEMBER(int, apBaseB, 0));
        break;

    case eLMT_FP32:
        LION_MEMBER(float, apOut, 0) = LION_MAX(LION_MEMBER(float, apBaseA, 0), LION_MEMBER(float, apBaseB, 0));
        break;

    case eLMT_FLAG:
        LION_MEMBER(unsigned int, apOut, 0) = ((LION_MEMBER(unsigned int, apBaseA, 0) & mFlagMask) > (LION_MEMBER(unsigned int, apBaseB, 0) & mFlagMask))
                                                  ? LION_MEMBER(unsigned int, apBaseA, 0)
                                                  : LION_MEMBER(unsigned int, apBaseB, 0);
        break;

    case eLMT_RGBA:
        for (int channel = 0; channel < 4; ++channel)
        {
            LION_MEMBER(unsigned char, apOut, channel) = LION_MAX(LION_MEMBER(unsigned char, apBaseA, channel), LION_MEMBER(unsigned char, apBaseB, channel));
        }
        break;

    case eLMT_MATRIX:
        for (int element = 0; element < 16; ++element)
        {
            LION_MEMBER(float, apOut, element) = LION_MAX(LION_MEMBER(float, apBaseA, element), LION_MEMBER(float, apBaseB, element));
        }
        break;

    case eLMT_QUAT:
        for (int component = 0; component < 4; ++component)
        {
            LION_MEMBER(float, apOut, component) = LION_MAX(LION_MEMBER(float, apBaseA, component), LION_MEMBER(float, apBaseB, component));
        }
        break;

    case eLMT_VECTOR:
        for (int component = 0; component < 3; ++component)
        {
            LION_MEMBER(float, apOut, component) = LION_MAX(LION_MEMBER(float, apBaseA, component), LION_MEMBER(float, apBaseB, component));
        }
        break;

    default:
        memcpy(apOut, apBaseA, GetSize());
        break;
    }
}

/**
  \brief Stores the sum of the member in two structures into a third (RGBA per channel, wrapping;
         QUAT and VECTOR all four floats). Other types copy as Min does.
*/
// 0x831E07C8
void sLionMemberToken::Add(const void *apBaseA, const void *apBaseB, void *apOut) const
{
    if (apBaseA == NULL || apBaseB == NULL || apOut == NULL)
    {
        return;
    }

    switch (mType)
    {
    case eLMT_U8:
        LION_MEMBER(unsigned char, apOut, 0) = LION_MEMBER(unsigned char, apBaseA, 0) + LION_MEMBER(unsigned char, apBaseB, 0);
        break;

    case eLMT_S8:
        LION_MEMBER(signed char, apOut, 0) = LION_MEMBER(signed char, apBaseA, 0) + LION_MEMBER(signed char, apBaseB, 0);
        break;

    case eLMT_U16:
        LION_MEMBER(unsigned short, apOut, 0) = LION_MEMBER(unsigned short, apBaseA, 0) + LION_MEMBER(unsigned short, apBaseB, 0);
        break;

    case eLMT_S16:
        LION_MEMBER(short, apOut, 0) = LION_MEMBER(short, apBaseA, 0) + LION_MEMBER(short, apBaseB, 0);
        break;

    case eLMT_U32:
    case eLMT_S32:
        LION_MEMBER(unsigned int, apOut, 0) = LION_MEMBER(unsigned int, apBaseA, 0) + LION_MEMBER(unsigned int, apBaseB, 0);
        break;

    case eLMT_FP32:
        LION_MEMBER(float, apOut, 0) = LION_MEMBER(float, apBaseA, 0) + LION_MEMBER(float, apBaseB, 0);
        break;

    case eLMT_RGBA:
        for (int channel = 0; channel < 4; ++channel)
        {
            LION_MEMBER(unsigned char, apOut, channel) = LION_MEMBER(unsigned char, apBaseA, channel) + LION_MEMBER(unsigned char, apBaseB, channel);
        }
        break;

    case eLMT_MATRIX:
        for (int element = 0; element < 16; ++element)
        {
            LION_MEMBER(float, apOut, element) = LION_MEMBER(float, apBaseA, element) + LION_MEMBER(float, apBaseB, element);
        }
        break;

    case eLMT_QUAT:
    case eLMT_VECTOR:
        for (int component = 0; component < 4; ++component)
        {
            LION_MEMBER(float, apOut, component) = LION_MEMBER(float, apBaseA, component) + LION_MEMBER(float, apBaseB, component);
        }
        break;

    default:
        memcpy(apOut, apBaseA, GetSize());
        break;
    }
}

/**
  \brief Stores the member of a structure scaled by a factor into another (integers truncated; RGBA
         per channel; QUAT and VECTOR all four floats). Other types copy as Min does.
*/
// 0x831E0B00
void sLionMemberToken::Mul(const void *apBase, void *apOut, float aScale) const
{
    if (apBase == NULL || apOut == NULL)
    {
        return;
    }

    switch (mType)
    {
    case eLMT_U8:
        LION_MEMBER(unsigned char, apOut, 0) = (unsigned char)(LION_MEMBER(unsigned char, apBase, 0) * aScale);
        break;

    case eLMT_S8:
        LION_MEMBER(signed char, apOut, 0) = (signed char)(LION_MEMBER(signed char, apBase, 0) * aScale);
        break;

    case eLMT_U16:
        LION_MEMBER(unsigned short, apOut, 0) = (unsigned short)(LION_MEMBER(unsigned short, apBase, 0) * aScale);
        break;

    case eLMT_S16:
        LION_MEMBER(short, apOut, 0) = (short)(LION_MEMBER(short, apBase, 0) * aScale);
        break;

    case eLMT_U32:
        LION_MEMBER(unsigned int, apOut, 0) = (unsigned int)(LION_MEMBER(unsigned int, apBase, 0) * aScale);
        break;

    case eLMT_S32:
        LION_MEMBER(int, apOut, 0) = (int)(LION_MEMBER(int, apBase, 0) * aScale);
        break;

    case eLMT_FP32:
        LION_MEMBER(float, apOut, 0) = LION_MEMBER(float, apBase, 0) * aScale;
        break;

    case eLMT_RGBA:
        for (int channel = 0; channel < 4; ++channel)
        {
            LION_MEMBER(unsigned char, apOut, channel) = (unsigned char)(LION_MEMBER(unsigned char, apBase, channel) * aScale);
        }
        break;

    case eLMT_MATRIX:
        for (int element = 0; element < 16; ++element)
        {
            LION_MEMBER(float, apOut, element) = LION_MEMBER(float, apBase, element) * aScale;
        }
        break;

    case eLMT_QUAT:
    case eLMT_VECTOR:
        for (int component = 0; component < 4; ++component)
        {
            LION_MEMBER(float, apOut, component) = LION_MEMBER(float, apBase, component) * aScale;
        }
        break;

    default:
        memcpy(apOut, apBase, GetSize());
        break;
    }
}

/**
  \brief Meant to store the difference of the member in two structures; the shipped code clears the
         member instead (VECTOR as 16 floats, like MATRIX). Other types copy as Min does.
*/
// 0x831E0EF8
void sLionMemberToken::Sub(const void *apBaseA, const void *apBaseB, void *apOut) const
{
    if (apBaseA == NULL || apBaseB == NULL || apOut == NULL)
    {
        return;
    }

    switch (mType)
    {
    case eLMT_U8:
    case eLMT_S8:
        LION_MEMBER(unsigned char, apOut, 0) = 0;
        break;

    case eLMT_U16:
    case eLMT_S16:
        LION_MEMBER(unsigned short, apOut, 0) = 0;
        break;

    case eLMT_U32:
    case eLMT_S32:
        LION_MEMBER(unsigned int, apOut, 0) = 0;
        break;

    case eLMT_FP32:
        LION_MEMBER(float, apOut, 0) = 0.0f;
        break;

    case eLMT_RGBA:
        for (int channel = 0; channel < 4; ++channel)
        {
            LION_MEMBER(unsigned char, apOut, channel) = 0;
        }
        break;

    case eLMT_MATRIX:
        for (int element = 0; element < 16; ++element)
        {
            LION_MEMBER(float, apOut, element) = 0.0f;
        }
        break;

    case eLMT_QUAT:
        for (int component = 0; component < 4; ++component)
        {
            LION_MEMBER(float, apOut, component) = 0.0f;
        }
        break;

    case eLMT_VECTOR:
        for (int element = 0; element < 16; ++element)
        {
            LION_MEMBER(float, apOut, element) = 0.0f;
        }
        break;

    default:
        memcpy(apOut, apBaseA, GetSize());
        break;
    }
}

/**
  \brief The error of the member of one structure against another, relative to the range two others
         span (LionMemberError per component, summed: RGBA four channels, MATRIX sixteen floats, QUAT
         four, VECTOR only x and y).
  \param apBaseA  Start of the range.
  \param apBaseB  End of the range.
  \param apBaseC  The value.
  \param apBaseD  The value it is measured against.
  \return         The summed error (0 for types without numbers).
*/
// 0x831E1238
float sLionMemberToken::GetError(const void *apBaseA, const void *apBaseB, const void *apBaseC, const void *apBaseD) const
{
    float error = 0.0f;

    switch (mType)
    {
    case eLMT_U8:
        error = LionMemberError(LION_MEMBER(unsigned char, apBaseA, 0), LION_MEMBER(unsigned char, apBaseB, 0),
                                LION_MEMBER(unsigned char, apBaseC, 0), LION_MEMBER(unsigned char, apBaseD, 0));
        break;

    case eLMT_S8:
        error = LionMemberError(LION_MEMBER(signed char, apBaseA, 0), LION_MEMBER(signed char, apBaseB, 0),
                                LION_MEMBER(signed char, apBaseC, 0), LION_MEMBER(signed char, apBaseD, 0));
        break;

    case eLMT_U16:
        error = LionMemberError(LION_MEMBER(unsigned short, apBaseA, 0), LION_MEMBER(unsigned short, apBaseB, 0),
                                LION_MEMBER(unsigned short, apBaseC, 0), LION_MEMBER(unsigned short, apBaseD, 0));
        break;

    case eLMT_S16:
        error = LionMemberError(LION_MEMBER(short, apBaseA, 0), LION_MEMBER(short, apBaseB, 0),
                                LION_MEMBER(short, apBaseC, 0), LION_MEMBER(short, apBaseD, 0));
        break;

    case eLMT_U32:
        error = LionMemberError((float)LION_MEMBER(unsigned int, apBaseA, 0), (float)LION_MEMBER(unsigned int, apBaseB, 0),
                                (float)LION_MEMBER(unsigned int, apBaseC, 0), (float)LION_MEMBER(unsigned int, apBaseD, 0));
        break;

    case eLMT_S32:
        error = LionMemberError((float)LION_MEMBER(int, apBaseA, 0), (float)LION_MEMBER(int, apBaseB, 0),
                                (float)LION_MEMBER(int, apBaseC, 0), (float)LION_MEMBER(int, apBaseD, 0));
        break;

    case eLMT_FP32:
        error = LionMemberError(LION_MEMBER(float, apBaseA, 0), LION_MEMBER(float, apBaseB, 0),
                                LION_MEMBER(float, apBaseC, 0), LION_MEMBER(float, apBaseD, 0));
        break;

    case eLMT_RGBA:
        for (int channel = 0; channel < 4; ++channel)
        {
            error += LionMemberError(LION_MEMBER(unsigned char, apBaseA, channel), LION_MEMBER(unsigned char, apBaseB, channel),
                                     LION_MEMBER(unsigned char, apBaseC, channel), LION_MEMBER(unsigned char, apBaseD, channel));
        }
        break;

    case eLMT_MATRIX:
        for (int element = 0; element < 16; ++element)
        {
            error += LionMemberError(LION_MEMBER(float, apBaseA, element), LION_MEMBER(float, apBaseB, element),
                                     LION_MEMBER(float, apBaseC, element), LION_MEMBER(float, apBaseD, element));
        }
        break;

    case eLMT_QUAT:
        for (int component = 0; component < 4; ++component)
        {
            error += LionMemberError(LION_MEMBER(float, apBaseA, component), LION_MEMBER(float, apBaseB, component),
                                     LION_MEMBER(float, apBaseC, component), LION_MEMBER(float, apBaseD, component));
        }
        break;

    case eLMT_VECTOR:
        for (int component = 0; component < 2; ++component)
        {
            error += LionMemberError(LION_MEMBER(float, apBaseA, component), LION_MEMBER(float, apBaseB, component),
                                     LION_MEMBER(float, apBaseC, component), LION_MEMBER(float, apBaseD, component));
        }
        break;

    default:
        break;
    }

    return error;
}

/**
  \brief Writes the member as text: the name from its key string table for integer members that have
         one, else numbers (components separated by ", "; U32 is printed as a 16-bit value, as the
         shipped code does). CALLBACK and HASH members write nothing.
  \param apBase    The structure.
  \param apString  Destination (large enough for 16 floats).
*/
// 0x831E1A48
void sLionMemberToken::ValueToString(void *apBase, char *apString) const
{
    if (apBase == NULL || apString == NULL)
    {
        return;
    }

    if (mpKeyStringTable == NULL || mType == eLMT_FLAG || mType == eLMT_CALLBACK)
    {
        switch (mType)
        {
        case eLMT_U8:
            sprintf(apString, "%d", LION_MEMBER(unsigned char, apBase, 0));
            break;

        case eLMT_S8:
            sprintf(apString, "%d", LION_MEMBER(signed char, apBase, 0));
            break;

        case eLMT_U16:
            sprintf(apString, "%d", LION_MEMBER(unsigned short, apBase, 0));
            break;

        case eLMT_S16:
            sprintf(apString, "%d", LION_MEMBER(short, apBase, 0));
            break;

        case eLMT_U32:
            sprintf(apString, "%d", LION_MEMBER(short, apBase, 0));
            break;

        case eLMT_S32:
            sprintf(apString, "%d", LION_MEMBER(int, apBase, 0));
            break;

        case eLMT_FP32:
            sprintf(apString, "%f", LION_MEMBER(float, apBase, 0));
            break;

        case eLMT_FLAG:
            if ((LION_MEMBER(unsigned int, apBase, 0) & mFlagMask) != 0)
            {
                sprintf(apString, "1");
            }
            else
            {
                sprintf(apString, "0");
            }
            break;

        case eLMT_RGBA:
        {
            const cColour8 &colour = LION_MEMBER(cColour8, apBase, 0);

            sprintf(apString, "%d, %d, %d, %d", colour.GetR(), colour.GetG(), colour.GetB(), colour.GetA());
            break;
        }

        case eLMT_MATRIX:
        {
            const float *pValues = &LION_MEMBER(float, apBase, 0);

            sprintf(apString, "%f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f, %f",
                    pValues[0], pValues[1], pValues[2], pValues[3], pValues[4], pValues[5], pValues[6], pValues[7],
                    pValues[8], pValues[9], pValues[10], pValues[11], pValues[12], pValues[13], pValues[14], pValues[15]);
            break;
        }

        case eLMT_QUAT:
            sprintf(apString, "%f, %f, %f, %f", LION_MEMBER(float, apBase, 0), LION_MEMBER(float, apBase, 1),
                    LION_MEMBER(float, apBase, 2), LION_MEMBER(float, apBase, 3));
            break;

        case eLMT_STRING:
            sprintf(apString, "%s", LION_MEMBER(const char *, apBase, 0));
            break;

        case eLMT_VECTOR:
            sprintf(apString, "%f, %f, %f", LION_MEMBER(float, apBase, 0), LION_MEMBER(float, apBase, 1),
                    LION_MEMBER(float, apBase, 2));
            break;

        default:
            break;
        }
    }
    else
    {
        unsigned int key = 0;

        switch (mType)
        {
        case eLMT_U8:
            key = LION_MEMBER(unsigned char, apBase, 0);
            break;

        case eLMT_S8:
            key = LION_MEMBER(signed char, apBase, 0);
            break;

        case eLMT_U16:
            key = LION_MEMBER(unsigned short, apBase, 0);
            break;

        case eLMT_S16:
            key = LION_MEMBER(short, apBase, 0);
            break;

        case eLMT_U32:
        case eLMT_S32:
            key = LION_MEMBER(unsigned int, apBase, 0);
            break;

        default:
            break;
        }

        sprintf(apString, "%s", mpKeyStringTable->GetpString(key));
    }
}

/**
  \brief Writes the member's value and a line end.
*/
// 0x831E1E88
void sLionMemberToken::TextOutput(void *apBase, iLionTokeniserWriter *apWriter) const
{
    char text[256];

    if (apBase != NULL && apWriter != NULL)
    {
        ValueToString(apBase, text);
        apWriter->Write(text);
        apWriter->Write("\n");
    }
}

/**
  \brief Stores the value of the parsed line (`name = value...`, the value from argument 2 on) as
         element aIndex of an array of the token's type. FLAG elements are cleared with the mask
         itself rather than its complement, as the shipped code does.
  \param apArray  The array.
  \param aIndex   The element.
  \param apToken  The token describing the element type.
*/
// 0x831E1F00
void cLionArgsParser::ArrayValueWrite(void *apArray, unsigned int aIndex, const sLionMemberToken *apToken)
{
    int value;

    if (apToken->mpKeyStringTable == NULL || apToken->mType == eLMT_FLAG)
    {
        value = atoi(mpArgs[2]);
    }
    else
    {
        value = apToken->mpKeyStringTable->GetKey(mpArgs[2]);
    }

    switch (apToken->mType)
    {
    case eLMT_U8:
    case eLMT_S8:
        ((unsigned char *)apArray)[aIndex] = (unsigned char)value;
        break;

    case eLMT_U16:
    case eLMT_S16:
        ((unsigned short *)apArray)[aIndex] = (unsigned short)value;
        break;

    case eLMT_U32:
    case eLMT_S32:
        ((unsigned int *)apArray)[aIndex] = value;
        break;

    case eLMT_FP32:
        ((float *)apArray)[aIndex] = (float)atof(mpArgs[2]);
        break;

    case eLMT_FLAG:
        if (value != 0)
        {
            ((unsigned int *)apArray)[aIndex] |= apToken->mFlagMask;
        }
        else
        {
            ((unsigned int *)apArray)[aIndex] &= apToken->mFlagMask;
        }
        break;

    case eLMT_HASH:
        ((unsigned int *)apArray)[aIndex] = ELFHASH::BuildHash(mpArgs[2], 0);
        break;

    case eLMT_RGBA:
        if (mArgCount >= 6)
        {
            ((cColour8 *)apArray)[aIndex].SetRGBA((unsigned char)atoi(mpArgs[2]), (unsigned char)atoi(mpArgs[3]),
                                                  (unsigned char)atoi(mpArgs[4]), (unsigned char)atoi(mpArgs[5]));
        }
        break;

    case eLMT_MATRIX:
    {
        float *pValues = (float *)&((cMatrix *)apArray)[aIndex];

        if (mArgCount >= 18)
        {
            for (unsigned short element = 0; element < 16; ++element)
            {
                pValues[element] = (float)atof(mpArgs[2 + element]);
            }
        }
        break;
    }

    case eLMT_QUAT:
        if (mArgCount >= 6)
        {
            ((cQuat *)apArray)[aIndex].Set((float)atof(mpArgs[2]), (float)atof(mpArgs[3]), (float)atof(mpArgs[4]),
                                           (float)atof(mpArgs[5]));
        }
        break;

    case eLMT_VECTOR:
    {
        cVector &vector = ((cVector *)apArray)[aIndex];

        if (mArgCount >= 5)
        {
            vector.Set((float)atof(mpArgs[2]), (float)atof(mpArgs[3]), (float)atof(mpArgs[4]));
        }

        // w is optional.
        if (mArgCount < 6)
        {
            vector.SetW(0.0f);
        }
        else
        {
            vector.SetW((float)atof(mpArgs[5]));
        }
        break;
    }

    default:
        break;
    }
}

/**
  \brief Whether the parsed line is a chunk header: `< TYPE name = "value" >`.
*/
// 0x831E2288
unsigned int cLionArgsParser::IsChunkHeader() const
{
    unsigned int isHeader = false;

    if (mArgCount >= 6 && mpArgs[0][0] == '<' && mpArgs[3][0] == '=' && mpArgs[5][0] == '>')
    {
        isHeader = true;
    }

    return isHeader;
}

/**
  \brief Starts a new argument at the end of the buffer (ignored once kMAX_ARGS are in use).
*/
// 0x831E22D8
void cLionArgsParser::ArgCreate()
{
    if (mArgCount < kMAX_ARGS)
    {
        mpArgs[mArgCount] = &mBuffer[mBufferSize];
        ++mArgCount;
    }
}

/**
  \brief Finds a token by name.
  \param apName  The name (compared case-insensitively).
  \return        The token, NULL when there is none.
*/
// 0x831E2310
sLionMemberToken *cLionTokenTable::GetpToken(const char *apName) const
{
    sLionMemberToken *pFound = NULL;

    if (apName != NULL)
    {
        const unsigned int hash = ELFHASH::BuildHash(apName, 0);

        unsigned int index = 0;

        do
        {
            if (mpTokens[index].mType == eLMT_NONE)
            {
                break;
            }

            if (hash == mpTokens[index].mHash && xcore::stricmp(apName, mpTokens[index].mpName) == 0)
            {
                pFound = &mpTokens[index];
            }

            ++index;
        } while (pFound == NULL);
    }

    return pFound;
}

/**
  \brief Stores the ELFHASH of every token's name, for GetpToken.
*/
// 0x831E2398
void cLionTokenTable::BuildHashes()
{
    for (sLionMemberToken *pToken = mpTokens; pToken->mType != eLMT_NONE; ++pToken)
    {
        if (pToken->mpName != NULL)
        {
            pToken->mHash = ELFHASH::BuildHash(pToken->mpName, 0);
        }
        else
        {
            pToken->mHash = 0;
        }
    }
}

/**
  \brief Warns about tokens whose type size differs from their offset (the shipped check compares the
         size with mOffset; CALLBACK tokens are skipped).
*/
// 0x831E2408
void cLionTokenTable::Validate()
{
    cKeyValueTable sizeTable(gLionMemberTypeSizes, eLMT_COUNT);

    for (sLionMemberToken *pToken = mpTokens; pToken->mType != eLMT_NONE; ++pToken)
    {
        if (sizeTable.GetValue(pToken->mType) != pToken->mOffset && pToken->mType != eLMT_CALLBACK)
        {
#line 1436
            XCORE_PRINT("Particle", "cLionTokenTable::Validate() : WARNING : size mismatch : %s\n", pToken->mpName);
        }
    }
}

// 0x831E24B0
unsigned int cLionTokenTable::GetTokenCount() const
{
    unsigned int count = 0;

    if (mpTokens != NULL)
    {
        for (const sLionMemberToken *pToken = mpTokens; pToken->mType != eLMT_NONE; ++pToken)
        {
            ++count;
        }
    }

    return count;
}

/**
  \brief The size of the structure the tokens describe: the end of the last member.
*/
// 0x831E24E8
unsigned int cLionTokenTable::GetStructSize() const
{
    unsigned int size = 0;

    if (mpTokens != NULL)
    {
        for (const sLionMemberToken *pToken = mpTokens; pToken->mType != eLMT_NONE; ++pToken)
        {
            if (pToken->mOffset + pToken->GetSize() > size)
            {
                size = pToken->mOffset + pToken->GetSize();
            }
        }
    }

    return size;
}

/**
  \brief Stores the value of a parsed `name = value...` line into the member of that name.
  \param aArgs        The parsed line.
  \param apBase       The structure.
  \param apAllocator  Needed for STRING members (only checked: the copy comes from LionSmallAlloc).
*/
// 0x831E2560
void cLionTokenTable::MemberBuild(cLionArgsParser &aArgs, void *apBase, EA::Allocator::ITaggedAllocator *apAllocator) const
{
    if (aArgs.GetArgCount() < 3)
    {
        return;
    }

    sLionMemberToken *pToken = GetpToken(aArgs.GetpArg(0));

    if (pToken == NULL)
    {
#line 1643
        XCORE_PRINT("Particle", "cLionTokenTable::MemberBuild() : WARNING : member not found %s\n", aArgs.GetpArg(0));
        return;
    }

    unsigned int value;

    if (pToken->mpKeyStringTable == NULL || pToken->mType == eLMT_FLAG || pToken->mType == eLMT_CALLBACK)
    {
        value = atoi(aArgs.GetpArg(2));
    }
    else
    {
        value = pToken->mpKeyStringTable->GetKey(aArgs.GetpArg(2));
    }

    switch (pToken->mType)
    {
    case eLMT_U8:
    case eLMT_S8:
        *(unsigned char *)pToken->GetpData(apBase) = (unsigned char)value;
        break;

    case eLMT_U16:
    case eLMT_S16:
        *(unsigned short *)pToken->GetpData(apBase) = (unsigned short)value;
        break;

    case eLMT_U32:
    case eLMT_S32:
        *(unsigned int *)pToken->GetpData(apBase) = value;
        break;

    case eLMT_FP32:
        *(float *)pToken->GetpData(apBase) = (float)atof(aArgs.GetpArg(2));
        break;

    case eLMT_CALLBACK:
        if (pToken->mpCallback != NULL)
        {
            pToken->mpCallback->Build(aArgs, apBase, pToken->GetpData(apBase));
        }
        break;

    case eLMT_FLAG:
        if (atoi(aArgs.GetpArg(2)) != 0)
        {
            *(unsigned int *)pToken->GetpData(apBase) |= pToken->mFlagMask;
        }
        else
        {
            *(unsigned int *)pToken->GetpData(apBase) &= ~pToken->mFlagMask;
        }
        break;

    case eLMT_HASH:
        *(unsigned int *)pToken->GetpData(apBase) = ELFHASH::BuildHash(aArgs.GetpArg(2), 0);
        break;

    case eLMT_RGBA:
        if (aArgs.GetArgCount() >= 6)
        {
            ((cColour8 *)pToken->GetpData(apBase))->SetRGBA((unsigned char)atoi(aArgs.GetpArg(2)), (unsigned char)atoi(aArgs.GetpArg(3)),
                                                     (unsigned char)atoi(aArgs.GetpArg(4)), (unsigned char)atoi(aArgs.GetpArg(5)));
        }
        break;

    case eLMT_MATRIX:
    {
        float *pValues = (float *)pToken->GetpData(apBase);

        if (aArgs.GetArgCount() >= 18)
        {
            for (unsigned short element = 0; element < 16; ++element)
            {
                pValues[element] = (float)atof(aArgs.GetpArg(2 + element));
            }
        }
        break;
    }

    case eLMT_QUAT:
        if (aArgs.GetArgCount() >= 6)
        {
            ((cQuat *)pToken->GetpData(apBase))->Set((float)atof(aArgs.GetpArg(2)), (float)atof(aArgs.GetpArg(3)),
                                              (float)atof(aArgs.GetpArg(4)), (float)atof(aArgs.GetpArg(5)));
        }
        break;

    case eLMT_STRING:
        if (apAllocator != NULL)
        {
            *(char **)pToken->GetpData(apBase) = (char *)LionSmallAlloc::Alloc(strlen(aArgs.GetpArg(2)) + 1);
            strcpy(*(char **)pToken->GetpData(apBase), aArgs.GetpArg(2));
        }
        break;

    case eLMT_VECTOR:
        if (aArgs.GetArgCount() >= 5)
        {
            ((cVector *)pToken->GetpData(apBase))->Set((float)atof(aArgs.GetpArg(2)), (float)atof(aArgs.GetpArg(3)),
                                                (float)atof(aArgs.GetpArg(4)));
        }

        // w is optional.
        if (aArgs.GetArgCount() < 6)
        {
            ((cVector *)pToken->GetpData(apBase))->SetW(0.0f);
        }
        else
        {
            ((cVector *)pToken->GetpData(apBase))->SetW((float)atof(aArgs.GetpArg(5)));
        }
        break;

    default:
        break;
    }
}

/**
  \brief Frees the STRING members of a structure (allocated by MemberBuild) and clears them.
*/
// 0x831E2A08
void cLionTokenTable::MemberFree(void *apBase, EA::Allocator::ITaggedAllocator *apAllocator) const
{
    if (apBase == NULL || apAllocator == NULL)
    {
        return;
    }

    for (sLionMemberToken *pToken = mpTokens; pToken->mType != eLMT_NONE; ++pToken)
    {
        if (pToken->mType == eLMT_STRING)
        {
            if (*(char **)pToken->GetpData(apBase) != NULL)
            {
                LionSmallAlloc::DeAlloc(*(char **)pToken->GetpData(apBase));
                *(char **)pToken->GetpData(apBase) = NULL;
            }
        }
    }
}

/**
  \brief The first token whose member differs between two structures (NULL when none does).
*/
// 0x831E2A78
sLionMemberToken *cLionTokenTable::GetDiffFirst(const void *apBaseA, const void *apBaseB) const
{
    for (sLionMemberToken *pToken = mpTokens; pToken->mType != eLMT_NONE; ++pToken)
    {
        if (!pToken->AreEqual(apBaseA, apBaseB))
        {
            return pToken;
        }
    }

    return NULL;
}

/**
  \brief The next token after apToken whose member differs between two structures (NULL when none does).
*/
// 0x831E2AE0
sLionMemberToken *cLionTokenTable::GetDiffNext(const void *apBaseA, const void *apBaseB, sLionMemberToken *apToken) const
{
    if (apBaseA == NULL || apBaseB == NULL || apToken == NULL || apToken->mType == eLMT_NONE)
    {
        return NULL;
    }

    for (sLionMemberToken *pToken = apToken + 1; pToken->mType != eLMT_NONE; ++pToken)
    {
        if (!pToken->AreEqual(apBaseA, apBaseB))
        {
            return pToken;
        }
    }

    return NULL;
}

/**
  \brief Writes every member as a `name = value` line (only the names when apBase is NULL).
*/
// 0x831E2B70
void cLionTokenTable::StructWrite(void *apBase, iLionTokeniserWriter *apWriter)
{
    char text[256];

    for (const sLionMemberToken *pToken = mpTokens; pToken->mType != eLMT_NONE; ++pToken)
    {
        apWriter->Write(pToken->mpName);
        apWriter->Write(" = ");

        if (apBase != NULL)
        {
            pToken->ValueToString(apBase, text);
            apWriter->Write(text);
            apWriter->Write("\n");
        }
    }
}

// 0x831E2C30
void cLionTokenTable::Add(const void *apBaseA, const void *apBaseB, void *apOut) const
{
    if (apBaseA != NULL && apBaseB != NULL && apOut != NULL)
    {
        for (const sLionMemberToken *pToken = mpTokens; pToken->mType != eLMT_NONE; ++pToken)
        {
            pToken->Add(apBaseA, apBaseB, apOut);
        }
    }
}

// 0x831E2CA0
void cLionTokenTable::Mul(const void *apBase, void *apOut, float aScale) const
{
    if (apBase != NULL && apOut != NULL)
    {
        for (const sLionMemberToken *pToken = mpTokens; pToken->mType != eLMT_NONE; ++pToken)
        {
            pToken->Mul(apBase, apOut, aScale);
        }
    }
}

// 0x831E2D10
void cLionTokenTable::Min(const void *apBaseA, const void *apBaseB, void *apOut) const
{
    if (apBaseA != NULL && apBaseB != NULL && apOut != NULL)
    {
        for (const sLionMemberToken *pToken = mpTokens; pToken->mType != eLMT_NONE; ++pToken)
        {
            pToken->Min(apBaseA, apBaseB, apOut);
        }
    }
}

// 0x831E2D80
void cLionTokenTable::Max(const void *apBaseA, const void *apBaseB, void *apOut) const
{
    if (apBaseA != NULL && apBaseB != NULL && apOut != NULL)
    {
        for (const sLionMemberToken *pToken = mpTokens; pToken->mType != eLMT_NONE; ++pToken)
        {
            pToken->Max(apBaseA, apBaseB, apOut);
        }
    }
}

/**
  \brief The summed sLionMemberToken::GetError of every member.
*/
// 0x831E2DF0
float cLionTokenTable::GetError(const void *apBaseA, const void *apBaseB, const void *apBaseC, const void *apBaseD) const
{
    float error = 0.0f;

    if (apBaseA != NULL && apBaseB != NULL && apBaseC != NULL && apBaseD != NULL)
    {
        for (const sLionMemberToken *pToken = mpTokens; pToken->mType != eLMT_NONE; ++pToken)
        {
            error += pToken->GetError(apBaseA, apBaseB, apBaseC, apBaseD);
        }
    }

    return error;
}

/**
  \brief Blends the member of two structures into a third: integers and floats linearly (integers
         truncated), RGBA through cColour8::Lerp and then again per channel, MATRIX through quaternion
         slerp (the result has no translation), QUAT by slerp, VECTOR x, y and z linearly. Other types
         copy as Min does.
  \param apFrom    The structure at weight 0.
  \param apTo      The structure at weight 1.
  \param aWeight   The weight, 0..1.
  \param apOut     The result.
*/
// 0x831E3140
void sLionMemberToken::Lerp(const void *apFrom, const void *apTo, float aWeight, void *apOut) const
{
    if (apFrom == NULL || apTo == NULL || apOut == NULL)
    {
        return;
    }

    switch (mType)
    {
    case eLMT_U8:
    {
        const unsigned char from = LION_MEMBER(unsigned char, apFrom, 0);

        LION_MEMBER(unsigned char, apOut, 0) = (unsigned char)((LION_MEMBER(unsigned char, apTo, 0) - from) * aWeight) + from;
        break;
    }

    case eLMT_S8:
    {
        const signed char from = LION_MEMBER(signed char, apFrom, 0);

        LION_MEMBER(signed char, apOut, 0) = (signed char)((LION_MEMBER(signed char, apTo, 0) - from) * aWeight) + from;
        break;
    }

    case eLMT_U16:
    {
        const unsigned short from = LION_MEMBER(unsigned short, apFrom, 0);

        LION_MEMBER(unsigned short, apOut, 0) = (unsigned short)((LION_MEMBER(unsigned short, apTo, 0) - from) * aWeight) + from;
        break;
    }

    case eLMT_S16:
    {
        const short from = LION_MEMBER(short, apFrom, 0);

        LION_MEMBER(short, apOut, 0) = (short)((LION_MEMBER(short, apTo, 0) - from) * aWeight) + from;
        break;
    }

    case eLMT_U32:
    {
        const unsigned int from = LION_MEMBER(unsigned int, apFrom, 0);

        LION_MEMBER(unsigned int, apOut, 0) = (unsigned int)((LION_MEMBER(unsigned int, apTo, 0) - from) * aWeight) + from;
        break;
    }

    case eLMT_S32:
    {
        const int from = LION_MEMBER(int, apFrom, 0);

        LION_MEMBER(int, apOut, 0) = (int)((LION_MEMBER(int, apTo, 0) - from) * aWeight) + from;
        break;
    }

    case eLMT_FP32:
        LION_MEMBER(float, apOut, 0) = (LION_MEMBER(float, apTo, 0) - LION_MEMBER(float, apFrom, 0)) * aWeight + LION_MEMBER(float, apFrom, 0);
        break;

    case eLMT_CALLBACK:
        if (mpCallback != NULL)
        {
            mpCallback->Lerp(apFrom, apTo, aWeight, apOut);
        }
        break;

    case eLMT_RGBA:
        LION_MEMBER(cColour8, apOut, 0).Lerp(LION_MEMBER(cColour8, apFrom, 0), LION_MEMBER(cColour8, apTo, 0), aWeight);

        for (int channel = 0; channel < 4; ++channel)
        {
            const unsigned char from = LION_MEMBER(unsigned char, apFrom, channel);

            LION_MEMBER(unsigned char, apOut, channel) = (unsigned char)((LION_MEMBER(unsigned char, apTo, channel) - from) * aWeight) + from;
        }
        break;

    case eLMT_MATRIX:
    {
        cQuat from;
        cQuat to;

        from.FromMatrix(LION_MEMBER(cMatrix, apFrom, 0));
        to.FromMatrix(LION_MEMBER(cMatrix, apTo, 0));
        from.Slerp(from, to, aWeight);
        from.ToMatrix(LION_MEMBER(cMatrix, apOut, 0));
        break;
    }

    case eLMT_QUAT:
        LION_MEMBER(cQuat, apOut, 0).Slerp(LION_MEMBER(cQuat, apFrom, 0), LION_MEMBER(cQuat, apTo, 0), aWeight);
        break;

    case eLMT_VECTOR:
        for (int component = 0; component < 3; ++component)
        {
            LION_MEMBER(float, apOut, component) = LION_MEMBER(float, apFrom, component) +
                                                   (LION_MEMBER(float, apTo, component) - LION_MEMBER(float, apFrom, component)) * aWeight;
        }
        break;

    default:
        memcpy(apOut, apFrom, GetSize());
        break;
    }
}

/**
  \brief Splits text into arguments, from aStart up to aEnd, a 0 character or the end of the line.
  \param apText  The text.
  \param aStart  Where to start.
  \param aEnd    Where the text ends.
  \return        Where parsing stopped (after the line end), for the next call.
*/
// 0x831E3668
unsigned int cLionArgsParser::BuildArgs(const char *apText, unsigned int aStart, unsigned int aEnd)
{
    if (gLionTokeniserCharTypeTableBuiltFlag == 0)
    {
        LionTokeniser_BuildCharTypeTable();
    }

    unsigned int state = eSTATE_BETWEEN_ARGS;
    bool lineEnded = false;
    bool quoted = false;
    unsigned int position = aStart;

    mArgCount = 0;
    mBufferSize = 0;

    while (position < aEnd)
    {
        const char c = apText[position];

        if (c == 0 || lineEnded)
        {
            break;
        }

        if (state == eSTATE_BETWEEN_ARGS)
        {
            switch (gLionTokeniserCharTypeTable[c])
            {
            case eCHAR_NORMAL:
                // The character is read again as the argument's first.
                ArgCreate();
                state = eSTATE_IN_ARG;
                break;

            case eCHAR_QUOTE:
                quoted = true;
                ++position;
                ArgCreate();
                state = eSTATE_IN_ARG;
                break;

            case eCHAR_END_OF_LINE:
                lineEnded = true;
                ++position;
                break;

            case eCHAR_SYMBOL:
                ArgCreate();
                mBuffer[mBufferSize++] = gLionTokeniserCharMap[c];
                mBuffer[mBufferSize++] = gLionTokeniserCharMap[0];
                ++position;
                break;

            default:
                ++position;
                break;
            }
        }
        else if (state == eSTATE_IN_ARG)
        {
            const unsigned char type = gLionTokeniserCharTypeTable[c];

            if (type == eCHAR_NORMAL)
            {
                mBuffer[mBufferSize++] = gLionTokeniserCharMap[c];
                ++position;
            }
            else if (type == eCHAR_QUOTE)
            {
                if (quoted)
                {
                    state = eSTATE_BETWEEN_ARGS;
                    quoted = false;
                    mBuffer[mBufferSize++] = gLionTokeniserCharMap[0];
                }
                else
                {
                    mBuffer[mBufferSize++] = gLionTokeniserCharMap[c];
                }

                ++position;
            }
            else if (type == eCHAR_WHITE_SPACE)
            {
                if (quoted)
                {
                    mBuffer[mBufferSize++] = gLionTokeniserCharMap[c];
                    ++position;
                }
                else
                {
                    // Ends the argument; the character is read again between arguments.
                    mBuffer[mBufferSize++] = gLionTokeniserCharMap[0];
                    state = eSTATE_BETWEEN_ARGS;
                }
            }
            else
            {
                // Separators, symbols and line ends end the argument (even a quoted one) and are read
                // again between arguments.
                mBuffer[mBufferSize++] = gLionTokeniserCharMap[0];
                quoted = false;
                state = eSTATE_BETWEEN_ARGS;
            }
        }
    }

    mBuffer[mBufferSize++] = gLionTokeniserCharMap[0];
    return position;
}

/**
  \brief Blends every member (sLionMemberToken::Lerp).
*/
// 0x831E3898
void cLionTokenTable::Lerp(const void *apFrom, const void *apTo, float aWeight, void *apOut) const
{
    if (apFrom != NULL && apTo != NULL && apOut != NULL)
    {
        for (const sLionMemberToken *pToken = mpTokens; pToken->mType != eLMT_NONE; ++pToken)
        {
            pToken->Lerp(apFrom, apTo, aWeight, apOut);
        }
    }
}

/**
  \brief Counts the chunk headers of a type in a chunk body, up to the '}' that closes it.
  \param apText       The text.
  \param aStart       Where the body starts.
  \param aEnd         Where the text ends.
  \param apChunkName  The chunk type (compared case-insensitively with the header's second argument).
  \return             The number of such headers.
*/
// 0x831E3918
unsigned int cLionArgsParser::GetChunkCount(const char *apText, unsigned int aStart, unsigned int aEnd, const char *apChunkName)
{
    bool done = false;
    unsigned int position = aStart;
    unsigned int count = 0;
    int depth = 0;

    while (position < aEnd && !done)
    {
        position = BuildArgs(apText, position, aEnd);

        if (mArgCount != 0)
        {
            if (IsChunkHeader())
            {
                if (xcore::stricmp(mpArgs[1], apChunkName) == 0)
                {
                    ++count;
                }
            }
            else if (mpArgs[0][0] == '{')
            {
                ++depth;
            }
            else if (mpArgs[0][0] == '}')
            {
                done = --depth == 0;
            }
        }
    }

    return count;
}

/**
  \brief Skips a chunk body, up to the '}' that closes it.
  \return  Where the text after the body starts.
*/
// 0x831E39F0
unsigned int cLionArgsParser::ChunkSkip(const char *apText, unsigned int aStart, unsigned int aEnd)
{
    bool done = false;
    unsigned int position = aStart;
    int depth = 0;

    while (position < aEnd && !done)
    {
        position = BuildArgs(apText, position, aEnd);

        if (mArgCount != 0)
        {
            if (mpArgs[0][0] == '{')
            {
                ++depth;
            }
            else if (mpArgs[0][0] == '}')
            {
                done = --depth == 0;
            }
        }
    }

    return position;
}

/**
  \brief Splits a whole 0-terminated string into arguments.
*/
// 0x831E3A78
void cLionArgsParser::BuildArgs(const char *apText)
{
    BuildArgs(apText, 0, strlen(apText));
}

#undef LION_MAX
#undef LION_MIN
#undef LION_MEMBER
