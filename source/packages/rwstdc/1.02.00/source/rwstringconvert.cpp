// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::stdc number conversions on 8-bit strings: decimal and hexadecimal text to int, __int64,
/// float and unsigned int, and int, __int64 and unsigned int to text (bases 2 to 10, or hexadecimal).
///
/// The functions sit on the lines of the original source: the assertions pass __LINE__.

#include "eaassert/eaassert.h"
#include "rw/core/stdc/string.h"

namespace rw {
namespace core {
namespace stdc {










/** \brief Writes the decimal digits of source (nothing when it is not positive), most significant
           first, and returns the position after them. */
// 0x833EE4F8
static char *IToARecurse(char *destPtr, int source)
{
    if (source > 0)
    {
        destPtr = IToARecurse(destPtr, source / 10);
        *destPtr++ = (char)(source % 10 + '0');
    }

    return destPtr;
}



/** \brief Writes the decimal digits of source (nothing when it is not positive), most significant
           first, and returns the position after them. */
// 0x833EE570
static char *I64ToARecurse(char *destPtr, __int64 source)
{
    if (source > 0)
    {
        destPtr = I64ToARecurse(destPtr, source / 10);
        *destPtr++ = (char)(source % 10 + '0');
    }

    return destPtr;
}





/** \brief Writes the digits of source in base (2 to 10), most significant first, and returns the
           position after them (nothing for 0). */
// 0x833EE5F8
static char *IToARecurse(char *destPtr, unsigned int source, int base)
{
    if (source != 0)
    {
        destPtr = IToARecurse(destPtr, source / base, base);
        *destPtr++ = (char)(source % base + '0');
    }

    return destPtr;
}




/** \brief Writes the digits of source in base (2 to 10; only its low 32 bits are used), most
           significant first, and returns the position after them (nothing for 0). */
// 0x833EE660
static char *I64ToARecurse(char *destPtr, unsigned __int64 source, __int64 base)
{
    if (source > 0)
    {
        destPtr = I64ToARecurse(destPtr, source / (unsigned int)base, base);
        *destPtr++ = (char)(source % (unsigned int)base + '0');
    }

    return destPtr;
}




/** \brief Writes the hexadecimal digits of source with capital A to F, most significant first, and
           returns the position after them (nothing for 0). */
// 0x833EE6C8
static char *XToARecurseCap(char *destPtr, unsigned int source)
{
    if (source != 0)
    {
        unsigned int digit;

        destPtr = XToARecurseCap(destPtr, source >> 4);
        digit = source & 0xF;

        *destPtr++ = (char)((digit < 10) ? (digit + '0') : (digit - 10 + 'A'));
    }

    return destPtr;
}







/** \brief Writes the hexadecimal digits of source with small a to f, most significant first, and
           returns the position after them (nothing for 0). */
// 0x833EE720
static char *XToARecurseNoCap(char *destPtr, unsigned int source)
{
    if (source != 0)
    {
        unsigned int digit;

        destPtr = XToARecurseNoCap(destPtr, source >> 4);
        digit = source & 0xF;

        *destPtr++ = (char)((digit < 10) ? (digit + '0') : (digit - 10 + 'a'));
    }

    return destPtr;
}

















/**
  \brief Reads a decimal integer: skips to the first '-' or digit, then reads an optional '-' and
         the digits up to the first other character.
  \param sourcePtr  The text.
  \return           The number (0 when there are no digits).
*/
// 0x833EE778
int ConvertAToI(const char *sourcePtr)
{
    bool negative;
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::ConvertAToI, Error: NULL Pointer passed as the source parameter");

    negative = false;
    __int64 value = 0; // accumulated in 64 bits, returned truncated

    while ((*sourcePtr != 0) && (*sourcePtr != '-') && ((*sourcePtr < '0') || (*sourcePtr > '9')))
    {
        ++sourcePtr;
    }

    if (*sourcePtr == '-')
    {
        negative = true;
        ++sourcePtr;
    }

    while ((*sourcePtr != 0) && (*sourcePtr >= '0') && (*sourcePtr <= '9'))
    {
        value = value * 10 + (*sourcePtr - '0');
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
// 0x833EE8B8
__int64 ConvertAToI64(const char *sourcePtr)
{
    bool negative;
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::ConvertAToI, Error: NULL Pointer passed as the source parameter");

    negative = false;
    __int64 value = 0;

    while ((*sourcePtr != 0) && (*sourcePtr != '-') && ((*sourcePtr < '0') || (*sourcePtr > '9')))
    {
        ++sourcePtr;
    }

    if (*sourcePtr == '-')
    {
        negative = true;
        ++sourcePtr;
    }

    while ((*sourcePtr != 0) && (*sourcePtr >= '0') && (*sourcePtr <= '9'))
    {
        value = value * 10 + (*sourcePtr - '0');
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
// 0x833EE9E0
float ConvertAToF(const char *sourcePtr)
{
    bool negative, decimalPoint, negativeExponent;
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::ConvertAToF, Error: NULL Pointer passed as the source parameter");
    char c;

    while ((*sourcePtr != 0) && (*sourcePtr != '-') && ((*sourcePtr < '0') || (*sourcePtr > '9')) && (*sourcePtr != '.'))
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
        if (((c < '0') || (c > '9')) && (c != '.') && (c != '-'))
        {
            break;
        }
        if ((c >= '0') && (c <= '9'))
        {
            mantissa = mantissa * 10.0f + (float)(c - '0');
            if (decimalPoint)
            {
                divisor *= 10.0f;
            }
        }
        else if (c == '.')
        {
            decimalPoint = true;
        }
        else if (c == '-')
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

    if ((*sourcePtr == 'E') || (*sourcePtr == 'e'))
    {
        const char *exponentPtr = sourcePtr + 1;
        while ((c = *exponentPtr) != 0)
        {
            if (((c < '0') || (c > '9')) && (c != '-'))
            {
                break;
            }
            if ((c >= '0') && (c <= '9'))
            {
                exponent = exponent * 10 + (c - '0');
            }
            else if (c == '-')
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
// 0x833EED60
unsigned int ConvertAToX(const char *sourcePtr)
{
    unsigned int value;
    EA_ASSERT_MSG(sourcePtr!=0, "rw::core::stdc::ConvertAToX, Error: NULL Pointer passed as the source parameter");
    char c;

    while ((*sourcePtr != 0) && (*sourcePtr != '-') && ((*sourcePtr < '0') || (*sourcePtr > '9')) &&
           ((*sourcePtr < 'A') || (*sourcePtr > 'F')) && ((*sourcePtr < 'a') || (*sourcePtr > 'f')))
    {
        ++sourcePtr;
    }

    value = 0;

    while ((c = *sourcePtr) != 0)
    {
        if (((c < '0') || (c > '9')) && ((c < 'A') || (c > 'F')) && ((c < 'a') || (c > 'f')))
        {
            break;
        }

        if ((c >= '0') && (c <= '9'))
        {
            value = value * 16 + (unsigned char)c - '0';
        }
        else if ((c >= 'A') && (c <= 'F'))
        {
            value = value * 16 + (unsigned char)c - ('A' - 10);
        }
        else if ((c >= 'a') && (c <= 'f'))
        {
            value = value * 16 + (unsigned char)c - ('a' - 10);
        }

        ++sourcePtr;
    }

    return value;
}





/**
  \brief Writes a number as text in base 2 to 10 ('-' only in base 10; other bases show the bits).
  \param source   The number.
  \param destPtr  Where to write (12 chars are enough for any int in base 10).
  \param base     The base (2 to 10).
  \return         destPtr.
*/
// 0x833EEEF0
char *ConvertIToA(int source, char *destPtr, int base)
{
    char *pDestVal;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::ConvertIToA, Error: NULL Pointer passed as the destination parameter");
    EA_ASSERT_MSG(((base>=2) && (base<=10)), "rw::core::stdc::ConvertIToA, Error: Base value has to be within 2 to 10");

    pDestVal = destPtr;

    if ((source < 0) && (base == 10))
    {
        // The most negative int has no positive counterpart.
        if (source == (int)0x80000000)
        {
            StringCopy(destPtr, "-2147483648");
            return destPtr;
        }

        source = -source;
        *destPtr++ = '-';
    }

    if (source == 0)
    {
        destPtr[0] = '0';
        destPtr[1] = 0;
        return pDestVal;
    }

    if (base == 10)
    {
        destPtr = IToARecurse(destPtr, source);
    }
    else
    {
        destPtr = IToARecurse(destPtr, (unsigned int)source, base);
    }

    *destPtr = 0;
    return pDestVal;
}








/**
  \brief Writes a 64-bit number as text in base 2 to 10 ('-' only in base 10; other bases show the bits).
  \param source   The number.
  \param destPtr  Where to write (21 chars are enough for any __int64 in base 10).
  \param base     The base (2 to 10).
  \return         destPtr.
*/
// 0x833EF048
char *ConvertI64ToA(__int64 source, char *destPtr, __int64 base)
{
    char *pDestVal;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::ConvertIToA, Error: NULL Pointer passed as the destination parameter");
    EA_ASSERT_MSG(((base>=2) && (base<=10)), "rw::core::stdc::ConvertIToA, Error: Base value has to be within 2 to 10");

    pDestVal = destPtr;

    if ((source < 0) && (base == 10))
    {
        // The most negative __int64 has no positive counterpart.
        if (source == (__int64)0x8000000000000000ULL)
        {
            StringCopy(destPtr, "-9223372036854775808");
            return destPtr;
        }

        source = -source;
        *destPtr++ = '-';
    }

    if (source == 0)
    {
        destPtr[0] = '0';
        destPtr[1] = 0;
        return pDestVal;
    }

    if (base == 10)
    {
        destPtr = I64ToARecurse(destPtr, source);
    }
    else
    {
        destPtr = I64ToARecurse(destPtr, (unsigned __int64)source, base);
    }

    *destPtr = 0;
    return pDestVal;
}






/**
  \brief Writes a number as hexadecimal text (no "0x" prefix).
  \param source   The number.
  \param destPtr  Where to write (9 chars are enough).
  \param format   Whether the digits A to F are written in capitals.
  \return         destPtr.
*/
// 0x833EF1A0
char *ConvertXToA(unsigned int source, char *destPtr, HexFormat format)
{
    char *end;
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::ConvertXToA, Error: NULL Pointer passed as the destination parameter");

    if (source == 0)
    {
        destPtr[0] = '0';
        destPtr[1] = 0;
        return destPtr;
    }

    if (format == HEX_CAPITALIZE)
    {
        end = XToARecurseCap(destPtr, source);
    }
    else
    {
        end = XToARecurseNoCap(destPtr, source);
    }

    *end = 0;
    return destPtr;
}

} // namespace stdc
} // namespace core
} // namespace rw
