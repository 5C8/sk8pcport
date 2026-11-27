// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::stdc wide-character strings: the wchar_t versions of the string functions (copy,
/// compare, case, search, number conversion, tokens, printf), plus MemMove and MemFill16.

#ifndef RW_CORE_STDC_WSTRING_H
#define RW_CORE_STDC_WSTRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdarg.h>

namespace rw {
namespace core {
namespace stdc {

/// Case of the hexadecimal digits a to f that ConvertXToW writes.
enum HexFormat16
{
    HEX16_CAPITALIZE = 0,
    HEX16_NO_CAPITALIZE = 1,
};

void MemMove(void *destPtr, const void *sourcePtr, unsigned int byteCount);

void MemFill16(void *destPtr, unsigned short value, unsigned int byteCount);

int IsWCharSpace(wchar_t c);

wchar_t *WCharSearch(const wchar_t *stringPtr, wchar_t c);

wchar_t *WStringCopy(wchar_t *destPtr, const wchar_t *sourcePtr);

wchar_t *WStringCat(wchar_t *destPtr, const wchar_t *sourcePtr);

int WStringCompare(const wchar_t *string1Ptr, const wchar_t *string2Ptr);

int WStringNoCaseCompare(const wchar_t *string1Ptr, const wchar_t *string2Ptr);

unsigned int WStringLength(const wchar_t *stringPtr);

wchar_t *WStringToUpperCase(wchar_t *destPtr, const wchar_t *sourcePtr);

wchar_t *WStringToLowerCase(wchar_t *destPtr, const wchar_t *sourcePtr);

wchar_t *WStringToMixedCase(wchar_t *destPtr, const wchar_t *sourcePtr, const wchar_t *separatorsPtr);

wchar_t *FindFirstWCharInWString(const wchar_t *sourcePtr, wchar_t chr);

wchar_t *FindLastWCharInWString(const wchar_t *sourcePtr, wchar_t chr);

wchar_t *FindSubWStringInWString(const wchar_t *mainStringPtr, const wchar_t *subStringPtr);

int ConvertWToI(const wchar_t *sourcePtr);

__int64 ConvertWToI64(const wchar_t *sourcePtr);

float ConvertWToF(const wchar_t *sourcePtr);

unsigned int ConvertWToX(const wchar_t *sourcePtr);

wchar_t *ConvertIToW(int source, wchar_t *destPtr, int base);

wchar_t *ConvertI64ToW(__int64 source, wchar_t *destPtr, __int64 base);

wchar_t *ConvertXToW(unsigned int source, wchar_t *destPtr, HexFormat16 format);

char *ConvertWToA(char *destPtr, const wchar_t *sourcePtr);

wchar_t *ConvertAToW(wchar_t *destPtr, const char *sourcePtr);

wchar_t *WStringnCopy(wchar_t *destPtr, const wchar_t *sourcePtr, unsigned int charCount);

wchar_t *WStringnCat(wchar_t *destPtr, const wchar_t *sourcePtr, unsigned int charCount);

int WStringnCompare(const wchar_t *string1Ptr, const wchar_t *string2Ptr, unsigned int charCount);

int WStringnNoCaseCompare(const wchar_t *string1Ptr, const wchar_t *string2Ptr, unsigned int charCount);

const wchar_t *GetFirstTokenInWString(const wchar_t *source, const wchar_t *delimitors, unsigned int *tokenStringLength);

const wchar_t *GetNextTokenInWString(const wchar_t *currentTokenPointer, const wchar_t *delimitors, unsigned int *tokenStringLength);

int Wsprintf(wchar_t *destPtr, const wchar_t *formatPtr, ...);

int Wsnprintf(wchar_t *destPtr, unsigned int destBufferSize, const wchar_t *formatPtr, ...);

int Wvsprintf(wchar_t *destPtr, const wchar_t *formatPtr, va_list argptr);

int Wvsnprintf(wchar_t *destPtr, unsigned int destBufferSize, const wchar_t *formatPtr, va_list argptr);

} // namespace stdc
} // namespace core
} // namespace rw

#endif // RW_CORE_STDC_WSTRING_H
