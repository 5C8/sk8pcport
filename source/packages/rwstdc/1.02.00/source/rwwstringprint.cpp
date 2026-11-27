// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::core::stdc formatted output on wide (wchar_t) strings: Wsprintf, Wsnprintf, Wvsprintf and
/// Wvsnprintf (%S takes an 8-bit string),
/// with their helpers for the conversion flags, width and precision, the floating point
/// conversions (%f, %e, %E, %g, %G), the 64-bit integer conversions (I64 prefix) and the padded
/// output of the converted text.
///
/// The functions sit on the lines of the original source: the assertions pass __LINE__.

#include "eaassert/eaassert.h"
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
// 0x833F2A48
static void WGetExpValue(double val, double &floatValue, int &expon)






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
// 0x833F2BC0
static wchar_t *ConvertfToARecurse(wchar_t *&curBuffer, double val, int roundUp, int precision, int &iteration)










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
        *curBuffer = L'1';
        curBuffer++;
    }

    if (precision == 0)
    {
        *curBuffer = L'.';
        curBuffer++;
    }

    *curBuffer = (wchar_t)(digit + L'0');
    curBuffer++;
    return curBuffer;
}

/// A double and its bit pattern, for the NaN test of ConvertfToA.
union NanCompareDataTypeW
{
    double f;
    unsigned __int64 i;
};

/** \brief Writes val in %f form with precision decimals ("#NAN" for NaN, "?.???" when it has too
           many digits); returns the position of the terminator written. */
// 0x833F2D30
static wchar_t *ConvertfToA(wchar_t *curBuffer, double val, int precision)


{
    NanCompareDataTypeW tmp;
    tmp.f = val;
    const unsigned __int64 bits = tmp.i;
    if ((((bits & ((unsigned __int64)0x7FF << 53)) == ((unsigned __int64)0x7FF << 53)) ||
         ((bits & ((unsigned __int64)0x3FF << 53)) == ((unsigned __int64)0x3FF << 53))) &&
        (bits != ((unsigned __int64)0xFFF << 52)) && (bits != ((unsigned __int64)0x7FF << 52)))
    {
        *curBuffer++ = L'#';
        *curBuffer++ = L'N';
        *curBuffer++ = L'A';
        *curBuffer++ = L'N';
        *curBuffer = 0;
        return curBuffer;
    }

    if (val < 0.0)
    {
        *curBuffer++ = L'-';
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

    wchar_t *numberStart = curBuffer;
    int iter = 0;
    curBuffer = ConvertfToARecurse(curBuffer, val, roundUp, precision, iter);
    if (iter > 20)
    {
        // More than 20 digits (the 8-bit version allows 45): question marks instead.
        *numberStart = L'?';
        if (precision > 0)
        {
            numberStart[1] = L'.';
            for (int i = 0; i < precision; i++)
            {
                numberStart[i + 2] = L'?';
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
// 0x833F2F48
static void ConverteToA(wchar_t *curBuffer, double val, int precision)






{
    int expon;
    double newValue;

    WGetExpValue(val, newValue, expon);
    curBuffer = ConvertfToA(curBuffer, newValue, precision);
    *curBuffer++ = L'e';
    if (expon == 999)
    {
        curBuffer[0] = L'?';
        curBuffer[1] = L'?';
        curBuffer[2] = 0;
    }
    else
    {
        ConvertIToW(expon, curBuffer, 10);
    }
}

/**
  \brief Writes a double in %E form: d.dddE[-]x.
  \param curBuffer  Where to write.
  \param val        The value.
  \param precision  Number of decimals.
*/
// 0x833F3068
static void ConvertEToA(wchar_t *curBuffer, double val, int precision)

{
    int expon;
    double newValue;

    WGetExpValue(val, newValue, expon);
    curBuffer = ConvertfToA(curBuffer, newValue, precision);
    *curBuffer++ = L'E';
    if (expon == 999)
    {
        curBuffer[0] = L'?';
        curBuffer[1] = L'?';
        curBuffer[2] = 0;
    }
    else
    {
        ConvertIToW(expon, curBuffer, 10);
    }
}

/**
  \brief Removes the trailing zeros of a number's decimals, and the decimal point when no
         decimal is left (the name notwithstanding).
  \param endOfBuffer  The number's terminator.
  \return             The new terminator.
*/
// 0x833F3188
static wchar_t *RemoveLeadingZeros(wchar_t *endOfBuffer)
{
    while (*(endOfBuffer - 1) == L'0')
    {
        endOfBuffer--;
        *endOfBuffer = 0;
    }

    if (*(endOfBuffer - 1) == L'.')
    {
        endOfBuffer--;
        *endOfBuffer = 0;
    }

    return endOfBuffer;
}

/**
  \brief Writes a double in %g/%G form (%f form for exponents in [-4, precision)), trailing zeros cut.
  \param curBuffer    Where to write.
  \param val          The value.
  \param precision    Number of decimals.
  \param capitalizeE  Whether the exponent is written with E (%G) or e (%g).
*/
// 0x833F31C8
static void ConvertgToA(wchar_t *curBuffer, double val, int precision, bool capitalizeE)
{
    int expon;
    double newValue;

    WGetExpValue(val, newValue, expon);
    if ((expon < -4) || (expon >= precision))
    {
        curBuffer = ConvertfToA(curBuffer, newValue, precision);
        curBuffer = RemoveLeadingZeros(curBuffer);
        if (capitalizeE)
        {
            *curBuffer++ = L'E';
        }
        else
        {
            *curBuffer++ = L'e';
        }

        if (expon == 999)
        {
            *curBuffer++ = L'?';
            *curBuffer++ = L'?';
            *curBuffer = 0;
        }
        else
        {
            ConvertIToW(expon, curBuffer, 10);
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
// 0x833F3388
static const wchar_t *VSNPrintFProcessFlags(const wchar_t *pCPtr, bool &alignRight, bool &prefixZeros)





{
    alignRight = true;
    prefixZeros = false;
    switch (*pCPtr)
    {
        case L'-':
            alignRight = false;
            pCPtr++;
            break;
        case L'0':
            prefixZeros = true;
            pCPtr++;
            break;
        case L' ':
        case L'#':
        case L'+':
            pCPtr++;
            break;
        default:
            break;
    }

    return pCPtr;
}

/** \brief Reads the width of a conversion specification into align (0 when there is none, -1
           for '*': from the argument list); returns the character after it. */
// 0x833F3420
static const wchar_t *VSNPrintFProcessAlignment(const wchar_t *pCPtr, int &align)


{
    align = 0;
    if (*pCPtr != L'*')
    {
        while ((*pCPtr >= L'0') && (*pCPtr <= L'9'))
        {
            align *= 10;
            align += *pCPtr - L'0';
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
  \brief Reads the precision of a conversion specification ('.' and digits) after the width pCPtr.
  \param precision  Receives the precision: 6 when there is none, at most 10.
  \return           The character after the precision.
*/
// 0x833F3490
static const wchar_t *VSNPrintFProcessPrecision(const wchar_t *pCPtr, int &precision)
{
    precision = 6;
    if (*pCPtr == L'.')
    {
        pCPtr++;
        precision = 0;
        while ((*pCPtr >= L'0') && (*pCPtr <= L'9'))
        {
            precision *= 10;
            precision += *pCPtr - L'0';
            pCPtr++;
        }

        if (precision > 10)
        {
            precision = 10;
        }
    }

    return pCPtr;
}

/**
  \brief Counts the characters of an 8-bit string (the %S argument of the wide functions).
  \param pRead  The 8-bit string.
  \return       Its length in characters.
*/
// 0x833F3510
static unsigned int LStringLength(const wchar_t *pRead)
{
    const char *narrowRead = (const char *)pRead; // char here, unsigned char in the callers' loops (as the binary)
    unsigned int length = 0;

    while (narrowRead[length] != 0)
    {
        length++;
    }
    return length;
}

/** \brief Copies pReadPtr (an 8-bit string when lstring is set, characters taken as unsigned;
           NULL writes "(null)") to pWritePtr while bufferSize allows; strLen counts every
           character, also those cut off. Returns pWritePtr after the characters written. */
// 0x833F3538
static wchar_t *VSNPrintFOutputNNoAlign(wchar_t *pWritePtr, const wchar_t *pReadPtr, unsigned int &bufferSize, int &strLen, bool lstring)



{
    if (lstring)
    {
        char nullString8[] = "(null)";
        if (pReadPtr == NULL)
        {
            pReadPtr = (const wchar_t *)nullString8;
        }

        const unsigned char *narrowRead = (const unsigned char *)pReadPtr;
        while (*narrowRead != 0)
        {
            if (bufferSize > 0)
            {
                *pWritePtr++ = *narrowRead;
                bufferSize--;
            }
            narrowRead++;
            strLen++;
        }
    }
    else
    {
        char nullString8[] = "(null)";
        wchar_t buffer[7];
        const wchar_t *nullString = ConvertAToW(buffer, nullString8);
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

/** \brief As VSNPrintFOutputNNoAlign, then pads with spaces on the right to align characters. */
// 0x833F3678
static wchar_t *VSNPrintFOutputNAlignLeft(wchar_t *pWritePtr, const wchar_t *pReadPtr, unsigned int &bufferSize, int &strLen, int align, bool lstring)















{
    int length = 0;

    if (lstring)
    {
        char nullString8[] = "(null)";
        if (pReadPtr == NULL)
        {
            pReadPtr = (const wchar_t *)nullString8;
        }

        length = (int)LStringLength(pReadPtr);
        const unsigned char *narrowRead = (const unsigned char *)pReadPtr;
        while (*narrowRead != 0)
        {
            if (bufferSize > 0)
            {
                *pWritePtr++ = *narrowRead;
                bufferSize--;
            }
            narrowRead++;
            strLen++;
        }
    }
    else
    {
        char nullString8[] = "(null)";
        wchar_t buffer[7];
        const wchar_t *nullString = ConvertAToW(buffer, nullString8);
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
            *pWritePtr++ = L' ';
            bufferSize--;
        }
        strLen++;
    }

    return pWritePtr;
}

/** \brief Pads with zeros (prefixZeros) or spaces on the left to align characters, then copies
           as VSNPrintFOutputNNoAlign; only while bufferSize allows, strLen counts everything. */
// 0x833F3828
static wchar_t *VSNPrintFOutputNAlignRight(wchar_t *pWritePtr, const wchar_t *pReadPtr, unsigned int &bufferSize, int &strLen, int align, bool lstring, bool prefixZeros)














{
    int length;

    if (lstring)
    {
        char nullString8[] = "(null)";
        if (pReadPtr == NULL)
        {
            pReadPtr = (const wchar_t *)nullString8;
        }
        length = (int)LStringLength(pReadPtr);
    }
    else
    {
        char nullString8[] = "(null)";
        wchar_t buffer[7];
        const wchar_t *nullString = ConvertAToW(buffer, nullString8);
        if (pReadPtr == NULL)
        {
            pReadPtr = nullString;
        }
        length = (int)WStringLength(pReadPtr);
    }

    for (int i = 0; i < align - length; i++)
    {
        if (bufferSize > 0)
        {
            bufferSize--;
            if (prefixZeros)
            {
                *pWritePtr++ = L'0';
            }
            else
            {
                *pWritePtr++ = L' ';
            }
        }
        strLen++;
    }

    if (lstring)
    {
        const unsigned char *narrowRead = (const unsigned char *)pReadPtr;
        while (*narrowRead != 0)
        {
            if (bufferSize > 0)
            {
                *pWritePtr++ = *narrowRead;
                bufferSize--;
            }
            narrowRead++;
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

/** \brief Copies pReadPtr (an 8-bit string when lstring is set, characters taken as unsigned;
           NULL writes "(null)") to pWritePtr; returns pWritePtr after it. strLen counts the
           characters. */
// 0x833F3A08
static wchar_t *VSNPrintFOutputNoAlign(wchar_t *pWritePtr, const wchar_t *pReadPtr, int &strLen, bool lstring)
















{
    if (lstring)
    {
        char nullString8[] = "(null)";
        if (pReadPtr == NULL)
        {
            pReadPtr = (const wchar_t *)nullString8;
        }

        const unsigned char *narrowRead = (const unsigned char *)pReadPtr;
        while (*narrowRead != 0)
        {
            *pWritePtr = *narrowRead;
            narrowRead++;
            pWritePtr++;
            strLen++;
        }
    }
    else
    {
        char nullString8[] = "(null)";
        wchar_t buffer[7];
        const wchar_t *nullString = ConvertAToW(buffer, nullString8);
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
// 0x833F3B18
static wchar_t *VSNPrintFOutputAlignLeft(wchar_t *pWritePtr, const wchar_t *pReadPtr, int &strLen, int align, bool lstring)



{
    int length;

    if (lstring)
    {
        char nullString8[] = "(null)";
        if (pReadPtr == NULL)
        {
            pReadPtr = (const wchar_t *)nullString8;
        }

        length = (int)LStringLength(pReadPtr);
        const unsigned char *narrowRead = (const unsigned char *)pReadPtr;
        while (*narrowRead != 0)
        {
            *pWritePtr = *narrowRead;
            narrowRead++;
            pWritePtr++;
            strLen++;
        }
    }
    else
    {
        char nullString8[] = "(null)";
        wchar_t buffer[7];
        const wchar_t *nullString = ConvertAToW(buffer, nullString8);
        if (pReadPtr == NULL)
        {
            pReadPtr = nullString;
        }

        length = (int)WStringLength(pReadPtr);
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
        *pWritePtr = L' ';
        pWritePtr++;
        strLen++;
    }

    return pWritePtr;
}

/** \brief Pads with zeros (prefixZeros) or spaces on the left, then copies as VSNPrintFOutputNoAlign. */
// 0x833F3C78
static wchar_t *VSNPrintFOutputAlignRight(wchar_t *pWritePtr, const wchar_t *pReadPtr, int &strLen, int align, bool lstring, bool prefixZeros)

{
    int length;

    if (lstring)
    {
        char nullString8[] = "(null)";
        if (pReadPtr == NULL)
        {
            pReadPtr = (const wchar_t *)nullString8;
        }
        length = (int)LStringLength(pReadPtr);
    }
    else
    {
        char nullString8[] = "(null)";
        wchar_t buffer[7];
        const wchar_t *nullString = ConvertAToW(buffer, nullString8);
        if (pReadPtr == NULL)
        {
            pReadPtr = nullString;
        }
        length = (int)WStringLength(pReadPtr);
    }

    for (int i = 0; i < align - length; i++)
    {
        if (prefixZeros)
        {
            *pWritePtr++ = L'0';
        }
        else
        {
            *pWritePtr++ = L' ';
        }
        strLen++;
    }

    if (lstring)
    {
        const unsigned char *narrowRead = (const unsigned char *)pReadPtr;
        while (*narrowRead != 0)
        {
            *pWritePtr = *narrowRead;
            narrowRead++;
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
// 0x833F3E10
static wchar_t *UI64ToWRecurse(wchar_t *destPtr, unsigned __int64 source)



{
    if (source > 0)
    {
        destPtr = UI64ToWRecurse(destPtr, source / 10);
        *destPtr++ = (wchar_t)(source % 10 + L'0');
    }
    return destPtr;
}
/// Writes an unsigned 64-bit number in decimal; returns destPtr.
// 0x833F3E90
static wchar_t *ConvertUI64ToW(unsigned __int64 source, wchar_t *destPtr)
{
    if (source == 0)
    {
        destPtr[0] = L'0';
        destPtr[1] = 0;
    }
    else
    {
        wchar_t *end = UI64ToWRecurse(destPtr, source);
        *end = 0;
    }
    return destPtr;
}
/// Writes the hexadecimal digits of source with capital A to F, most significant first, and
/// returns the position after them (nothing for 0).
// 0x833F3EF8
static __forceinline wchar_t *X64ToWRecurseCap(wchar_t *destPtr, unsigned __int64 source)






{
    if (source > 0)
    {
        destPtr = X64ToWRecurseCap(destPtr, source >> 4);
        if ((source & 0xF) < 10)
        {
            *destPtr++ = (wchar_t)((source & 0xF) + L'0');
        }
        else
        {
            *destPtr++ = (wchar_t)((source & 0xF) - 10 + L'A');
        }
    }
    return destPtr;
}
// 0x833F3F58
static __forceinline wchar_t *X64ToWRecurseNoCap(wchar_t *destPtr, unsigned __int64 source)

{
    // As X64ToWRecurseCap, with small a to f.
    if (source > 0)
    {
        destPtr = X64ToWRecurseNoCap(destPtr, source >> 4);
        if ((source & 0xF) < 10)
        {
            *destPtr++ = (wchar_t)((source & 0xF) + L'0');
        }
        else
        {
            *destPtr++ = (wchar_t)((source & 0xF) - 10 + L'a');
        }
    }
    return destPtr;
}
// 0x833F3FB8
static __forceinline wchar_t *ConvertX64ToW(unsigned __int64 source, wchar_t *destPtr, HexFormat16 format)

{
    // Writes an unsigned 64-bit number in hexadecimal (digits a to f in format's case); returns
    // destPtr.
    wchar_t *end;
    if (source == 0)
    {
        destPtr[0] = L'0';
        destPtr[1] = 0;
    }
    else
    {
        if (format == HEX16_CAPITALIZE)
        {
            end = X64ToWRecurseCap(destPtr, source);
        }
        else
        {
            end = X64ToWRecurseNoCap(destPtr, source);
        }
        *end = 0;
    }
    return destPtr;
}

/**
  \brief Formatted output to a string (see Wvsprintf).
  \param destPtr    Where to write.
  \param formatPtr  The format.
  \return           Number of characters written, without the terminator.
*/
// 0x833F6C98
int Wsprintf(wchar_t *destPtr, const wchar_t *formatPtr, ...)

















{
    va_list val;
    EA_ASSERT_MSG(formatPtr!=0, "rw::core::stdc::Wsprintf, Error: NULL Pointer passed as the format parameter");
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::Wsprintf, Error: NULL Pointer passed as the destination parameter");


    va_start(val, formatPtr);
    int result = Wvsprintf(destPtr, formatPtr, val);
    va_end(val);
    return result;
}

/**
  \brief Formatted output to a buffer of a given size (see Wvsnprintf).
  \param destPtr         Where to write.
  \param destBufferSize  Size of the buffer, terminator included.
  \param formatPtr       The format.
  \return                Number of characters written, or -1 when the output did not fit.
*/
// 0x833F6D78
int Wsnprintf(wchar_t *destPtr, unsigned int destBufferSize, const wchar_t *formatPtr, ...)
























{
    va_list val;
    EA_ASSERT_MSG(formatPtr!=0, "rw::core::stdc::Wsnprintf, Error: NULL Pointer passed as the format parameter");
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::Wsnprintf, Error: NULL Pointer passed as the destination parameter");


    va_start(val, formatPtr);
    int result = Wvsnprintf(destPtr, destBufferSize, formatPtr, val);
    va_end(val);
    return result;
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
// 0x833F4078
int Wvsprintf(wchar_t *destPtr, const wchar_t *formatPtr, va_list argptr)



















{
    bool prefixZeros;

    EA_ASSERT_MSG(formatPtr!=NULL, "rw::core::stdc::Wvsprintf, Error: NULL Pointer passed as the format parameter");
    EA_ASSERT_MSG(destPtr!=NULL, "rw::core::stdc::Wvsprintf, Error: NULL Pointer passed as the destination parameter");
    int strLen;
    bool alignRight;
    strLen = 0;
    if (formatPtr != NULL)
    {
        while (*formatPtr != 0)
        {
            if (*formatPtr == L'%')
            {
                int precision;
                int align;
                wchar_t curBuffer[128];

                formatPtr = VSNPrintFProcessAlignment(VSNPrintFProcessFlags(formatPtr + 1, alignRight, prefixZeros), align);
                if (align == -1)
                {
                    align = va_arg(argptr, int);
                }

                formatPtr = VSNPrintFProcessPrecision(formatPtr, precision);

                bool is64 = false;
                if (*formatPtr == L'I')
                {
                    formatPtr++;
                    if (*formatPtr == L'6')
                    {
                        formatPtr++;
                        if (*formatPtr == L'4')
                        {
                            formatPtr++;
                            is64 = true;
                        }
                    }
                }

                bool lstring = false;
                bool output = true;
                bool zeros = false;
                const wchar_t *pReadPtr = NULL;

                switch (*formatPtr)
                {
                    case L'd':
                    case L'i':
                        if (!is64)
                        {
                            int value = va_arg(argptr, int);
                            // A zero-padded negative number gets its sign before the padding.
                            if (prefixZeros && alignRight && (align > 0) && (value < 0))
                            {
                                strLen++;
                                *destPtr++ = L'-';
                                align--;
                                value = -value;
                            }
                            ConvertIToW(value, curBuffer, 10);
                        }
                        else
                        {
                            __int64 value = va_arg(argptr, __int64);
                            if (prefixZeros && alignRight && (align > 0) && (value < 0))
                            {
                                strLen++;
                                *destPtr++ = L'-';
                                align--;
                                value = -value;
                            }
                            ConvertI64ToW(value, curBuffer, 10);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case L'u':
                        if (!is64)
                        {
                            ConvertI64ToW(va_arg(argptr, unsigned int), curBuffer, 10);
                        }
                        else
                        {
                            ConvertUI64ToW(va_arg(argptr, unsigned __int64), curBuffer);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case L'o':
                        ConvertIToW(va_arg(argptr, int), curBuffer, 8);
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case L'f':
                        ConvertfToA(curBuffer, va_arg(argptr, double), precision);
                        pReadPtr = curBuffer;
                        break;

                    case L'e':
                        ConverteToA(curBuffer, va_arg(argptr, double), precision);
                        pReadPtr = curBuffer;
                        break;

                    case L'E':
                        ConvertEToA(curBuffer, va_arg(argptr, double), precision);
                        pReadPtr = curBuffer;
                        break;

                    case L'g':
                        ConvertgToA(curBuffer, va_arg(argptr, double), precision, false);
                        pReadPtr = curBuffer;
                        break;

                    case L'G':
                        ConvertgToA(curBuffer, va_arg(argptr, double), precision, true);
                        pReadPtr = curBuffer;
                        break;

                    case L'c':
                        curBuffer[1] = 0;
                        curBuffer[0] = (wchar_t)va_arg(argptr, int);
                        pReadPtr = curBuffer;
                        break;

                    case L's':
                        zeros = prefixZeros;
                        pReadPtr = va_arg(argptr, const wchar_t *);
                        break;

                    case L'S':
                        lstring = true;
                        zeros = prefixZeros;
                        pReadPtr = va_arg(argptr, const wchar_t *);
                        break;

                    case L'x':
                        if (!is64)
                        {
                            ConvertXToW(va_arg(argptr, unsigned int), curBuffer, HEX16_NO_CAPITALIZE);
                        }
                        else
                        {
                            ConvertX64ToW(va_arg(argptr, unsigned __int64), curBuffer, HEX16_NO_CAPITALIZE);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case L'X':
                        if (!is64)
                        {
                            ConvertXToW(va_arg(argptr, unsigned int), curBuffer, HEX16_CAPITALIZE);
                        }
                        else
                        {
                            ConvertX64ToW(va_arg(argptr, unsigned __int64), curBuffer, HEX16_CAPITALIZE);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case L'p':
                    {
                        // Eight hexadecimal digits: right-align the number and fill with zeros.
                        ConvertXToW(va_arg(argptr, unsigned int), curBuffer, HEX16_CAPITALIZE);
                        int length = WStringLength(curBuffer);
                        if (length < 8)
                        {
                            int shift = 8 - length;
                            for (int i = length; i >= 0; i--)
                            {
                                curBuffer[i + shift] = curBuffer[i];
                            }
                            for (int i = 0; i < shift; i++)
                            {
                                curBuffer[i] = L'0';
                            }
                        }
                        pReadPtr = curBuffer;
                        break;
                    }

                    case L'n':
                        output = false;
                        *va_arg(argptr, int *) = strLen;
                        break;

                    case L'%':
                        strLen++;
                        *destPtr++ = L'%';
                        output = false;
                        break;

                    default:
                        // Unknown type: one argument is skipped, nothing is written.
                        output = false;
                        pReadPtr = va_arg(argptr, const wchar_t *);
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
                        destPtr = VSNPrintFOutputNoAlign(destPtr, pReadPtr, strLen, lstring);
                    }
                    else if (alignRight)
                    {
                        destPtr = VSNPrintFOutputAlignRight(destPtr, pReadPtr, strLen, align, lstring, zeros);
                    }
                    else
                    {
                        destPtr = VSNPrintFOutputAlignLeft(destPtr, pReadPtr, strLen, align, lstring);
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
  \brief Formatted output to a buffer of a given size; as Wvsprintf, except that a '*' width is
         not read from the arguments, and that output stops when the buffer is full.
  \param destPtr         Where to write.
  \param destBufferSize  Size of the buffer, terminator included.
  \param formatPtr       The format.
  \param argptr          The arguments.
  \return                Number of characters written, without the terminator, or -1 when the
                         buffer size is 0 or the output did not fit.
*/
// 0x833F4888
int Wvsnprintf(wchar_t *destPtr, unsigned int destBufferSize, const wchar_t *formatPtr, va_list argptr)



































{
    bool prefixZeros;
    EA_ASSERT_MSG(formatPtr!=0, "rw::core::stdc::Wvsnprintf, Error: NULL Pointer passed as the format parameter");
    EA_ASSERT_MSG(destPtr!=0, "rw::core::stdc::Wvsnprintf, Error: NULL Pointer passed as the destination parameter");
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
            if (*formatPtr == L'%')
            {
                int precision;
                int align;
                bool alignRight;
                wchar_t curBuffer[128];

                formatPtr = VSNPrintFProcessPrecision(VSNPrintFProcessAlignment(VSNPrintFProcessFlags(formatPtr + 1, alignRight, prefixZeros), align), precision);

                bool is64 = false;
                if (*formatPtr == L'I')
                {
                    formatPtr++;
                    if (*formatPtr == L'6')
                    {
                        formatPtr++;
                        if (*formatPtr == L'4')
                        {
                            formatPtr++;
                            is64 = true;
                        }
                    }
                }

                bool lstring = false;
                bool output = true;
                bool zeros = false;
                const wchar_t *pReadPtr = NULL;

                switch (*formatPtr)
                {
                    case L'd':
                    case L'i':
                        if (!is64)
                        {
                            int value = va_arg(argptr, int);
                            if (prefixZeros && alignRight && (align > 0) && (value < 0) && (destBufferSize > 0))
                            {
                                strLen++;
                                *destPtr++ = L'-';
                                align--;
                                value = -value;
                                destBufferSize--;
                            }
                            ConvertIToW(value, curBuffer, 10);
                        }
                        else
                        {
                            __int64 value = va_arg(argptr, __int64);
                            if (prefixZeros && alignRight && (align > 0) && (value < 0) && (destBufferSize > 0))
                            {
                                strLen++;
                                *destPtr++ = L'-';
                                align--;
                                value = -value;
                                destBufferSize--;
                            }
                            ConvertI64ToW(value, curBuffer, 10);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case L'u':
                        if (!is64)
                        {
                            ConvertI64ToW(va_arg(argptr, unsigned int), curBuffer, 10);
                        }
                        else
                        {
                            ConvertUI64ToW(va_arg(argptr, unsigned __int64), curBuffer);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case L'o':
                        ConvertIToW(va_arg(argptr, int), curBuffer, 8);
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case L'f':
                        ConvertfToA(curBuffer, va_arg(argptr, double), precision);
                        pReadPtr = curBuffer;
                        break;

                    case L'e':
                        ConverteToA(curBuffer, va_arg(argptr, double), precision);
                        pReadPtr = curBuffer;
                        break;

                    case L'E':
                        ConvertEToA(curBuffer, va_arg(argptr, double), precision);
                        pReadPtr = curBuffer;
                        break;

                    case L'g':
                        ConvertgToA(curBuffer, va_arg(argptr, double), precision, false);
                        pReadPtr = curBuffer;
                        break;

                    case L'G':
                        ConvertgToA(curBuffer, va_arg(argptr, double), precision, true);
                        pReadPtr = curBuffer;
                        break;

                    case L'c':
                        curBuffer[1] = 0;
                        curBuffer[0] = (wchar_t)va_arg(argptr, int);
                        pReadPtr = curBuffer;
                        break;

                    case L's':
                        zeros = prefixZeros;
                        pReadPtr = va_arg(argptr, const wchar_t *);
                        break;

                    case L'S':
                        zeros = prefixZeros;
                        lstring = true;
                        pReadPtr = va_arg(argptr, const wchar_t *);
                        break;

                    case L'x':
                        if (!is64)
                        {
                            ConvertXToW(va_arg(argptr, unsigned int), curBuffer, HEX16_NO_CAPITALIZE);
                        }
                        else
                        {
                            ConvertX64ToW(va_arg(argptr, unsigned __int64), curBuffer, HEX16_NO_CAPITALIZE);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case L'X':
                        if (!is64)
                        {
                            ConvertXToW(va_arg(argptr, unsigned int), curBuffer, HEX16_CAPITALIZE);
                        }
                        else
                        {
                            ConvertX64ToW(va_arg(argptr, unsigned __int64), curBuffer, HEX16_CAPITALIZE);
                        }
                        zeros = prefixZeros;
                        pReadPtr = curBuffer;
                        break;

                    case L'p':
                    {
                        ConvertXToW(va_arg(argptr, unsigned int), curBuffer, HEX16_CAPITALIZE);
                        int length = WStringLength(curBuffer);
                        if (length < 8)
                        {
                            int shift = 8 - length;
                            for (int i = length; i >= 0; i--)
                            {
                                curBuffer[i + shift] = curBuffer[i];
                            }
                            for (int i = 0; i < shift; i++)
                            {
                                curBuffer[i] = L'0';
                            }
                        }
                        pReadPtr = curBuffer;
                        break;
                    }

                    case L'n':
                        output = false;
                        *va_arg(argptr, int *) = strLen;
                        break;

                    case L'%':
                        strLen++;
                        *destPtr++ = L'%';
                        destBufferSize--;
                        output = false;
                        break;

                    default:
                        output = false;
                        pReadPtr = va_arg(argptr, const wchar_t *);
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
                        destPtr = VSNPrintFOutputNNoAlign(destPtr, pReadPtr, destBufferSize, strLen, lstring);
                    }
                    else if (alignRight)
                    {
                        destPtr = VSNPrintFOutputNAlignRight(destPtr, pReadPtr, destBufferSize, strLen, align, lstring, zeros);
                    }
                    else
                    {
                        destPtr = VSNPrintFOutputNAlignLeft(destPtr, pReadPtr, destBufferSize, strLen, align, lstring);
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
