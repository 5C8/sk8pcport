// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::stdc formatted output on 8-bit strings: Sprintf, Snprintf, Vsprintf and Vsnprintf,
/// with their helpers for the conversion flags, width and precision, the floating point
/// conversions (%f, %e, %E, %g, %G), the 64-bit integer conversions (I64 prefix) and the padded
/// output of the converted text.
///
/// The functions sit on the lines of the original source: the assertions pass __LINE__.

#include "eaassert/eaassert.h"
#include "rw/core/stdc/string.h"
#include "rw/core/stdc/wstring.h"

#include <stdarg.h>

namespace rw {
namespace core {
namespace stdc {

// The double tests below read the bits of the value: an exponent field whose top bits are all set
// (with the sign bit, as the masks are shifted by 53 and not 52) marks infinity or NaN; then
// 0xFFF0000000000000 and 0x7FF0000000000000 are minus and plus infinity.

/**
  \brief Splits a double into a value in [1, 10) and a power of ten.
  \param val         The value.
  \param floatValue  Receives the scaled value, with the sign of val (0 for 0, infinity and NaN).
  \param expon       Receives the power of ten: val = floatValue * 10^expon (999 for infinity,
                     NaN and values that scale down to 10^-312).
*/
// 0x833EF9A8
static void GetExpValue(double val, double &floatValue, int &expon)


{
    bool negative = false;
    expon = 0;

    if (val < 0.0)
    {
        negative = true;
        val = -val;
    }

    if (val == 0.0)
    {
        floatValue = 0.0;
        return;
    }

    double tmp = val;
    const unsigned __int64 bits = *reinterpret_cast<const unsigned __int64 *>(&tmp);
    if (((bits & ((unsigned __int64)0x7FF << 53)) == ((unsigned __int64)0x7FF << 53)) ||
        ((bits & ((unsigned __int64)0x3FF << 53)) == ((unsigned __int64)0x3FF << 53)))
    {
        floatValue = 0.0;
        expon = 999;
        return;
    }

    if (val >= 1.0)
    {
        // Scale down to [1, 10): ten powers of ten at a time, then one.
        while (val >= 1.0e10)
        {
            val *= 1.0e-10;
            expon += 10;
        }
        while (val >= 10.0)
        {
            val *= 0.1;
            expon++;
        }
    }
    else
    {
        // Scale up to [1, 10).
        while (val <= 1.0e-10)
        {
            val *= 1.0e10;
            expon -= 10;
        }
        while (val < 1.0)
        {
            val *= 10.0;
            expon--;
        }
    }

    if (expon == -312)
    {
        floatValue = 0.0;
        expon = 999;
        return;
    }

    if (negative)
    {
        floatValue = val * -1.0;
    }
    else
    {
        floatValue = val;
    }
}

/**
  \brief Writes the integer digits of val and precision decimals, most significant first,
         recursing once per digit (at most 45 levels deep).
  \param curBuffer  Where to write; advanced past the digits.
  \param val        The value scaled so that its last digit to write is its units digit.
  \param roundUp    1 when the digit after the last one written is 5 or more (carried upwards).
  \param precision  Number of digits still to come before the decimal point is written.
  \param iteration  Recursion depth counter.
  \return           curBuffer after the digits.
*/
// 0x833EFB20
static char *ConvertfToARecurse(char *&curBuffer, double val, int roundUp, int precision, int &iteration)








{
    __int64 digit;

    precision--;
    if (++iteration > 45)
    {
        return curBuffer;
    }

    if ((val > 9.223372036854775807e18) || (val < -9.223372036854775807e18))
    {
        // Out of the __int64 range: no digit.
        digit = 0;
    }
    else
    {
        __int64 intValue = (__int64)val;
        if (intValue < 0)
        {
            intValue = 0;
        }
        digit = intValue % 10;
    }

    if (roundUp != 0)
    {
        digit += roundUp;
        if (digit != 10)
        {
            roundUp = 0;
        }
        else
        {
            digit = 0;
        }
    }

    if ((val >= 10.0) || (precision >= 0))
    {
        ConvertfToARecurse(curBuffer, val * 0.1, roundUp, precision, iteration);
    }
    else if ((digit == 0) && (roundUp == 1))
    {
        // The carry runs out of the most significant digit.
        *curBuffer = '1';
        curBuffer++;
    }

    if (precision == 0)
    {
        *curBuffer = '.';
        curBuffer++;
    }

    *curBuffer = (char)(digit + '0');
    curBuffer++;
    return curBuffer;
}

/// A double and its bit pattern, for the NaN test of ConvertfToA.
union NanCompareDataType
{
    double f;
    unsigned __int64 i;
};

/** \brief Writes val in %f form with precision decimals ("#NAN" for NaN, "?.???" when it has too
           many digits); returns the position of the terminator written. */
// 0x833EFC90
static char *ConvertfToA(char *curBuffer, double val, int precision)


{
    NanCompareDataType tmp;
    tmp.f = val;
    const unsigned __int64 bits = tmp.i;
    if ((((bits & ((unsigned __int64)0x7FF << 53)) == ((unsigned __int64)0x7FF << 53)) ||
         ((bits & ((unsigned __int64)0x3FF << 53)) == ((unsigned __int64)0x3FF << 53))) &&
        (bits != ((unsigned __int64)0xFFF << 52)) && (bits != ((unsigned __int64)0x7FF << 52)))
    {
        *curBuffer++ = '#';
        *curBuffer++ = 'N';
        *curBuffer++ = 'A';
        *curBuffer++ = 'N';
        *curBuffer = 0;
        return curBuffer;
    }

    if (val < 0.0)
    {
        *curBuffer++ = '-';
        val = -val;
    }

    double scale = 1.0;
    for (int i = precision; i != 0; i--)
    {
        scale *= 10.0;
    }
    val = scale * val;

    // Round on the first digit not written.
    int roundUp = 0;
    tmp.i = (unsigned __int64)(val * 10.0);
    if ((int)(tmp.i % 10) >= 5)
    {
        roundUp = 1;
    }

    char *numberStart = curBuffer;
    int iter = 0;
    curBuffer = ConvertfToARecurse(curBuffer, val, roundUp, precision, iter);
    if (iter > 45)
    {
        // Too many digits: question marks instead.
        *numberStart = '?';
        if (precision > 0)
        {
            numberStart[1] = '.';
            for (int i = 0; i < precision; i++)
            {
                numberStart[i + 2] = '?';
            }
            numberStart[precision + 2] = 0;
        }
        else
        {
            numberStart[1] = 0;
        }
    }

    *curBuffer = 0;
    return curBuffer;
}

/**
  \brief Writes a double in %e form: d.ddde[-]x ("e??" as the exponent of infinity and NaN).
  \param curBuffer  Where to write.
  \param val        The value.
  \param precision  Number of decimals.
*/
// 0x833EFEA0
static void ConverteToA(char *curBuffer, double val, int precision)





{
    int expon;
    double newValue;

    GetExpValue(val, newValue, expon);
    curBuffer = ConvertfToA(curBuffer, newValue, precision);
    *curBuffer++ = 'e';
    if (expon == 999)
    {
        curBuffer[0] = '?';
        curBuffer[1] = '?';
        curBuffer[2] = 0;
    }
    else
    {
        ConvertIToA(expon, curBuffer, 10);
    }
}

/**
  \brief Writes a double in %E form: d.dddE[-]x.
  \param curBuffer  Where to write.
  \param val        The value.
  \param precision  Number of decimals.
*/
// 0x833EFFC0
static void ConvertEToA(char *curBuffer, double val, int precision)
{
    int expon;
    double newValue;

    GetExpValue(val, newValue, expon);
    curBuffer = ConvertfToA(curBuffer, newValue, precision);
    *curBuffer++ = 'E';
    if (expon == 999)
    {
        curBuffer[0] = '?';
        curBuffer[1] = '?';
        curBuffer[2] = 0;
    }
    else
    {
        ConvertIToA(expon, curBuffer, 10);
    }
}

/**
  \brief Removes the trailing zeros of a number's decimals, and the decimal point when no
         decimal is left (the name notwithstanding).
  \param endOfBuffer  The number's terminator.
  \return             The new terminator.
*/
// 0x833F00E0
static char *RemoveLeadingZeros(char *endOfBuffer)
{
    while (*(endOfBuffer - 1) == '0')
    {
        endOfBuffer--;
        *endOfBuffer = 0;
    }

    if (*(endOfBuffer - 1) == '.')
    {
        endOfBuffer--;
        *endOfBuffer = 0;
    }

    return endOfBuffer;
}

/**
  \brief Writes a double in %g/%G form: %f form when its exponent is in [-4, precision), else
         the mantissa (to precision decimals) and the exponent; trailing zeros removed.
  \param curBuffer    Where to write.
  \param val          The value.
  \param precision    Number of decimals.
  \param capitalizeE  Whether the exponent is written with E (%G) or e (%g).
*/
// 0x833F0120
static void ConvertgToA(char *curBuffer, double val, int precision, bool capitalizeE)
{
    int expon;
    double newValue;

    GetExpValue(val, newValue, expon);
    if ((expon < -4) || (expon >= precision))
    {
        curBuffer = ConvertfToA(curBuffer, newValue, precision);
        curBuffer = RemoveLeadingZeros(curBuffer);
        if (capitalizeE)
        {
            *curBuffer++ = 'E';
        }
        else
        {
            *curBuffer++ = 'e';
        }

        if (expon == 999)
        {
            *curBuffer++ = '?';
            *curBuffer++ = '?';
            *curBuffer = 0;
        }
        else
        {
            ConvertIToA(expon, curBuffer, 10);
        }
    }
    else
    {
        curBuffer = ConvertfToA(curBuffer, val, precision);
        RemoveLeadingZeros(curBuffer);
    }
}

/**
  \brief Reads the flag character of a conversion specification ('-', '0', ' ', '#' or '+').
  \param pCPtr        The character after the '%'.
  \param alignRight   Receives false for '-', else true.
  \param prefixZeros  Receives true for '0', else false.
  \return             The character after the flag (' ', '#' and '+' are skipped and ignored).
*/
// 0x833F02E0
static const char *VSNPrintFProcessFlags(const char *pCPtr, bool &alignRight, bool &prefixZeros)






{
    prefixZeros = false;
    alignRight = true;
    switch (*pCPtr)
    {
        case '-':
            alignRight = false;
            pCPtr++;
            break;
        case '0':
            prefixZeros = true;
            pCPtr++;
            break;
        case ' ':
        case '#':
        case '+':
            pCPtr++;
            break;
        default:
            break;
    }

    return pCPtr;
}

/** \brief Reads the width of a conversion specification into align (0 when there is none, -1
           for '*': from the argument list); returns the character after it. */
// 0x833F0378
static const char *VSNPrintFProcessAlignment(const char *pCPtr, int &align)


{
    align = 0;
    if (*pCPtr != '*')
    {
        while ((*pCPtr >= '0') && (*pCPtr <= '9'))
        {
            align *= 10;
            align += *pCPtr - '0';
            pCPtr++;
        }
    }
    else
    {
        align = -1;
        pCPtr++;
    }

    return pCPtr;
}

/**
  \brief Reads the precision of a conversion specification ('.' and digits).
  \param pCPtr      The character after the width.
  \param precision  Receives the precision: 6 when there is none, at most 10.
  \return           The character after the precision.
*/
// 0x833F03F0
static const char *VSNPrintFProcessPrecision(const char *pCPtr, int &precision)
{
    precision = 6;
    if (*pCPtr == '.')
    {
        pCPtr++;
        precision = 0;
        while ((*pCPtr >= '0') && (*pCPtr <= '9'))
        {
            precision *= 10;
            precision += *pCPtr - '0';
            pCPtr++;
        }

        if (precision > 10)
        {
            precision = 10;
        }
    }

    return pCPtr;
}

/** \brief Copies pReadPtr (wide when wString is set, characters truncated to 8 bits; NULL writes
           "(null)") to pWritePtr while bufferSize allows; strLen counts every character, also
           those cut off. Returns pWritePtr after the characters written. */
// 0x833F5310
static char *VSNPrintFOutputNNoAlign(char *pWritePtr, const char *pReadPtr, unsigned int &bufferSize, int &strLen, bool wString)


{
    if (wString)
    {
        char nullString8[] = "(null)";
        wchar_t buffer[7];
        const wchar_t *nullStringW = ConvertAToW(buffer, nullString8);
        if (pReadPtr == NULL)
        {
            pReadPtr = (const char *)nullStringW;
        }

        const wchar_t *wideRead = (const wchar_t *)pReadPtr;
        while (*wideRead != 0)
        {
            if (bufferSize > 0)
            {
                *pWritePtr++ = (char)*wideRead;
                bufferSize--;
            }
            wideRead++;
            strLen++;
        }
    }
    else
    {
        char nullString[] = "(null)";
        if (pReadPtr == NULL)
        {
            pReadPtr = nullString;
        }

        while (*pReadPtr != 0)
        {
            if (bufferSize > 0)
            {
                *pWritePtr++ = *pReadPtr;
                bufferSize--;
            }
            pReadPtr++;
            strLen++;
        }
    }

    return pWritePtr;
}

/**
  \brief Counts the characters of a wide string.
  \param pRead  The wide string.
  \return       Its length in characters.
*/
// 0x833F0480
static unsigned int WStringLength(const char *pRead)












{
    const wchar_t *wideRead = (const wchar_t *)pRead;
    unsigned int length = 0;

    while (*wideRead != 0)
    {
        wideRead++;
        length++;
    }
    return length;
}

/** \brief As VSNPrintFOutputNNoAlign, then pads with spaces on the right to align characters. */
// 0x833F5450
static char *VSNPrintFOutputNAlignLeft(char *pWritePtr, const char *pReadPtr, unsigned int &bufferSize, int &strLen, int align, bool wString)




{
    int length = 0;

    if (wString)
    {
        char nullString8[] = "(null)";
        wchar_t buffer[7];
        const wchar_t *nullStringW = ConvertAToW(buffer, nullString8);
        if (pReadPtr == NULL)
        {
            pReadPtr = (const char *)nullStringW;
        }

        length = (int)WStringLength(pReadPtr);
        const wchar_t *wideRead = (const wchar_t *)pReadPtr;
        while (*wideRead != 0)
        {
            if (bufferSize > 0)
            {
                *pWritePtr++ = (char)*wideRead;
                bufferSize--;
            }
            wideRead++;
            strLen++;
        }
    }
    else
    {
        char nullString[] = "(null)";
        if (pReadPtr == NULL)
        {
            pReadPtr = nullString;
        }

        while (*pReadPtr != 0)
        {
            if (bufferSize > 0)
            {
                *pWritePtr++ = *pReadPtr;
                bufferSize--;
            }
            pReadPtr++;
            length++;
            strLen++;
        }
    }

    for (int i = 0; i < align - length; i++)
    {
        if (bufferSize > 0)
        {
            *pWritePtr++ = ' ';
            bufferSize--;
        }
        strLen++;
    }

    return pWritePtr;
}

/** \brief Pads with zeros (prefixZeros) or spaces on the left to align characters, then copies
           as VSNPrintFOutputNNoAlign; only while bufferSize allows, strLen counts everything. */
// 0x833F5600
static char *VSNPrintFOutputNAlignRight(char *pWritePtr, const char *pReadPtr, unsigned int &bufferSize, int &strLen, int align, bool wString, bool prefixZeros)















{
    int length;

    if (wString)
    {
        char nullString8[] = "(null)";
        wchar_t buffer[7];
        const wchar_t *nullStringW = ConvertAToW(buffer, nullString8);
        if (pReadPtr == NULL)
        {
            pReadPtr = (const char *)nullStringW;
        }
        length = (int)WStringLength(pReadPtr);
    }
    else
    {
        char nullString[] = "(null)";
        if (pReadPtr == NULL)
        {
            pReadPtr = nullString;
        }
        length = (int)StringLength(pReadPtr);
    }

    for (int i = 0; i < align - length; i++)
    {
        if (bufferSize > 0)
        {
            bufferSize--;
            if (prefixZeros)
            {
                *pWritePtr++ = '0';
            }
            else
            {
                *pWritePtr++ = ' ';
            }
        }
        strLen++;
    }

    if (wString)
    {
        const wchar_t *wideRead = (const wchar_t *)pReadPtr;
        while (*wideRead != 0)
        {
            if (bufferSize > 0)
            {
                *pWritePtr++ = (char)*wideRead;
                bufferSize--;
            }
            wideRead++;
            strLen++;
        }
    }
    else
    {
        while (*pReadPtr != 0)
        {
            if (bufferSize > 0)
            {
                *pWritePtr++ = *pReadPtr;
                bufferSize--;
            }
            pReadPtr++;
            strLen++;
        }
    }

    return pWritePtr;
}

/** \brief Copies pReadPtr (wide when wString is set, characters truncated to 8 bits; NULL writes
           "(null)") to pWritePtr; returns pWritePtr after it. strLen counts the characters. */
// 0x833F57E8
static char *VSNPrintFOutputNoAlign(char *pWritePtr, const char *pReadPtr, int &strLen, bool wString)


















{
    if (wString)
    {
        char nullString8[] = "(null)";
        wchar_t buffer[7];
        const wchar_t *nullStringW = ConvertAToW(buffer, nullString8);
        if (pReadPtr == NULL)
        {
            pReadPtr = (const char *)nullStringW;
        }

        const wchar_t *wideRead = (const wchar_t *)pReadPtr;
        while (*wideRead != 0)
        {
            *pWritePtr = (char)*wideRead;
            wideRead++;
            pWritePtr++;
            strLen++;
        }
    }
    else
    {
        char nullString[] = "(null)";
        if (pReadPtr == NULL)
        {
            pReadPtr = nullString;
        }

        while (*pReadPtr != 0)
        {
            *pWritePtr = *pReadPtr;
            pReadPtr++;
            pWritePtr++;
            strLen++;
        }
    }

    return pWritePtr;
}

/** \brief As VSNPrintFOutputNoAlign, then pads with spaces on the right to align characters. */
// 0x833F58F0
static char *VSNPrintFOutputAlignLeft(char *pWritePtr, const char *pReadPtr, int &strLen, int align, bool wString)


{
    int length;

    if (wString)
    {
        char nullString8[] = "(null)";
        wchar_t buffer[7];
        const wchar_t *nullStringW = ConvertAToW(buffer, nullString8);
        if (pReadPtr == NULL)
        {
            pReadPtr = (const char *)nullStringW;
        }

        length = (int)WStringLength(pReadPtr);
        const wchar_t *wideRead = (const wchar_t *)pReadPtr;
        while (*wideRead != 0)
        {
            *pWritePtr = (char)*wideRead;
            wideRead++;
            pWritePtr++;
            strLen++;
        }
    }
    else
    {
        char nullString[] = "(null)";
        if (pReadPtr == NULL)
        {
            pReadPtr = nullString;
        }

        length = (int)StringLength(pReadPtr);
        while (*pReadPtr != 0)
        {
            *pWritePtr = *pReadPtr;
            pReadPtr++;
            pWritePtr++;
            strLen++;
        }
    }

    for (int i = 0; i < align - length; i++)
    {
        *pWritePtr = ' ';
        pWritePtr++;
        strLen++;
    }

    return pWritePtr;
}

/** \brief Pads with zeros (prefixZeros) or spaces on the left, then copies as VSNPrintFOutputNoAlign. */
// 0x833F5A58
static char *VSNPrintFOutputAlignRight(char *pWritePtr, const char *pReadPtr, int &strLen, int align, bool wString, bool prefixZeros)
{
    int length;

    if (wString)
    {
        char nullString8[] = "(null)";
        wchar_t buffer[7];
        const wchar_t *nullStringW = ConvertAToW(buffer, nullString8);
        if (pReadPtr == NULL)
        {
            pReadPtr = (const char *)nullStringW;
        }
        length = (int)WStringLength(pReadPtr);
    }
    else
    {
        char nullString[] = "(null)";
        if (pReadPtr == NULL)
        {
            pReadPtr = nullString;
        }
        length = (int)StringLength(pReadPtr);
    }

    for (int i = 0; i < align - length; i++)
    {
        if (prefixZeros)
        {
            *pWritePtr++ = '0';
        }
        else
        {
            *pWritePtr++ = ' ';
        }
        strLen++;
    }

    if (wString)
    {
        const wchar_t *wideRead = (const wchar_t *)pReadPtr;
        while (*wideRead != 0)
        {
            *pWritePtr = (char)*wideRead;
            wideRead++;
            pWritePtr++;
            strLen++;
        }
    }
    else
    {
        while (*pReadPtr != 0)
        {
            *pWritePtr = *pReadPtr;
            pReadPtr++;
            pWritePtr++;
            strLen++;
        }
    }

    return pWritePtr;
}

/// Writes the decimal digits of source, most significant first, and returns the position after
/// them (nothing for 0).
// 0x833F04B0
static char *UI64ToARecurse(char *destPtr, unsigned __int64 source)

{
    if (source > 0)
    {
        destPtr = UI64ToARecurse(destPtr, source / 10);
        *destPtr++ = (char)(source % 10 + '0');
    }
    return destPtr;
}
/// Writes an unsigned 64-bit number in decimal; returns destPtr.
// 0x833F0530
static char *ConvertUI64ToA(unsigned __int64 source, char *destPtr)
{
    if (source == 0)
    {
        destPtr[0] = '0';
        destPtr[1] = 0;
    }
    else
    {
        char *end = UI64ToARecurse(destPtr, source);
        *end = 0;
    }
    return destPtr;
}
/// Writes the hexadecimal digits of source with capital A to F, most significant first, and
/// returns the position after them (nothing for 0).
// 0x833F0598
static __forceinline char *X64ToARecurseCap(char *destPtr, unsigned __int64 source)






{
    if (source > 0)
    {
        destPtr = X64ToARecurseCap(destPtr, source >> 4);
        if ((source & 0xF) < 10)
        {
            *destPtr++ = (char)((source & 0xF) + '0');
        }
        else
        {
            *destPtr++ = (char)((source & 0xF) - 10 + 'A');
        }
    }
    return destPtr;
}
// 0x833F05F8
static __forceinline char *X64ToARecurseNoCap(char *destPtr, unsigned __int64 source)

{
    // As X64ToARecurseCap, with small a to f.
    if (source > 0)
    {
        destPtr = X64ToARecurseNoCap(destPtr, source >> 4);
        if ((source & 0xF) < 10)
        {
            *destPtr++ = (char)((source & 0xF) + '0');
        }
        else
        {
            *destPtr++ = (char)((source & 0xF) - 10 + 'a');
        }
    }
    return destPtr;
}
// 0x833F0658
static __forceinline char *ConvertX64ToA(unsigned __int64 source, char *destPtr, HexFormat format)

{
    // Writes an unsigned 64-bit number in hexadecimal (digits a to f in format's case); returns
    // destPtr.
    char *end;
    if (source == 0)
    {
        destPtr[0] = '0';
        destPtr[1] = 0;
    }
    else
    {
        if (format == HEX_CAPITALIZE)
        {
            end = X64ToARecurseCap(destPtr, source);
        }
        else
        {
            end = X64ToARecurseNoCap(destPtr, source);
        }
        *end = 0;
    }
    return destPtr;
}

/**
  \brief Formatted output to a string (see Vsprintf).
  \param destPtr    Where to write.
  \param formatPtr  The format.
  \return           Number of characters written, without the terminator.
*/
// 0x833F6E60
int Sprintf(char *destPtr, const char *formatPtr, ...)


















{
    va_list val;
    EA_ASSERT_MSG(formatPtr!=0, "rw::core::stdc::Sprintf, Error: NULL Pointer passed as the format parameter");
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::Sprintf, Error: NULL Pointer passed as the destination parameter");


    va_start(val, formatPtr);
    int retVal = Vsprintf(destPtr, formatPtr, val);
    va_end(val);
    return retVal;
}

/**
  \brief Formatted output to a buffer of a given size (see Vsnprintf).
  \param destPtr         Where to write.
  \param destBufferSize  Size of the buffer, terminator included.
  \param formatPtr       The format.
  \return                Number of characters written, or -1 when the output did not fit.
*/
// 0x833F6F40
int Snprintf(char *destPtr, unsigned int destBufferSize, const char *formatPtr, ...)
























{
    EA_ASSERT_MSG(formatPtr!=0, "rw::core::stdc::Snprintf, Error: NULL Pointer passed as the format parameter");
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::Snprintf, Error: NULL Pointer passed as the destination parameter");

    va_list val;
    va_start(val, formatPtr);
    int rval = Vsnprintf(destPtr, destBufferSize, formatPtr, val);
    va_end(val);
    return rval;
}

/**
  \brief Formatted output to a string. Conversions: %[flag][width][.precision][I64]type with flag
         '-', '0', ' ', '#' or '+' (the last three ignored), width digits or '*', precision up to
         10 (6 by default), and types d i u o x X p c s S f e E g G n %. An unknown type skips one
         argument and writes nothing.
  \param destPtr    Where to write.
  \param formatPtr  The format.
  \param argptr     The arguments.
  \return           Number of characters written, without the terminator.
*/
// 0x833F5BF0
int Vsprintf(char *destPtr, const char *formatPtr, va_list argptr)















{
    bool prefixZeros;
    EA_ASSERT_MSG(formatPtr!=NULL, "rw::core::stdc::Vsprintf, Error: NULL Pointer passed as the format parameter");
    EA_ASSERT_MSG(destPtr!=NULL, "rw::core::stdc::Vsprintf, Error: NULL Pointer passed as the destination parameter");
    int strLen;
    bool alignRight;
    strLen = 0;
    if (formatPtr != NULL)
    {
        while (*formatPtr != 0)
        {
            if (*formatPtr == '%')
            {
                int precision;
                int align;
                char curBuffer[128];

                formatPtr = VSNPrintFProcessAlignment(VSNPrintFProcessFlags(formatPtr + 1, alignRight, prefixZeros), align);
                if (align == -1)
                {
                    align = va_arg(argptr, int);
                }

                formatPtr = VSNPrintFProcessPrecision(formatPtr, precision);

                bool is64 = false;
                if (*formatPtr == 'I')
                {
                    formatPtr++;
                    if (*formatPtr == '6')
                    {
                        formatPtr++;
                        if (*formatPtr == '4')
                        {
                            formatPtr++;
                            is64 = true;
                        }
                    }
                }

                bool output = true;
                bool zeros = false;
                bool wString = false;
                const char *pReadPtr = NULL;

                switch (*formatPtr)
                {
                    case 'd':
                    case 'i':
                        if (!is64)
                        {
                            int value = va_arg(argptr, int);
                            // A zero-padded negative number gets its sign before the padding.
                            if (prefixZeros && alignRight && (align > 0) && (value < 0))
                            {
                                strLen++;
                                *destPtr++ = '-';
                                align--;
                                value = -value;
                            }
                            ConvertIToA(value, curBuffer, 10);
                        }
                        else
                        {
                            __int64 value = va_arg(argptr, __int64);
                            if (prefixZeros && alignRight && (align > 0) && (value < 0))
                            {
                                strLen++;
                                *destPtr++ = '-';
                                align--;
                                value = -value;
                            }
                            ConvertI64ToA(value, curBuffer, 10);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case 'u':
                        if (!is64)
                        {
                            ConvertI64ToA(va_arg(argptr, unsigned int), curBuffer, 10);
                        }
                        else
                        {
                            ConvertUI64ToA(va_arg(argptr, unsigned __int64), curBuffer);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case 'o':
                        ConvertIToA(va_arg(argptr, int), curBuffer, 8);
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case 'f':
                        ConvertfToA(curBuffer, va_arg(argptr, double), precision);
                        pReadPtr = curBuffer;
                        break;

                    case 'e':
                        ConverteToA(curBuffer, va_arg(argptr, double), precision);
                        pReadPtr = curBuffer;
                        break;

                    case 'E':
                        ConvertEToA(curBuffer, va_arg(argptr, double), precision);
                        pReadPtr = curBuffer;
                        break;

                    case 'g':
                        ConvertgToA(curBuffer, va_arg(argptr, double), precision, false);
                        pReadPtr = curBuffer;
                        break;

                    case 'G':
                        ConvertgToA(curBuffer, va_arg(argptr, double), precision, true);
                        pReadPtr = curBuffer;
                        break;

                    case 'c':
                        curBuffer[1] = 0;
                        curBuffer[0] = (char)va_arg(argptr, int);
                        pReadPtr = curBuffer;
                        break;

                    case 's':
                        zeros = prefixZeros;
                        pReadPtr = va_arg(argptr, const char *);
                        break;

                    case 'S':
                        zeros = prefixZeros;
                        wString = true;
                        pReadPtr = va_arg(argptr, const char *);
                        break;

                    case 'x':
                        if (!is64)
                        {
                            ConvertXToA(va_arg(argptr, unsigned int), curBuffer, HEX_NO_CAPITALIZE);
                        }
                        else
                        {
                            ConvertX64ToA(va_arg(argptr, unsigned __int64), curBuffer, HEX_NO_CAPITALIZE);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case 'X':
                        if (!is64)
                        {
                            ConvertXToA(va_arg(argptr, unsigned int), curBuffer, HEX_CAPITALIZE);
                        }
                        else
                        {
                            ConvertX64ToA(va_arg(argptr, unsigned __int64), curBuffer, HEX_CAPITALIZE);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case 'p':
                    {
                        // Eight hexadecimal digits: right-align the number and fill with zeros.
                        ConvertXToA(va_arg(argptr, unsigned int), curBuffer, HEX_CAPITALIZE);
                        int length = StringLength(curBuffer);
                        if (length < 8)
                        {
                            int shift = 8 - length;
                            for (int i = length; i >= 0; i--)
                            {
                                curBuffer[i + shift] = curBuffer[i];
                            }
                            for (int i = 0; i < shift; i++)
                            {
                                curBuffer[i] = '0';
                            }
                        }
                        pReadPtr = curBuffer;
                        break;
                    }

                    case 'n':
                        output = false;
                        *va_arg(argptr, int *) = strLen;
                        break;

                    case '%':
                        strLen++;
                        *destPtr++ = '%';
                        output = false;
                        break;

                    default:
                        // Unknown type: one argument is skipped, nothing is written.
                        output = false;
                        pReadPtr = va_arg(argptr, const char *);
                        break;
                }

                if (*formatPtr != 0)
                {
                    formatPtr++;
                }

                if (output)
                {
                    if (align == 0)
                    {
                        destPtr = VSNPrintFOutputNoAlign(destPtr, pReadPtr, strLen, wString);
                    }
                    else if (alignRight)
                    {
                        destPtr = VSNPrintFOutputAlignRight(destPtr, pReadPtr, strLen, align, wString, zeros);
                    }
                    else
                    {
                        destPtr = VSNPrintFOutputAlignLeft(destPtr, pReadPtr, strLen, align, wString);
                    }
                }
            }
            else
            {
                strLen++;
                *destPtr++ = *formatPtr++;
            }
        }
    }

    *destPtr = 0;
    return strLen;
}

/**
  \brief Formatted output to a buffer of a given size; as Vsprintf, except that a '*' width is
         not read from the arguments, and that output stops when the buffer is full.
  \param destPtr         Where to write.
  \param destBufferSize  Size of the buffer, terminator included.
  \param formatPtr       The format.
  \param argptr          The arguments.
  \return                Number of characters written, without the terminator, or -1 when the
                         buffer size is 0 or the output did not fit.
*/
// 0x833F63F0
int Vsnprintf(char *destPtr, unsigned int destBufferSize, const char *formatPtr, va_list argptr)



























{
    bool prefixZeros;

    EA_ASSERT_MSG(formatPtr!=0, "rw::core::stdc::Vsnprintf, Error: NULL Pointer passed as the format parameter");
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::Vsnprintf, Error: NULL Pointer passed as the destination parameter");
    int strLen;
    const int maxLength = destBufferSize;
    strLen = 0;

    if (destBufferSize == 0)
    {
        return -1;
    }
    if (formatPtr != NULL)
    {
        // Keep room for the terminator.
        destBufferSize--;
        while ((*formatPtr != 0) && (destBufferSize != 0))
        {
            if (*formatPtr == '%')
            {
                int precision;
                int align;
                bool alignRight;
                char curBuffer[128];

                formatPtr = VSNPrintFProcessPrecision(VSNPrintFProcessAlignment(VSNPrintFProcessFlags(formatPtr + 1, alignRight, prefixZeros), align), precision);

                bool is64 = false;
                if (*formatPtr == 'I')
                {
                    formatPtr++;
                    if (*formatPtr == '6')
                    {
                        formatPtr++;
                        if (*formatPtr == '4')
                        {
                            formatPtr++;
                            is64 = true;
                        }
                    }
                }

                bool output = true;
                bool wString = false;
                bool zeros = false;
                const char *pReadPtr = NULL;

                switch (*formatPtr)
                {
                    case 'd':
                    case 'i':
                        if (!is64)
                        {
                            int value = va_arg(argptr, int);
                            if (prefixZeros && alignRight && (align > 0) && (value < 0) && (destBufferSize > 0))
                            {
                                strLen++;
                                *destPtr++ = '-';
                                align--;
                                value = -value;
                                destBufferSize--;
                            }
                            ConvertIToA(value, curBuffer, 10);
                        }
                        else
                        {
                            __int64 value = va_arg(argptr, __int64);
                            if (prefixZeros && alignRight && (align > 0) && (value < 0) && (destBufferSize > 0))
                            {
                                strLen++;
                                *destPtr++ = '-';
                                align--;
                                value = -value;
                                destBufferSize--;
                            }
                            ConvertI64ToA(value, curBuffer, 10);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case 'u':
                        if (!is64)
                        {
                            ConvertI64ToA(va_arg(argptr, unsigned int), curBuffer, 10);
                        }
                        else
                        {
                            ConvertUI64ToA(va_arg(argptr, unsigned __int64), curBuffer);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case 'o':
                        ConvertIToA(va_arg(argptr, int), curBuffer, 8);
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case 'f':
                        ConvertfToA(curBuffer, va_arg(argptr, double), precision);
                        pReadPtr = curBuffer;
                        break;

                    case 'e':
                        ConverteToA(curBuffer, va_arg(argptr, double), precision);
                        pReadPtr = curBuffer;
                        break;

                    case 'E':
                        ConvertEToA(curBuffer, va_arg(argptr, double), precision);
                        pReadPtr = curBuffer;
                        break;

                    case 'g':
                        ConvertgToA(curBuffer, va_arg(argptr, double), precision, false);
                        pReadPtr = curBuffer;
                        break;

                    case 'G':
                        ConvertgToA(curBuffer, va_arg(argptr, double), precision, true);
                        pReadPtr = curBuffer;
                        break;

                    case 'c':
                        curBuffer[1] = 0;
                        curBuffer[0] = (char)va_arg(argptr, int);
                        pReadPtr = curBuffer;
                        break;

                    case 's':
                        zeros = prefixZeros;
                        pReadPtr = va_arg(argptr, const char *);
                        break;

                    case 'S':
                        wString = true;
                        zeros = prefixZeros;
                        pReadPtr = va_arg(argptr, const char *);
                        break;

                    case 'x':
                        if (!is64)
                        {
                            ConvertXToA(va_arg(argptr, unsigned int), curBuffer, HEX_NO_CAPITALIZE);
                        }
                        else
                        {
                            ConvertX64ToA(va_arg(argptr, unsigned __int64), curBuffer, HEX_NO_CAPITALIZE);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case 'X':
                        if (!is64)
                        {
                            ConvertXToA(va_arg(argptr, unsigned int), curBuffer, HEX_CAPITALIZE);
                        }
                        else
                        {
                            ConvertX64ToA(va_arg(argptr, unsigned __int64), curBuffer, HEX_CAPITALIZE);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case 'p':
                    {
                        ConvertXToA(va_arg(argptr, unsigned int), curBuffer, HEX_CAPITALIZE);
                        int length = StringLength(curBuffer);
                        if (length < 8)
                        {
                            int shift = 8 - length;
                            for (int i = length; i >= 0; i--)
                            {
                                curBuffer[i + shift] = curBuffer[i];
                            }
                            for (int i = 0; i < shift; i++)
                            {
                                curBuffer[i] = '0';
                            }
                        }
                        pReadPtr = curBuffer;
                        break;
                    }

                    case 'n':
                        output = false;
                        *va_arg(argptr, int *) = strLen;
                        break;

                    case '%':
                        strLen++;
                        *destPtr++ = '%';
                        destBufferSize--;
                        output = false;
                        break;

                    default:
                        output = false;
                        pReadPtr = va_arg(argptr, const char *);
                        break;
                }

                if (*formatPtr != 0)
                {
                    formatPtr++;
                }

                if (output)
                {
                    if (align == 0)
                    {
                        destPtr = VSNPrintFOutputNNoAlign(destPtr, pReadPtr, destBufferSize, strLen, wString);
                    }
                    else if (alignRight)
                    {
                        destPtr = VSNPrintFOutputNAlignRight(destPtr, pReadPtr, destBufferSize, strLen, align, wString, zeros);
                    }
                    else
                    {
                        destPtr = VSNPrintFOutputNAlignLeft(destPtr, pReadPtr, destBufferSize, strLen, align, wString);
                    }

                    // strLen counts what did not fit too.
                    if (maxLength < strLen)
                    {
                        strLen = -1;
                        break;
                    }
                }
            }
            else
            {
                strLen++;
                *destPtr++ = *formatPtr++;
                destBufferSize--;
            }
        }
    }















    EA_ASSERT_MSG((destBufferSize & 0x80000000) == 0, "Internal library error: buffer overrun in destination buffer.  Contact Ignition Support");
    *destPtr = 0;

    if ((*formatPtr != 0) || (destBufferSize == 0))
    {
        strLen = -1;
    }
    return strLen;
}

} // namespace stdc
} // namespace core
} // namespace rw
