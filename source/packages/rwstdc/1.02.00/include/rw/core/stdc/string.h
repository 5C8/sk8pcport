// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::stdc, the RenderWare standard library: C-style string functions (copy, compare, case,
/// search, number conversion, tokens, printf) and the memory fill, copy and compare functions.

#ifndef RW_CORE_STDC_STRING_H
#define RW_CORE_STDC_STRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdarg.h>

namespace rw {
namespace core {
namespace stdc {

/// Case of the hexadecimal digits a to f that ConvertXToA writes.
enum HexFormat
{
    HEX_CAPITALIZE = 0,
    HEX_NO_CAPITALIZE = 1,
};

char *StringCopy(char *destPtr, const char *sourcePtr);

char *StringCat(char *destPtr, const char *sourcePtr);

int StringCompare(const char *string1Ptr, const char *string2Ptr);

int StringNoCaseCompare(const char *string1Ptr, const char *string2Ptr);

unsigned int StringLength(const char *stringPtr);

char *StringToUpperCase(char *destPtr, const char *sourcePtr);

char *StringToLowerCase(char *destPtr, const char *sourcePtr);

char *StringToMixedCase(char *destPtr, const char *sourcePtr, const char *separatorsPtr);

char *FindFirstCharInString(const char *sourcePtr, char chr);

char *FindLastCharInString(const char *sourcePtr, char chr);

char *FindSubStringInString(const char *mainStringPtr, const char *subStringPtr);

char *StringnCopy(char *destPtr, const char *sourcePtr, unsigned int charCount);

char *StringnCat(char *destPtr, const char *sourcePtr, unsigned int charCount);

int StringnCompare(const char *string1Ptr, const char *string2Ptr, unsigned int charCount);

int StringnNoCaseCompare(const char *string1Ptr, const char *string2Ptr, unsigned int charCount);

int ConvertAToI(const char *sourcePtr);

__int64 ConvertAToI64(const char *sourcePtr);

float ConvertAToF(const char *sourcePtr);

unsigned int ConvertAToX(const char *sourcePtr);

char *ConvertIToA(int source, char *destPtr, int base);

char *ConvertI64ToA(__int64 source, char *destPtr, __int64 base);

char *ConvertXToA(unsigned int source, char *destPtr, HexFormat format);

const char *GetFirstTokenInString(const char *source, const char *delimitors, unsigned int *tokenStringLength);

const char *GetNextTokenInString(const char *currentTokenPointer, const char *delimitors, unsigned int *tokenStringLength);

int Sprintf(char *destPtr, const char *formatPtr, ...);

int Snprintf(char *destPtr, unsigned int destBufferSize, const char *formatPtr, ...);

int Vsprintf(char *destPtr, const char *formatPtr, va_list argptr);

int Vsnprintf(char *destPtr, unsigned int destBufferSize, const char *formatPtr, va_list argptr);

void MemFill8(void *destPtr, unsigned char value, unsigned int byteCount);

void MemFill16(void *destPtr, unsigned short value, unsigned int byteCount);

void MemFill32(void *dest, unsigned int val, unsigned int count);

void MemClear(void *destPtr, unsigned int byteCount);

void MemFillSpecific(void *destPtr, const void *sourcePtr, unsigned int destByteCount, unsigned int sourceByteCount);

int MemCompare(const void *source1, const void *source2, unsigned int byteCount);

void MemCopy(void *destPtr, const void *sourcePtr, unsigned int count);

void MemMove(void *destPtr, const void *sourcePtr, unsigned int byteCount);

} // namespace stdc
} // namespace core
} // namespace rw

#endif // RW_CORE_STDC_STRING_H
