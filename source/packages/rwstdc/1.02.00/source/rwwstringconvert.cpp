// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::stdc number conversions on wide (wchar_t) strings: decimal and hexadecimal text to int,
/// __int64, float and unsigned int, int, __int64 and unsigned int to text (bases 2 to 10, or
/// hexadecimal), and plain copies between 8-bit and wide strings.
///
/// The functions sit on the lines of the original source: the assertions pass __LINE__.

#include "eaassert/eaassert.h"
#include "rw/core/stdc/wstring.h"

namespace rw {
namespace core {
namespace stdc {

/** \brief Writes the decimal digits of source (nothing when it is not positive), most significant
           first, and returns the position after them. */








// 0x833F1430
static wchar_t *IToWRecurse(wchar_t *destPtr, int source)
{
    // The higher digits first, then this one.
    if (source > 0)
    {
        destPtr = IToWRecurse(destPtr, source / 10);
        *destPtr++ = (wchar_t)(source % 10 + L'0');
    }
    return destPtr;
}

/** \brief Writes the digits of source in base (2 to 10), most significant first, and returns the
           position after them (nothing for 0). */



// 0x833F14A8
static wchar_t *IToWRecurse(wchar_t *destPtr, unsigned int source, int base)
{
    // The higher digits first, then this one.
    if (source != 0)
    {
        destPtr = IToWRecurse(destPtr, source / base, base);
        *destPtr++ = (wchar_t)(source % base + L'0');
    }
    return destPtr;
}

/** \brief Writes the decimal digits of source (nothing when it is not positive), most significant
           first, and returns the position after them. */


// 0x833F1510
static wchar_t *I64ToWRecurse(wchar_t *destPtr, __int64 source)
{
    // The higher digits first, then this one.
    if (source > 0)
    {
        destPtr = I64ToWRecurse(destPtr, source / 10);
        *destPtr++ = (wchar_t)(source % 10 + L'0');
    }
    return destPtr;
}

/** \brief Writes the digits of source in base (2 to 10), most significant first, and returns the
           position after them (nothing for 0). Unlike rwstringconvert.cpp's I64ToARecurse, this
           one divides by the whole 64-bit base. */


// 0x833F1598
static wchar_t *I64ToWRecurse(wchar_t *destPtr, unsigned __int64 source, __int64 base)
{
    // The higher digits first, then this one.
    if (source > 0)
    {
        destPtr = I64ToWRecurse(destPtr, source / base, base);
        *destPtr++ = (wchar_t)(source % base + L'0');
    }
    return destPtr;
}

/** \brief Writes the hexadecimal digits of source with capital A to F, most significant first, and
           returns the position after them (nothing for 0). */



// 0x833F1600
static wchar_t *XToWRecurseCap(wchar_t *destPtr, unsigned int source)
{
    if (source != 0)
    {
        unsigned int digit;

        destPtr = XToWRecurseCap(destPtr, source >> 4);
        digit = source & 0xF;

        *destPtr++ = (wchar_t)((digit < 10) ? (digit + L'0') : (digit - 10 + L'A'));
    }

    return destPtr;
}

/** \brief Writes the hexadecimal digits of source with small a to f, most significant first, and
           returns the position after them (nothing for 0). */






// 0x833F1658
static wchar_t *XToWRecurseNoCap(wchar_t *destPtr, unsigned int source)
{
    if (source != 0)
    {
        unsigned int digit;

        destPtr = XToWRecurseNoCap(destPtr, source >> 4);
        digit = source & 0xF;

        *destPtr++ = (wchar_t)((digit < 10) ? (digit + L'0') : (digit - 10 + L'a'));
    }

    return destPtr;
}

/**
  \brief Reads a decimal integer: skips to the first '-' or digit, then reads an optional '-' and
         the digits up to the first other character.
  \param sourcePtr  The text.
  \return           The number (0 when there are no digits).
*/















// 0x833F16B0
int ConvertWToI(const wchar_t *sourcePtr)
{
    bool negative;
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::ConvertWToI, Error: NULL Pointer passed as the source parameter");

    negative = false;
    __int64 value = 0; // accumulated in 64 bits, returned truncated
    while ((*sourcePtr != 0) && (*sourcePtr != L'-') && ((*sourcePtr < L'0') || (*sourcePtr > L'9')))
    {
        ++sourcePtr;
    }

    if (*sourcePtr == L'-')
    {
        negative = true;
        ++sourcePtr;
    }

    while ((*sourcePtr != 0) && (*sourcePtr >= L'0') && (*sourcePtr <= L'9'))
    {
        value = value * 10 + (*sourcePtr - L'0');
        ++sourcePtr;
    }

    if (negative)
    {
        value = -value;
    }
    return (int)value;
}

/**
  \brief Reads a decimal 64-bit integer: skips to the first '-' or digit, then reads an optional '-'
         and the digits up to the first other character.
  \param sourcePtr  The text.
  \return           The number (0 when there are no digits).
*/







// 0x833F17E0
__int64 ConvertWToI64(const wchar_t *sourcePtr)
{
    bool negative;
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::ConvertWToI, Error: NULL Pointer passed as the source parameter");

    negative = false;
    __int64 value = 0;

    while ((*sourcePtr != 0) && (*sourcePtr != L'-') && ((*sourcePtr < L'0') || (*sourcePtr > L'9')))
    {
        ++sourcePtr;
    }

    if (*sourcePtr == L'-')
    {
        negative = true;
        ++sourcePtr;
    }

    while ((*sourcePtr != 0) && (*sourcePtr >= L'0') && (*sourcePtr <= L'9'))
    {
        value = value * 10 + (*sourcePtr - L'0');
        ++sourcePtr;
    }

    if (negative)
    {
        return -value;
    }
    return value;
}

/**
  \brief Reads a decimal floating point number: skips to the first '-', '.' or digit, reads digits,
         '.' and '-' (anywhere in the mantissa), then an optional exponent ("e" or "E", digits and '-').
  \param sourcePtr  The text.
  \return           The number.
*/



// 0x833F18F8
float ConvertWToF(const wchar_t *sourcePtr)
{
    bool negative, decimalPoint, negativeExponent;
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::ConvertWToF, Error: NULL Pointer passed as the source parameter");
    wchar_t c;
    while ((*sourcePtr != 0) && (*sourcePtr != L'-') && ((*sourcePtr < L'0') || (*sourcePtr > L'9')) && (*sourcePtr != L'.'))
    {
        ++sourcePtr;
    }
    negative = false;
    decimalPoint = false;
    negativeExponent = false;
    float divisor = 1.0f, mantissa = 0.0f;
    int exponent = 0;

    // The mantissa: the digits make up an integer, divided by 10 for each digit after the '.'.
    while ((c = *sourcePtr) != 0)
    {
        if (((c < L'0') || (c > L'9')) && (c != L'.') && (c != L'-'))
        {
            break;
        }
        if ((c >= L'0') && (c <= L'9'))
        {
            mantissa = mantissa * 10.0f + (float)(unsigned int)(c - L'0'); // converted as unsigned, as in the binary
            if (decimalPoint)
            {
                divisor *= 10.0f;
            }
        }
        else if (c == L'.')
        {
            decimalPoint = true;
        }
        else if (c == L'-')
        {
            negative = true;
        }
        ++sourcePtr;
    }

    float result = mantissa / divisor;
    if (negative)
    {
        result = -result;
    }

    if ((*sourcePtr == L'E') || (*sourcePtr == L'e'))
    {
        const wchar_t *exponentPtr = sourcePtr + 1;
        while ((c = *exponentPtr) != 0)
        {
            if (((c < L'0') || (c > L'9')) && (c != L'-'))
            {
                break;
            }
            if ((c >= L'0') && (c <= L'9'))
            {
                exponent = exponent * 10 + (c - L'0');
            }
            else if (c == L'-')
            {
                negativeExponent = true;
            }
            ++exponentPtr;
        }

        if (negativeExponent)
        {
            exponent = -exponent;
        }

        // Scale by 10^exponent, four powers of ten at a time while possible.
        if (exponent > 0)
        {
            while (exponent >= 4)
            {
                result *= 10000.0f;
                exponent -= 4;
            }
            while (exponent > 0)
            {
                result *= 10.0f;
                --exponent;
            }
        }
        else if (exponent < 0)
        {
            while (exponent <= -4)
            {
                result *= 0.0001f;
                exponent += 4;
            }
            while (exponent < 0)
            {
                result *= 0.1f;
                ++exponent;
            }
        }
    }

    return result;
}

/** \brief Reads a hexadecimal number (no "0x"): skips to the first '-' or hex digit, then reads hex digits.
    \param sourcePtr  The text.
    \return           The number (0 when there are no digits). */


// 0x833F1C58
unsigned int ConvertWToX(const wchar_t *sourcePtr)
{
    unsigned int value;
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::ConvertWToX, Error: NULL Pointer passed as the source parameter");
    wchar_t c;
    while ((*sourcePtr != 0) && (*sourcePtr != L'-') && ((*sourcePtr < L'0') || (*sourcePtr > L'9')) &&
           ((*sourcePtr < L'A') || (*sourcePtr > L'F')) && ((*sourcePtr < L'a') || (*sourcePtr > L'f')))
    {
        ++sourcePtr;
    }

    value = 0;

    while ((c = *sourcePtr) != 0)
    {
        if (((c < L'0') || (c > L'9')) && ((c < L'A') || (c > L'F')) && ((c < L'a') || (c > L'f')))
        {
            break;
        }

        if ((c >= L'0') && (c <= L'9'))
        {
            value = value * 16 + c - L'0';
        }
        else if ((c >= L'A') && (c <= L'F'))
        {
            value = value * 16 + c - (L'A' - 10);
        }
        else if ((c >= L'a') && (c <= L'f'))
        {
            value = value * 16 + c - (L'a' - 10);
        }

        ++sourcePtr;
    }

    return value;
}

/**
  \brief Writes a number as text in base 2 to 10 ('-' only in base 10; other bases show the bits).
  \param source   The number.
  \param destPtr  Where to write (12 characters are enough for any int in base 10).
  \param base     The base (2 to 10).
  \return         destPtr.
*/




// 0x833F1DC8
wchar_t *ConvertIToW(int source, wchar_t *destPtr, int base)
{
    wchar_t *result;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::ConvertIToW, Error: NULL Pointer passed as the destination parameter");
    EA_ASSERT_MSG(((base>=2) && (base<=10)), "rw::core::stdc::ConvertIToW, Error: Base value has to be within 2 to 10");

    result = destPtr;

    if ((source < 0) && (base == 10))
    {
        // The most negative int has no positive counterpart.
        if (source == (int)0x80000000)
        {
            WStringCopy(destPtr, L"-2147483648");
            return destPtr;
        }

        source = -source;
        *destPtr++ = L'-';
    }

    if (source == 0)
    {
        destPtr[0] = L'0';
        destPtr[1] = 0;
        return result;
    }

    if (base == 10)
    {
        destPtr = IToWRecurse(destPtr, source);
    }
    else
    {
        destPtr = IToWRecurse(destPtr, (unsigned int)source, base);
    }

    *destPtr = 0;
    return result;
}

/**
  \brief Writes a 64-bit number as text in base 2 to 10 ('-' only in base 10; other bases show the bits).
  \param source   The number.
  \param destPtr  Where to write (21 characters are enough for any __int64 in base 10).
  \param base     The base (2 to 10).
  \return         destPtr.
*/







// 0x833F1F20
wchar_t *ConvertI64ToW(__int64 source, wchar_t *destPtr, __int64 base)
{
    wchar_t *result;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::ConvertIToW, Error: NULL Pointer passed as the destination parameter");
    EA_ASSERT_MSG(((base>=2) && (base<=10)), "rw::core::stdc::ConvertIToW, Error: Base value has to be within 2 to 10");

    result = destPtr;

    if ((source < 0) && (base == 10))
    {
        // The most negative __int64 has no positive counterpart.
        if (source == (__int64)0x8000000000000000ULL)
        {
            WStringCopy(destPtr, L"-9223372036854775808");
            return destPtr;
        }

        source = -source;
        *destPtr++ = L'-';
    }

    if (source == 0)
    {
        destPtr[0] = L'0';
        destPtr[1] = 0;
        return result;
    }

    if (base == 10)
    {
        destPtr = I64ToWRecurse(destPtr, source);
    }
    else
    {
        destPtr = I64ToWRecurse(destPtr, (unsigned __int64)source, base);
    }

    *destPtr = 0;
    return result;
}

/**
  \brief Writes a number as hexadecimal text (no "0x" prefix).
  \param source   The number.
  \param destPtr  Where to write (9 characters are enough).
  \param format   Whether the digits A to F are written in capitals.
  \return         destPtr.
*/






// 0x833F2078
wchar_t *ConvertXToW(unsigned int source, wchar_t *destPtr, HexFormat16 format)
{
    wchar_t *end;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::ConvertXToW, Error: NULL Pointer passed as the destination parameter");
    if (source == 0)
    {
        destPtr[0] = L'0';
        destPtr[1] = 0;
        return destPtr;
    }

    if (format == HEX16_CAPITALIZE)
    {
        end = XToWRecurseCap(destPtr, source);
    }
    else
    {
        end = XToWRecurseNoCap(destPtr, source);
    }

    *end = 0;
    return destPtr;
}

/**
  \brief Copies a wide string to an 8-bit string, keeping the low 8 bits of each character.
  \param destPtr    Where to copy to.
  \param sourcePtr  The wide string.
  \return           destPtr.
*/





// 0x833F2180
char *ConvertWToA(char *destPtr, const wchar_t *sourcePtr)
{

    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::ConvertWToA, Error: NULL Pointer passed as the source parameter");
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::ConvertWToA, Error: NULL Pointer passed as the destination parameter");

    char *result = destPtr;
    while (*sourcePtr != 0)
    {
        wchar_t c = *sourcePtr++;
        *destPtr++ = (char)c;
    }
    *destPtr = 0;
    return result;
}

/**
  \brief Copies an 8-bit string to a wide string; each char is taken as unsigned (0 to 255).
  \param destPtr    Where to copy to.
  \param sourcePtr  The 8-bit string.
  \return           destPtr.
*/



// 0x833F2260
wchar_t *ConvertAToW(wchar_t *destPtr, const char *sourcePtr)
{

    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::ConvertAToW, Error: NULL Pointer passed as the source parameter");
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::ConvertAToW, Error: NULL Pointer passed as the destination parameter");

    wchar_t *result = destPtr;
    while (*sourcePtr != 0)
    {
        // Through unsigned char, so characters 128 to 255 do not sign-extend.
        wchar_t c = (unsigned char)*sourcePtr++;
        *destPtr++ = c;
    }
    *destPtr = 0;
    return result;
}

} // namespace stdc
} // namespace core
} // namespace rw
