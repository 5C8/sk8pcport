// (c) Electronic Arts. All Rights Reserved.

/// \file
/// \deprecated.  Use EASTL's String class intead of this one.
/// rw::core::WString implementation: wide character strings whose storage, length and capacity
/// are kept by an IWStringAllocator (so ref-counted, constant and fixed strings share one
/// implementation).
#include "rw/core/string/wstring.h"
#include "rw/core/debug/debug.h"
#include "rw/core/stdc/string.h"
#include "rw/core/stdc/wstring.h"
#include "rw/core/stdc/util.h"
#include <ctype.h>      // toupper, tolower
#define GCCOPTIMIZE 0   // 1 would construct operator+'s results from a temporary tag
using namespace rw::core;

// (Not const: it gets assigned to the non-const strings of this module.)
wchar_t *WString::mEmpty = const_cast<wchar_t *>(L"");

IWStringAllocator *WString::mDefaultAllocator = NULL;
// RW_WSTRING_INITIAL_CAPACITY
// As of this writing, this must be > 0.
const unsigned int RW_WSTRING_INITIAL_CAPACITY = 16;

/**
 utility function to verify if a character is UTF16
*/
// 0x833BE518
#line 52
inline bool UTF16_IsValid(const int iCharacter)
{
    if (iCharacter > 0x10FFFF)
    {
        return false;
    }
    return true;
}
/**
 CharWStringUninitializedCopy
 This is similar to STL's uninitialized_copy but can make the
 assumption that CharType variables don't need to be constructed,
 but merely assigned.
*/
// 0x833BE538
#line 67
inline wchar_t* CharWStringUninitializedCopy(wchar_t* pDestination, const wchar_t* pSource, unsigned int n)
{
   rw::core::stdc::MemMove(pDestination, pSource, 2*n); // two byte per wchar_t type
   return pDestination + n;
}
/**
 CharWStringUninitializedFillN
 This is similar to STL's uninitialized_fill_n but can make the assumption that
 CharType variables don't need to be constructed, but merely assigned.
*/
// 0x833BE578
#line 78
inline wchar_t* CharWStringUninitializedFillN(wchar_t* pDestination, unsigned int n, wchar_t c)
{
    // Two bytes per each wchar_t type. The fill value is cut to its low byte (as the binary).
    rw::core::stdc::MemFill16(pDestination, static_cast<unsigned char>(c), n*2);
    return pDestination + n;
}

/**
 Constructor for the WString class
*/
// 0x833C63B0
#line 104
WString::WString()
: mAllocator(mDefaultAllocator), mWString(mEmpty)
{
    // The default allocator (SetDefaultAllocator) must have been set.
    rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
}
/**
 Constructor for the WString class
\param a The string allocator to use for this string
*/
// 0x833C6450
#line 115
WString::WString(IWStringAllocator *a)
: mAllocator(a), mWString(mEmpty)
{
    // Without an allocator, the string takes the default one.
    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
    }
}
/**
 Constructor for the WString class
 \param p Pointer to a buffer to use for this string
 \param a The string allocator to use for this string
*/
// 0x833C6500
#line 131
WString::WString(CtorBuffer, wchar_t* p, IWStringAllocator *a)
: mAllocator(a), mWString(p)
{
    // Without an allocator, the string takes the default one.
    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
    }
}
/**
 Constructor for the WString class
 \param s A source string to copy into this string
*/
// 0x833CD7F8
#line 146
WString::WString(const WString& s)
: mAllocator(mDefaultAllocator), mWString(mEmpty)
{
    // The default allocator (SetDefaultAllocator) must have been set.
    rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));

    RangeInitialize(s.GetPointer(), s.GetLength());
}
/**
 Constructor for the WString class

 \param s A source string to copy into this string
 \param a The string allocator to use for this string
*/
// 0x833CD8D0
#line 161
WString::WString(const WString& s, IWStringAllocator *a)
: mAllocator(a), mWString(mEmpty)
{
    // Without an allocator, the string takes the default one.
    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
    }

    RangeInitialize(s.GetPointer(), s.GetLength());
}
/**
 Constructor for the WString class

 \param s A source string to copy into this string
 \param pos The start of the portion to copy
 \param n The size of the portion to copy
*/
// 0x833CD9B0
#line 181
WString::WString(const WString& s, unsigned int pos, unsigned int n)
: mAllocator(mDefaultAllocator), mWString(mEmpty)
{
    // The default allocator (SetDefaultAllocator) must have been set.
    rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
    rwASSERTM(pos <= s.mAllocator->GetLength(s.mWString),
        ("WString::WString called with a start position in the source string that is out of range"));
    RangeInitialize(s.GetPointer() + pos, rw::core::stdc::Min(n, s.mAllocator->GetLength(s.mWString) - pos));
}
/**
 Constructor for the WString class

 \param s A source string to copy into this string
 \param pos The start of the portion to copy
 \param n The size of the portion to copy
 \param a The string allocator to use for this string
*/
// 0x833CDAF8
#line 200
WString::WString(const WString& s, unsigned int pos, unsigned int n, IWStringAllocator *a)
: mAllocator(a), mWString(mEmpty)
{
    // Without an allocator, the string takes the default one.
    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
    }

    rwASSERTM(pos <= s.mAllocator->GetLength(s.mWString),
        ("WString::WString called with a start position in the source string that is out of range"));

    RangeInitialize(s.GetPointer() + pos, rw::core::stdc::Min(n, s.mAllocator->GetLength(s.mWString) - pos));
}
/**
 Constructor for the WString class

 \param p A char buffer to copy into this string
 \param n The number of characters to use from the char buffer
*/
// 0x833CDC50
#line 222
WString::WString(const wchar_t* p, unsigned int n)
: mAllocator(mDefaultAllocator), mWString(mEmpty)
{
    // The default allocator (SetDefaultAllocator) must have been set.
    rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
    rwASSERTM(p != 0, ("WString::WString called with an invalid buffer"));

    RangeInitialize(p, n);
}
/**
 Constructor for the WString class

 \param p A char buffer to copy into this string
 \param n The number of characters to use from the char buffer
 \param a The string allocator to use for this string
*/
// 0x833CDD50
#line 239
WString::WString(const wchar_t* p, unsigned int n, IWStringAllocator *a)
: mAllocator(a), mWString(mEmpty)
{
    // The allocator must be given: this one does not fall back to the default allocator.
    rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
    rwASSERTM(p != 0, ("WString::WString called with an invalid buffer"));

    RangeInitialize(p, n);
}
/**
 Constructor for the WString class

 \param p A char buffer to copy into this string
*/
// 0x833CDE40
#line 254
WString::WString(const wchar_t* p)
: mAllocator(mDefaultAllocator), mWString(mEmpty)
{
    // The default allocator (SetDefaultAllocator) must have been set.
    rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
    rwASSERTM(p != 0, ("WString::WString called with an invalid buffer"));

    RangeInitialize(p, rw::core::stdc::WStringLength(p));
}
/**
 Constructor for the WString class

 \param p A char buffer to copy into this string
 \param a The string allocator to use for this string
*/
// 0x833CDF40
#line 270
WString::WString(const wchar_t* p, IWStringAllocator *a)
: mAllocator(a), mWString(mEmpty)
{
    // The buffer is checked before the allocator is chosen.
    rwASSERTM(p != 0, ("WString::WString called with an invalid buffer"));

    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
    }
    RangeInitialize(p, rw::core::stdc::WStringLength(p));
}
/**
 Constructor for the WString class

 \param n The number of character to initialize the string to
 \param c A character to use
*/
// 0x833CE050
#line 290
WString::WString(unsigned int n, wchar_t c)
: mAllocator(mDefaultAllocator), mWString(mEmpty)
{
    // The default allocator (SetDefaultAllocator) must have been set.
    rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
    SizeInitialize(n, c);
}
/**
 Constructor for the WString class

 \param n The number of character to initialize the string to
 \param c A character to use
 \param a The string allocator to use for this string
*/
// 0x833CE0F8
#line 305
WString::WString(unsigned int n, wchar_t c, IWStringAllocator *a)
: mAllocator(a), mWString(mEmpty)
{
    // Without an allocator, the string takes the default one.
    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
    }
    SizeInitialize(n, c);
}
/**
 Constructor for the WString class

 \param pBegin The start of a string to copy
 \param pEnd The end of the string
*/
// 0x833CE1B0
#line 323
WString::WString(const wchar_t* pBegin, const wchar_t* pEnd)
: mAllocator(mDefaultAllocator), mWString(mEmpty)
{
    // The default allocator (SetDefaultAllocator) must have been set.
    rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));

    RangeInitialize(pBegin, static_cast<unsigned int>(pEnd - pBegin));
}
/**
 Constructor for the WString class

 \param pBegin The start of a string to copy
 \param pEnd The end of the string
 \param a The string allocator to use for this string
*/
// 0x833CE260
#line 339
WString::WString(const wchar_t* pBegin, const wchar_t* pEnd, IWStringAllocator *a)
: mAllocator(a), mWString(mEmpty)
{
    // Without an allocator, the string takes the default one.
    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
    }
    RangeInitialize(pBegin, static_cast<unsigned int>(pEnd - pBegin));
}
/**
 Constructor for the WString class

 \param n The size of space to reserve
*/
// 0x833C65A8
#line 356
WString::WString(CtorDoNotInitialize, unsigned int n)
: mAllocator(mDefaultAllocator), mWString(mEmpty)
{
    // Room for n characters and the terminator; the string is left empty.
    rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
    rwASSERTM(n <= GetMaxSize(),
        ("WString::WString called with a space to reserve size that is larger than size_t - 2"));

    mWString = mAllocator->Allocate(n+1);
    mAllocator->SetLength(mWString, 0);
}
/**
 Constructor for the WString class

 \param n The size of space to reserve
 \param a The string allocator to use for this string
*/
// 0x833C66D0
#line 374
WString::WString(CtorDoNotInitialize, unsigned int n, IWStringAllocator *a)
: mAllocator(a), mWString(mEmpty)
{
    // Room for n characters and the terminator; the string is left empty.
    rwASSERTM(n <= GetMaxSize(),
        ("WString::WString called with a space to reserve size that is larger than size_t - 2"));

    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
    }
    mWString = mAllocator->Allocate(n+1);
    mAllocator->SetLength(mWString, 0);
}
/**
 Constructor for the WString class

 \param pFormat The sprintf style format string
 \param ... The sprintf parameters
*/
// 0x833CE318
#line 397
WString::WString(CtorSprintf, const wchar_t* pFormat, ...)
: mAllocator(mDefaultAllocator), mWString(mEmpty)
{
    // Room for the format string to start with; Sprintf_va_list grows it as needed.
    rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));

    mWString = mAllocator->Allocate(rw::core::stdc::WStringLength(pFormat) + 1); // We'll need at least this much.

    va_list arguments;
    va_start(arguments, pFormat);
    Sprintf_va_list(pFormat, arguments);
    va_end(arguments);
}
/**
 Constructor for the WString class

 \param a The string allocator to use for this string
 \param pFormat The sprintf style format string
 \param ... The sprintf parameters
*/
// 0x833CE410
#line 419
WString::WString(CtorSprintf, IWStringAllocator *a, const wchar_t* pFormat, ...)
: mAllocator(a), mWString(mEmpty)
{
    // Room for the format string to start with; Sprintf_va_list grows it as needed.
    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("WString::WString mAllocator is NULL"));
    }

    mWString = mAllocator->Allocate(rw::core::stdc::WStringLength(pFormat) + 1); // We'll need at least this much.

    va_list arguments;
    va_start(arguments, pFormat);
    Sprintf_va_list(pFormat, arguments);
    va_end(arguments);
}

// 0x833BE5C0
#line 438
void WString::PreDerivedDtorBaseCleanUp()
{
    mAllocator->Deallocate(mWString);
    mWString = NULL;
    mAllocator = NULL;
}

/**
 Destructor for the WString class
*/
// 0x833BE610
#line 450
WString::~WString()
{
    if (mAllocator != NULL && mWString != NULL)
    {
        PreDerivedDtorBaseCleanUp();
    }
}
/**
 Assignment operator

 \param s The source string to assign
 \return A reference to the destination string
*/
// 0x833D0618
#line 463
WString& WString::operator=(const WString& s)
{
    if (&s != this)
    {
        if (mAllocator->GetAllocatorType() == s.GetAllocator()->GetAllocatorType())
        {
            mAllocator->Assign(*this, &mWString, s, s.mWString);
        }
        else
        {
            Assign(s.mWString, s.GetLength());
        }
    }
    return *this;
}
/**
 Assignment operator

 \param p The source character buffer to assign
 \return A reference to the destination string
*/
// 0x833D06F8
#line 485
WString& WString::operator=(const wchar_t* p)
{
    return Assign(p, rw::core::stdc::WStringLength(p));
}
/**
 Assignment operator

 \param c The source character to assign
 \return A reference to the destination string
*/
// 0x833CE510
#line 496
WString& WString::operator=(wchar_t c)
{
    return Assign(1, c);
}
/**
 Returns the capacity of the string

 \return The capacity of the string, does not include space for the NULL terminator
*/
// 0x833BE670
#line 506
unsigned int WString::GetCapacity() const
{
    return mAllocator->GetCapacity(mWString);
}
/**
 Returns the length of the current string

 \return The string length in bytes, does not include the NULL terminator
*/
// 0x833BE690
#line 516
unsigned int WString::GetLength() const
{
    return mAllocator->GetLength(mWString);
}

// Returns if the string is empty
//
// \return true if the string is empty, false otherwise
// 0x833BE6B0
#line 525
bool WString::IsEmpty() const
{
    return *mWString == '\0';
}
/**
 Sets the capacity of the string. This will not allow the capacity to shrink smaller than
 the current string length.

 \param n The size of the capacity to use, does not include the NULL terminator
*/
// 0x833C6808
#line 536
void WString::SetCapacity(unsigned int n)
{
    // The capacity never drops below the length of the string.
    rwASSERTM(n <= GetMaxSize(),
        ("WString::SetCapacity called with a space to reserve size that is larger than size_t - 2"));

    n = rw::core::stdc::Max(n, mAllocator->GetLength(mWString)) + 1;
    
    if((n - 1) != mAllocator->GetCapacity(mWString))  //If there is something to do...
    {
        wchar_t* pNewBegin = mAllocator->Allocate(n);
        wchar_t* pNewEnd   = pNewBegin;

        pNewEnd = CharWStringUninitializedCopy(pNewBegin, mWString, mAllocator->GetLength(mWString));
        *pNewEnd = 0;

        unsigned int originalLength = mAllocator->GetLength(mWString);

        mAllocator->Deallocate(mWString);
        mWString      = pNewBegin;
        mAllocator->SetLength(mWString, originalLength);
    }
}
/**
 Clears out the string contents
*/
// 0x833BE6C8
#line 562
void WString::Clear()
{
    if (!IsEmpty())
    {
        mAllocator->Modify(&mWString);
        *mWString = 0;
        mAllocator->SetLength(mWString, 0);
    }
}
/**
 Returns the character at the specified position

 \param n The index of the character to return
 \return The character
*/
// 0x833C6980
#line 579
wchar_t WString::operator[](unsigned int n) const
{
    // n must index a character of the string (not its terminator).
    rwASSERTM(n < mAllocator->GetLength(mWString),
        ("WString::operator[] called with an index out of range"));

    return mWString[n];
}
/**
 Returns the character at the specified position

 \param n The index of the character to return
 \return The character
*/
// 0x833C6A30
#line 593
wchar_t WString::GetAt(unsigned int n) const
{
    // n must index a character of the string (not its terminator).
    rwASSERTM(n < mAllocator->GetLength(mWString),
        ("WString::GetAt called with an index out of range"));

    return mWString[n];
}
/**
 Sets the character at the specified position to a new value

 \param n The index of the character to set
 \param c The character to set
*/
// 0x833C6AE0
#line 607
void WString::SetAt(unsigned int n, wchar_t c)
{
    // n must index a character of the string (not its terminator).
    rwASSERTM(n < mAllocator->GetLength(mWString),
        ("WString::SetAt called with an index out of range"));

    mAllocator->Modify(&mWString);
    mWString[n] = c;
    if (c == '\0')
    {
        mAllocator->SetLength(mWString, n);
    }
}
/**
 Appends the parameters to the current string

 \param s The source string to append
 \return A reference to the new string
*/
// 0x833D0750
#line 627
WString& WString::operator+=(const WString& s)
{
    mAllocator->Modify(&mWString);
    return Append(s.GetPointer(), s.mAllocator->GetLength(s.mWString));
}
/**
 Appends the parameters to the current string

 \param p The source character buffer to append
 \return A reference to the new string
*/
// 0x833D07D8
#line 639
WString& WString::operator+=(const wchar_t* p)
{
    mAllocator->Modify(&mWString);
    return Append(p, rw::core::stdc::WStringLength(p));
}
/**
 Appends the parameters to the current string

 \param c The source character to append
 \return A reference to the new string
*/
// 0x833CE520
#line 651
WString& WString::operator+=(wchar_t c)
{
    PushOnBack(c);
    return *this;
}
/**
 Appends the parameters to the current string

 \param s The source string to append
 \return A reference to the new string
*/
// 0x833CE550
#line 663
WString& WString::Append(const WString& s)
{
    mAllocator->Modify(&mWString);
    return Append(s.mWString, s.mWString + s.mAllocator->GetLength(s.mWString));
}
/**
 Appends the parameters to the current string

 \param s The source string to append
 \param pos The start position in the source string
 \param n The number of characters from the source string
 \return A reference to the new string
*/
// 0x833CE5B8
#line 677
WString& WString::Append(const WString& s, unsigned int pos, unsigned int n)
{
    // pos is a position in the source string; n is clipped to its end.
    unsigned int len = s.mAllocator->GetLength(s.mWString);

    rwASSERTM(pos <= len,
        ("WString::Append called with a start position in the source string that is out of range"));

    mAllocator->Modify(&mWString);

    return Append(s.mWString + pos, s.mWString + pos + rw::core::stdc::Min(n, len - pos));
}
/**
 Appends the parameters to the current string

 \param p The source character buffer to append
 \param n The number of characters from the source buffer
 \return A reference to the new string
*/
// 0x833CE6A0
#line 695
WString& WString::Append(const wchar_t* p, unsigned int n)
{
    mAllocator->Modify(&mWString);
    return Append(p, p + n);
}
/**
 Appends the parameters to the current string

 \param p The source character buffer to append
 \return A reference to the new string
*/
// 0x833CE6F0
#line 707
WString& WString::Append(const wchar_t* p)
{
    mAllocator->Modify(&mWString);
    return Append(p, p + rw::core::stdc::WStringLength(p));
}
/**
 Appends the parameters to the current string

 \param n The number of characters to append
 \param c The character to append
 \return A reference to the new string
*/
// 0x833C6BC0
#line 720
WString& WString::Append(unsigned int n, wchar_t c)
{
    // The string may not grow past GetMaxSize().
    const unsigned int s = mAllocator->GetLength(mWString);

    rwASSERTM((n <= GetMaxSize()) || (s <= (GetMaxSize() - n)),
        ("WString::Append size param or destination string cannot exceed size_t - 2"));

    if (n > 0)
    {
        mAllocator->Modify(&mWString);
    }

    if ((s + n) > mAllocator->GetCapacity(mWString))
    {
        SetCapacity(s + rw::core::stdc::Max(s, n));
    }

    if (n > 0)
    {
        CharWStringUninitializedFillN(mWString + mAllocator->GetLength(mWString), n, c);
        mWString[s+n] = '\0';
        mAllocator->SetLength(mWString, s+n);
    }
    return *this;
}
/**
 Appends the parameters to the current string

 \param pBegin The start of the source string to append
 \param pEnd The end of the source string to append
 \return A reference to the new string
*/
// 0x833C6D30
#line 753
WString& WString::Append(const wchar_t* pBegin, const wchar_t* pEnd)
{
    // Appending nothing leaves the string (and the allocator's copy of it) untouched.
    if (pBegin != pEnd)
    {
        mAllocator->Modify(&mWString);
        const unsigned int nOldSize(mAllocator->GetLength(mWString));
        const unsigned int n(static_cast<unsigned int>(pEnd - pBegin));

        rwASSERTM((n <= GetMaxSize()) || (nOldSize < (GetMaxSize() - n)),
            ("WString::Append source string or destination string cannot exceed size_t - 2"));

        if ((nOldSize + n) > mAllocator->GetCapacity(mWString))
        {
            const unsigned int nLength = nOldSize + rw::core::stdc::Max(nOldSize, n) + 1;
            wchar_t *pNewBegin = mAllocator->Allocate(nLength);
            wchar_t *pNewEnd   = pNewBegin;

            pNewEnd = CharWStringUninitializedCopy(pNewBegin, mWString, nOldSize);
            pNewEnd = CharWStringUninitializedCopy(pNewEnd, pBegin,  n);
            *pNewEnd = 0;

            mAllocator->Deallocate(mWString);
            mWString      = pNewBegin;
            mAllocator->SetLength(mWString, static_cast<unsigned int>(pNewEnd - mWString));
        }
        else
        {
            wchar_t *mpEnd = mWString + nOldSize;
            CharWStringUninitializedCopy(mpEnd, pBegin, n);
            mWString[nOldSize + n] = 0;
            mAllocator->SetLength(mWString, nOldSize + n);
        }
    }

    return *this;
}
/**
 Appends the character to the end of the string

 \param c The source string to append
*/
// 0x833C6EF8
#line 795
void WString::PushOnBack(wchar_t c)
{
    mAllocator->Modify(&mWString);
    const unsigned int s = mAllocator->GetLength(mWString);
    if ((s + 1) > mAllocator->GetCapacity(mWString))
    {
        SetCapacity(s + rw::core::stdc::Max(s, static_cast<unsigned int>(1)));
    }
    mWString[s] = c;
    mWString[s+1] = 0;
    mAllocator->SetLength(mWString, s+1);
}
/**
 Removes the last character from the end of the string
*/
// 0x833BE750
#line 812
void WString::PopFromBack()
{
    mAllocator->Modify(&mWString);
    const unsigned int s = mAllocator->GetLength(mWString);
    mWString[s-1] = 0;
    mAllocator->SetLength(mWString, s-1);
}
/**
 Assigns the current string based on the parameters

 \param s The source string to assign
 \return A reference to the destination string
*/
// 0x833CE758
#line 827
WString& WString::Assign(const WString& s)
{
    mAllocator->Modify(&mWString);
    if (mAllocator->GetAllocatorType() == s.mAllocator->GetAllocatorType())
    {
        mAllocator->Assign(*this, &mWString, s, s.mWString);
        return *this;
    }
    else
    {
        return Assign(s.mWString, s.mWString + s.mAllocator->GetLength(s.mWString));
    }
}
/**
 Assigns the current string based on the parameters

 \param s The source string to assign
 \param pos The starting position in the string
 \param n The number of characters to copy
 \return A reference to the destination string
*/
// 0x833CE828
#line 849
WString& WString::Assign(const WString& s, unsigned int pos, unsigned int n)
{
    // pos is a position in the source string; n is clipped to its end.
    rwASSERTM(pos <= s.mAllocator->GetLength(s.mWString),
        ("WString::Assign called with a start position in the source string that is out of range"));

    mAllocator->Modify(&mWString);
    return Assign(s.mWString + pos, s.mWString + pos + rw::core::stdc::Min(n, s.mAllocator->GetLength(s.mWString) - pos));
}
/**
 Assigns the current string based on the parameters

 \param p The source character bugger to assign
 \param n The number of characters to copy
 \return A reference to the destination string
*/
// 0x833CE920
#line 865
WString& WString::Assign(const wchar_t* p, unsigned int n)
{
    mAllocator->Modify(&mWString);
    return Assign(p, p + n);
}
/**
 Assigns the current string based on the parameters

 \param p The source character bugger to assign
 \return A reference to the destination string
*/
// 0x833CE970
#line 877
WString& WString::Assign(const wchar_t* p)
{
    mAllocator->Modify(&mWString);
    return Assign(p, p + rw::core::stdc::WStringLength(p));
}
/**
 Assigns the current string based on the parameters

 \param n The number of characters to assign
 \param c The character to assign
 \return A reference to the destination string
*/
// 0x833C6FC8
#line 890
WString& WString::Assign(unsigned int n, wchar_t c)
{
    mAllocator->Modify(&mWString);
    const unsigned int s = mAllocator->GetLength(mWString);
    if (n <= mAllocator->GetCapacity(mWString))
    {
        // Two bytes per each wchar_t type; the fill value is cut to its low byte (as the binary).
        rw::core::stdc::MemFill16(mWString, static_cast<unsigned char>(c), n*2);
        Erase(mWString + n, mWString + s);
    }
    else
    {
        rw::core::stdc::MemFill16(mWString, static_cast<unsigned char>(c), s*2);
        Append(n - s, c);
    }
    return *this;
}
/**
 Assigns the current string based on the parameters

 \param pBegin The start of the character buffer to assign
 \param pEnd The end of the character buffer to assign
 \return A reference to the destination string
*/
// 0x833C7098
#line 914
WString& WString::Assign(const wchar_t* pBegin, const wchar_t* pEnd)
{
    mAllocator->Modify(&mWString);
    const unsigned int n = static_cast<unsigned int>(pEnd - pBegin);
    unsigned int len = mAllocator->GetLength(mWString);
    if (static_cast<unsigned int>(n) <= len)
    {
        rw::core::stdc::MemCopy(mWString, pBegin, n*2 ); // two bytes per wchar_t type
        Erase(mWString + n, mWString + len);
    }
    else
    {
        rw::core::stdc::MemCopy(mWString, pBegin, len*2); // two bytes per wchar_t type
        Append(pBegin + len, pEnd);
    }
    return *this;
}
/**
 Inserts the parameters into the current string

 \param pos Position in the current string
 \param s The string to insert
 \return A reference to the destination string
*/
// 0x833C7158
#line 939
WString& WString::Insert(unsigned int pos, const WString& s)
{
    // pos may be the length of the string (insert at the end).
    rwASSERTM(pos <= mAllocator->GetLength(mWString),
        ("WString::Insert called with a start position in the current string that is out of range"));
    rwASSERTM(mAllocator->GetLength(mWString) <= (GetMaxSize() - s.mAllocator->GetLength(s.mWString)),
        ("WString::Insert destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mWString);
    Insert(mWString + pos, s.mWString, s.mWString + s.mAllocator->GetLength(s.mWString));
    return *this;
}
/**
 Inserts the parameters into the current string

 \param pos Position in the current string
 \param s The string to insert
 \param beg The start location in the source string
 \param n The number of characters in the source string
 \return A reference to the destination string
*/
// 0x833C72D0
#line 960
WString& WString::Insert(unsigned int pos, const WString& s, unsigned int beg, unsigned int n)
{
    // pos may be the length of the string (insert at the end).
    rwASSERTM((pos <= mAllocator->GetLength(mWString)) || (beg <= s.mAllocator->GetLength(s.mWString)),
        ("WString::Insert position in current string, or start location in source string is out of range"));

    unsigned int nLength = rw::core::stdc::Min(n, s.mAllocator->GetLength(s.mWString) - beg);

    rwASSERTM(mAllocator->GetLength(mWString) <= (GetMaxSize() - nLength),
        ("WString::Insert destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mWString);
    Insert(mWString + pos, s.mWString + beg, s.mWString + beg + nLength);
    return *this;
}
/**
 Inserts the parameters into the current string

 \param pos Position in the current string
 \param p The character buffer to insert
 \param n The number of characters in the source buffer
 \return A reference to the destination string
*/
// 0x833C7470
#line 983
WString& WString::Insert(unsigned int pos, const wchar_t* p, unsigned int n)
{
    // pos may be the length of the string (insert at the end).
    rwASSERTM(pos <= mAllocator->GetLength(mWString),
        ("WString::Insert position in current string is out of range"));

    rwASSERTM(mAllocator->GetLength(mWString) <= (GetMaxSize() - n),
        ("WString::Insert destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mWString);
    Insert(mWString + pos, p, p + n);
    return *this;
}
/**
 Inserts the parameters into the current string

 \param pos Position in the current string
 \param p The character buffer to insert
 \return A reference to the destination string
*/
// 0x833C75B8
#line 1003
WString& WString::Insert(unsigned int pos, const wchar_t* p)
{
    // pos may be the length of the string (insert at the end).
    rwASSERTM(pos <= mAllocator->GetLength(mWString),
        ("WString::Insert position in current string is out of range"));

    unsigned int nLength = rw::core::stdc::WStringLength(p);

    rwASSERTM(mAllocator->GetLength(mWString) <= (GetMaxSize() - nLength),
        ("WString::Insert destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mWString);
    Insert(mWString + pos, p, p + nLength);
    return *this;
}
/**
 Inserts the parameters into the current string

 \param pos Position in the current string
 \param n The number of characters to insert
 \param c The character to insert
 \return A reference to the destination string
*/
// 0x833BE7E8
#line 1026
WString& WString::Insert(unsigned int pos, unsigned int n, wchar_t c)
{
    if (n != 0)
    {
        mAllocator->Modify(&mWString);

        wchar_t *p = mWString + pos;
        const unsigned int len = mAllocator->GetLength(mWString);
        wchar_t *mpEnd = mWString + len;
        if ((mAllocator->GetCapacity(mWString) - len) >= (n + 1))
        {
            const unsigned int nElementsAfter = static_cast<unsigned int>(mpEnd - p);
            const wchar_t *pOldEnd = mpEnd;

            if (nElementsAfter >= n)
            {
                CharWStringUninitializedCopy(mpEnd + 1, (mpEnd - n) + 1, n);
                mpEnd += n;
                rw::core::stdc::MemMove(p + n, p, ((nElementsAfter - n) + 1)*2); // two bytes per wchar_t type
                rw::core::stdc::MemFill16(p, static_cast<unsigned char>(c), n*2); // two bytes per wchar_t type
            }
            else
            {
                CharWStringUninitializedFillN(mpEnd + 1, (n - nElementsAfter) - 1, c);
                mpEnd += n - nElementsAfter;
                {
                    CharWStringUninitializedCopy(mpEnd, p, static_cast<unsigned int>((pOldEnd + 1) - p));
                    mpEnd += nElementsAfter;
                }
                rw::core::stdc::MemFill16(p, static_cast<unsigned char>(c), (nElementsAfter + 1)*2); // Two bytes per each wchar_t type
            }
            mAllocator->SetLength(mWString, static_cast<unsigned int>(mpEnd - mWString));
        }
        else
        {
            const unsigned int nOldSize = mAllocator->GetLength(mWString);
            const unsigned int nLength = nOldSize + rw::core::stdc::Max(nOldSize, n) + 1;
            wchar_t *pNewBegin = mAllocator->Allocate(nLength);
            wchar_t *pNewEnd   = pNewBegin;

            pNewEnd = CharWStringUninitializedCopy(pNewBegin, mWString, static_cast<unsigned int>(p - mWString));
            pNewEnd = CharWStringUninitializedFillN(pNewEnd, n, c);
            pNewEnd = CharWStringUninitializedCopy(pNewEnd, p, static_cast<unsigned int>(mpEnd - p));
            *pNewEnd = 0;

            mAllocator->Deallocate(mWString);
            mWString      = pNewBegin;
            mAllocator->SetLength(mWString, static_cast<unsigned int>(pNewEnd - mWString));
        }
    }
    return *this;
}
/**
 Inserts the parameters into the current string

 \param p The location in the current string to insert
 \param pBegin The start of the source character buffer
 \param pEnd The end of the source character buffer
*/
// 0x833BEA28
#line 1088
void WString::Insert(wchar_t *p, const wchar_t* pBegin, const wchar_t* pEnd)
{
    const unsigned int n = static_cast<unsigned int>(pEnd - pBegin);

    if (n != 0)
    {
        mAllocator->Modify(&mWString);

        const unsigned int len = mAllocator->GetLength(mWString);
        wchar_t *mpEnd = mWString + len;
        if (((mAllocator->GetCapacity(mWString) - len) >= (n + 1)) && ((pBegin > mpEnd) || (pEnd < mWString))) // If we don't need to reallocate...
        {
            const unsigned int nElementsAfter = static_cast<unsigned int>(mpEnd - p);
            const wchar_t *pOldEnd = mpEnd;

            if (nElementsAfter >= n) // If the newly inserted characters entirely fit within the size of the original string...
            {
                rw::core::stdc::MemMove(mpEnd + 1, (mpEnd - n) + 1, n*2); // two bytes per wchar_t type
                mpEnd += n;
                rw::core::stdc::MemMove(p + n, p, ((nElementsAfter - n) + 1)*2); // two bytes per wchar_t type
                rw::core::stdc::MemCopy(p, pBegin, static_cast<unsigned int>(pEnd - pBegin)*2); // two bytes per wchar_t type
            }
            else
            {
                const wchar_t* pMid = pBegin;

                pMid += (nElementsAfter + 1);
                rw::core::stdc::MemMove(mpEnd + 1, pMid, static_cast<unsigned int>(pEnd - pMid)*2); // two bytes per wchar_t type
                mpEnd += n - nElementsAfter;
                {
                   rw::core::stdc::MemMove(mpEnd, p, static_cast<unsigned int>((pOldEnd - p) + 1)*2); // two bytes per wchar_t type
                   mpEnd += nElementsAfter;
                }
                rw::core::stdc::MemCopy(p, pBegin, static_cast<unsigned int>(pMid - pBegin)*2); // two bytes per wchar_t type
            }
            mAllocator->SetLength(mWString, static_cast<unsigned int>(mpEnd - mWString));
        }
        else // Else we need to reallocate to implement this.
        {
            const unsigned int nOldSize = len;
            const unsigned int nLength  = nOldSize + rw::core::stdc::Max(nOldSize, static_cast<unsigned int>(n)) + 1; // We grow the capacity by an amount possibly greater than needed.
            wchar_t *pNewBegin       = mAllocator->Allocate(nLength);
            wchar_t *pNewEnd         = pNewBegin;

            pNewEnd = CharWStringUninitializedCopy(pNewBegin, mWString, static_cast<unsigned int>(p - mWString));
            pNewEnd = CharWStringUninitializedCopy(pNewEnd,   pBegin,  static_cast<unsigned int>(pEnd - pBegin));
            pNewEnd = CharWStringUninitializedCopy(pNewEnd,   p,       static_cast<unsigned int>(mpEnd - p));
            *pNewEnd = 0;

            mAllocator->Deallocate(mWString);
            mWString      = pNewBegin;
            mAllocator->SetLength(mWString, static_cast<unsigned int>(pNewEnd - mWString));
        }
    }
}
/**
 Erases a portion of the current string, the end of the string will be moved forward if a
 portion of the middle of the string is erased.

 \param pos Position in the current string to start erasing
 \param n The number of characters to erase
 \return A reference to the string
*/
// 0x833C7708
#line 1155
WString& WString::Erase(unsigned int pos, unsigned int n)
{
    // n is clipped to the end of the string.
    rwASSERTM(pos <= mAllocator->GetLength(mWString),
        ("WString::Erase position in current string is out of range"));

    mAllocator->Modify(&mWString);
    Erase(mWString + pos, mWString + pos + rw::core::stdc::Min(n, mAllocator->GetLength(mWString) - pos));
    return *this;
}
/**
 Erases a portion of the current string, the end of the string will be moved forward if a
 portion of the middle of the string is erased.

 \param pBegin The start of the string to erase
 \param pEnd The end of the string to erase
 \return A reference to the string
*/
// 0x833BEC68
#line 1173
WString& WString::Erase(wchar_t *pBegin, const wchar_t *pEnd)
{
    if (pBegin != pEnd)
    {
        mAllocator->Modify(&mWString);

        const wchar_t *mpEnd = mWString + mAllocator->GetLength(mWString);
        rw::core::stdc::MemMove(pBegin, pEnd, static_cast<unsigned int>((mpEnd - pEnd) + 1)*2); // two bytes per wchar_t type
        const wchar_t *pNewEnd = (mpEnd - (pEnd - pBegin));
        mAllocator->SetLength(mWString, static_cast<unsigned int>(pNewEnd - mWString));
    }
   return *this;
}
/**
 Replaces a portion of the current string with something new

 \param pos Position in the current string to replace
 \param n The number of characters to replace
 \param s The source string
 \return A reference to the string
*/
// 0x833C7808
#line 1195
WString& WString::Replace(unsigned int pos, unsigned int n, const WString& s)
{
    // n1 is clipped to the end of the string.
    rwASSERTM(pos <= mAllocator->GetLength(mWString),
        ("WString::Replace position in current string is out of range"));

    const unsigned int nLength = rw::core::stdc::Min(n, mAllocator->GetLength(mWString) - pos);

    rwASSERTM(mAllocator->GetLength(mWString) <= (GetMaxSize() - nLength),
        ("WString::Replace destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mWString);
    return Replace(mWString + pos, mWString + pos + nLength, s.mWString, s.mWString + s.mAllocator->GetLength(s.mWString));
}
/**
 Replaces a portion of the current string with something new

 \param pos1 Position in the current string to replace
 \param n1 The number of characters to replace
 \param s The source string
 \param pos2 Position in the source string to start
 \param n2 The number of characters from the source string
 \return A reference to the new string
*/
// 0x833C7998
#line 1219
WString& WString::Replace(unsigned int pos1, unsigned int n1, const WString& s, unsigned int pos2, unsigned int n2)
{
    // n1 is clipped to the end of the string.
    rwASSERTM((pos1 <= mAllocator->GetLength(mWString)) || (pos2 <= s.mAllocator->GetLength(s.mWString)),
        ("WString::Replace position in current string, or start location in source string is out of range"));

    const unsigned int nLength1 = rw::core::stdc::Min(n1, mAllocator->GetLength(mWString)   - pos1);
    const unsigned int nLength2 = rw::core::stdc::Min(n2, s.mAllocator->GetLength(s.mWString) - pos2);

    rwASSERTM((mAllocator->GetLength(mWString) - nLength1) < (GetMaxSize() - nLength2),
        ("WString::Replace destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mWString);
    return Replace(mWString + pos1, mWString + pos1 + nLength1, s.mWString + pos2, s.mWString + pos2 + nLength2);
}
/**
 Replaces a portion of the current string with something new

 \param pos Position in the current string to replace
 \param n1 The number of characters to replace
 \param p The source character buffer
 \param n2 The number of characters from the source buffer
 \return A reference to the new string
*/
// 0x833C7B70
#line 1243
WString& WString::Replace(unsigned int pos, unsigned int n1, const wchar_t* p, unsigned int n2)
{
    // n1 is clipped to the end of the string.
    rwASSERTM(pos <= mAllocator->GetLength(mWString),
        ("WString::Replace position in current string is out of range"));
    
    const unsigned int nLength = rw::core::stdc::Min(n1, mAllocator->GetLength(mWString) - pos);

    rwASSERTM((n2 <= GetMaxSize()) || ((mAllocator->GetLength(mWString) - nLength) < (GetMaxSize() - n2)),
        ("WString::Replace source string or destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mWString);
    return Replace(mWString + pos, mWString + pos + nLength, p, p + n2);
}
/**
 Replaces a portion of the current string with something new

 \param pos Position in the current string to replace
 \param n1 The number of characters to replace
 \param p The source character buffer
 \return A reference to the new string
*/
// 0x833C7CF8
#line 1265
WString& WString::Replace(unsigned int pos, unsigned int n1, const wchar_t* p)
{
    // n1 is clipped to the end of the string.
    rwASSERTM(pos <= mAllocator->GetLength(mWString),
        ("WString::Replace position in current string is out of range"));

    const unsigned int nLength = rw::core::stdc::Min(n1, mAllocator->GetLength(mWString) - pos);

    rwASSERTM((rw::core::stdc::WStringLength(p) <= GetMaxSize()) ||
        ((mAllocator->GetLength(mWString) - nLength) < (GetMaxSize() - rw::core::stdc::WStringLength(p))),
        ("WString::Replace source string or destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mWString);
    return Replace(mWString + pos, mWString + pos + nLength, p, p + rw::core::stdc::WStringLength(p));
}
/**
 Replaces a portion of the current string with something new

 \param pos Position in the current string to replace
 \param n1 The number of characters to replace
 \param n2 The number of source characters to insert
 \param c The source character
 \return A reference to the new string
*/
// 0x833C7E98
#line 1289
WString& WString::Replace(unsigned int pos, unsigned int n1, unsigned int n2, wchar_t c)
{
    // n1 is clipped to the end of the string.
    rwASSERTM(pos <= mAllocator->GetLength(mWString),
        ("WString::Replace position in current string is out of range"));

    const unsigned int nLength = rw::core::stdc::Min(n1, mAllocator->GetLength(mWString) - pos);

    rwASSERTM((n2 <= GetMaxSize()) || ((mAllocator->GetLength(mWString) - nLength) < (GetMaxSize() - n2)),
        ("WString::Replace source string or destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mWString);

    wchar_t       *pBegin = mWString + pos;
    const wchar_t *pEnd = mWString + pos + nLength;

    if(nLength >= n2)
    {
        rw::core::stdc::MemFill16(pBegin, static_cast<unsigned char>(c), n2 *2); // Two bytes per each wchar_t type
        Erase(pBegin + n2, pEnd);
    }
    else
    {
        rw::core::stdc::MemFill16(pBegin, static_cast<unsigned char>(c), nLength *2); // Two bytes per each wchar_t type
        Insert(static_cast<unsigned int>(pEnd - mWString), n2 - nLength, c);
    }
    return *this;

}
/**
 Replaces a portion of the current string with something new

 \param pBegin1 The start pointer of the characters to be replaced
 \param pEnd1 The end pointer of the characters to be replaced
 \param pBegin2 The start pointer for the source character buffer
 \param pEnd2 The end pointer for the source character buffer
 \return A reference to the new string
*/
// 0x833BED20
#line 1327
WString& WString::Replace(wchar_t *pBegin1, wchar_t *pEnd1, const wchar_t *pBegin2, const wchar_t *pEnd2)
{
    mAllocator->Modify(&mWString);

    const unsigned int nLength1 = static_cast<unsigned int>(pEnd1 - pBegin1);
    const unsigned int nLength2 = static_cast<unsigned int>(pEnd2 - pBegin2);

    if (nLength1 >= nLength2) // If we have a non-expanding operation...
    {
        if ((pBegin2 > pEnd1) || (pEnd2 <= pBegin1))  // If we have a non-overlapping operation...
        {
            rw::core::stdc::MemCopy(pBegin1, pBegin2, static_cast<unsigned int>(pEnd2 - pBegin2)*2);// two bytes per wchar_t type
        }
        else
        {
            rw::core::stdc::MemMove(pBegin1, pBegin2, static_cast<unsigned int>(pEnd2 - pBegin2)*2); // two bytes per wchar_t type
        }
        Erase(pBegin1 + nLength2, pEnd1);
    }
    else // Else we are expanding.
    {
        if ((pBegin2 > pEnd1) || (pEnd2 <= pBegin1)) // If we have a non-overlapping operation...
        {
            const wchar_t* const pMid2 = pBegin2 + nLength1;

            if ((pEnd2 <= pBegin1) || (pBegin2 > pEnd1))
            {
                rw::core::stdc::MemCopy(pBegin1, pBegin2, static_cast<unsigned int>(pMid2 - pBegin2)*2); // two bytes per wchar_t type
            }
            else
            {
                rw::core::stdc::MemMove(pBegin1, pBegin2, static_cast<unsigned int>(pMid2 - pBegin2)*2); // two bytes per wchar_t type
            }
            Insert(pEnd1, pMid2, pEnd2);
        }
        else // else we have an overlapping operation.
        {
            // I can't think of any easy way of doing this without allocating temporary memory.
            const unsigned int nOldSize     = mAllocator->GetLength(mWString);
            const unsigned int nNewCapacity = nOldSize + rw::core::stdc::Max(nOldSize, nLength2 - nLength1) + 1; // We grow the capacity by an amount possibly greater than needed.
            const wchar_t *mpEnd      = mWString + nOldSize;
            wchar_t *pNewBegin        = mAllocator->Allocate(nNewCapacity);
            wchar_t *pNewEnd          = pNewBegin;

            pNewEnd = CharWStringUninitializedCopy(pNewBegin, mWString, static_cast<unsigned int>(pBegin1 - mWString));
            pNewEnd = CharWStringUninitializedCopy(pNewEnd,   pBegin2, static_cast<unsigned int>(pEnd2 - pBegin2));
            pNewEnd = CharWStringUninitializedCopy(pNewEnd,   pEnd1,   static_cast<unsigned int>(mpEnd - pEnd1));
            *pNewEnd = 0;

            mAllocator->Deallocate(mWString);
            mWString = pNewBegin;
            mAllocator->SetLength(mWString, static_cast<unsigned int>(pNewEnd - pNewBegin));
        }
    }
    return *this;
}
/**
 Searches for a string in the current string

 \param s The string to search for
 \param pos The start location in the current string
 \return The index of the search string in the current string if it exists,
         otherwise WString::npos if not found
*/
// 0x833CE9D8
#line 1392
unsigned int WString::Find(const WString& s, unsigned int pos) const
{
    return Find(s.mWString, pos, s.mAllocator->GetLength(s.mWString));
}
/**
 Searches for a string in the current string

 \param p The string to search for
 \param pos The start location in the current string
 \return The index of the search string in the current string if it exists,
         otherwise WString::npos if not found
*/
// 0x833CEA28
#line 1405
unsigned int WString::Find(const wchar_t* p, unsigned int pos) const
{
    return Find(p, pos, rw::core::stdc::WStringLength(p));
}
/**
 Searches for a string in the current string
\note Note that a search for a zero length string starting at position = end() returns end() and not npos.
 \param p The string to search for
 \param pos The start location in the current string
 \param n The number of characters in the search string
 \return The index of the search string in the current string if it exists,
         otherwise WString::npos if not found
*/
// 0x833C8070
#line 1419
unsigned int WString::Find(const wchar_t* p, unsigned int pos, unsigned int n) const
{
    const unsigned int len = mAllocator->GetLength(mWString);
    if ((pos + n) > len)
    {
        return npos;
    }
    else
    {
        const wchar_t* const pBegin  = mWString + pos;
        const wchar_t *mpEnd = mWString + len;
        const wchar_t* const pResult = WStringSearch(pBegin, mpEnd, p, p + n);

        if (static_cast<unsigned int>(mpEnd - pResult) >= n) // Don't check for simply 'if (mpEnd - pResult)', as it doesn't yield true when n == 0.
        {
            return static_cast<unsigned int>(pResult - mWString);
        }
        return npos;
    }
}
/**
 Searches for a character in the current string

 \param c The character to search for
 \param pos The start location in the current string
 \return The index of the search character in the current string if it exists,
         otherwise WString::npos if not found
*/
// 0x833C8108
#line 1448
unsigned int WString::Find(wchar_t c, unsigned int pos) const
{
    if (pos >= mAllocator->GetLength(mWString))
    {
        return npos;
    }
    else
    {
        const wchar_t* const pBegin  = mWString + pos;
        const wchar_t *mpEnd = mWString + mAllocator->GetLength(mWString);
        const wchar_t * pResult = WStringFind(pBegin, mpEnd, c);

        if (pResult != mpEnd)
        {
             return static_cast<unsigned int>(pResult - mWString);
        }
        return npos;
    }
}
/**
 Searches for a string in the current string, starting from the end

 \param s The string to search for
 \param pos The start location in the current string, starting from the end
 \return The index of the search string in the current string if it exists,
         otherwise WString::npos if not found
*/
// 0x833CEA68
#line 1476
unsigned int WString::Rfind(const WString& s, unsigned int pos) const
{
    return Rfind(s.mWString, pos, s.mAllocator->GetLength(s.mWString));
}
/**
 Searches for a string in the current string, starting from the end

 \param p The string to search for
 \param pos The start location in the current string, starting from the end
 \return The index of the search string in the current string if it exists,
         otherwise WString::npos if not found
*/
// 0x833CEAB8
#line 1489
unsigned int WString::Rfind(const wchar_t* p, unsigned int pos) const
{
    return Rfind(p, pos, rw::core::stdc::WStringLength(p));
}
/**
 Searches for a string in the current string, starting from the end

 \param p The string to search for
 \param pos The start location in the current string, starting from the end
 \param n The number of characters in the search string

 \return The index of the search string in the current string if it exists,
         otherwise WString::npos if not found
*/
// 0x833C81B8
#line 1504
unsigned int WString::Rfind(const wchar_t* p, unsigned int pos, unsigned int n) const
{
    // Note that a search for a zero length string starting at position = end() returns end() and not npos.
    // Note by Paul Pedriana: I am not sure how this should behave in the case of n == 0 and pos > size.
    // The standard seems to suggest that rfind doesn't act exactly the same as find in that input pos
    // can be > size and the return value can still be other than npos. Thus, if n == 0 then you can
    // never return npos, unlike the case with find.
    const unsigned int nLength = mAllocator->GetLength(mWString);

    if (n > nLength)
    {
        return npos;
    }
    else if (n == 0)
    {
        return rw::core::stdc::Min(nLength, pos);
    }
    else
    {
        const wchar_t * pEnd    = mWString + rw::core::stdc::Min(nLength - n, pos) + n;
        const wchar_t * pResult = WStringRSearch(mWString, pEnd, p, p + n);

        if (pResult != pEnd)
        {
            return static_cast<unsigned int>(pResult - mWString);
        }
        return npos;
    }
}
/**
 Searches for a character in the current string, starting from the end

 \param c The character to search for
 \param pos The start location in the current string, starting from the end
 \return The index of the search character in the current string if it exists,
         otherwise WString::npos if not found
*/
// 0x833C8268
#line 1542
unsigned int WString::Rfind(wchar_t c, unsigned int pos) const
{
    // If n is zero or pos is >= size, we return npos.
    const unsigned int nLength = mAllocator->GetLength(mWString);

    if (nLength  == 0)
    {
        return npos;
    }
    else
    {
        const wchar_t* const pEnd    = mWString + rw::core::stdc::Min(nLength - 1, pos) + 1;

        const wchar_t* const pResult = WStringRFind(pEnd, mWString, c);

        if (pResult != mWString)
        {
            return static_cast<unsigned int>((pResult - 1) - mWString);
        }
        return npos;
    }
}
/**
 Searches for any of a set of characters in the current string

 \param s The set of characters to search for
 \param pos The start location in the current string
 \return The index of the first character found if any exist,
         otherwise WString::npos if none are found
*/
// 0x833CEAF8
#line 1572
unsigned int WString::FindFirstOf(const WString& s, unsigned int pos) const
{
   return FindFirstOf(s.mWString, pos, s.mAllocator->GetLength(s.mWString));
}
/**
 Searches for any of a set of characters in the current string

 \param p The set of characters to search for
 \param pos The start location in the current string
 \return The index of the first character found if any exist,
         otherwise WString::npos if none are found
*/
// 0x833CEB48
#line 1585
unsigned int WString::FindFirstOf(const wchar_t* p, unsigned int pos) const
{
   return FindFirstOf(p, pos, rw::core::stdc::WStringLength(p));
}
/**
 Searches for any of a set of characters in the current string

 \param p The set of characters to search for
 \param pos The start location in the current string
 \param n The number of characters in the search set
 \return The index of the first character found if any exist,
         otherwise WString::npos if none are found
*/
// 0x833C8318
#line 1599
unsigned int WString::FindFirstOf(const wchar_t* p, unsigned int pos, unsigned int n) const
{
    // If n is zero or pos is >= size, we return npos.
    if (pos >= mAllocator->GetLength(mWString))
    {
        return npos;
    }
    else
    {
        const wchar_t* const pBegin = mWString + pos;
        const wchar_t *mpEnd = mWString + mAllocator->GetLength(mWString);
        const wchar_t * pResult = WStringFindFirstOf(pBegin, mpEnd, p, p + n);

        if (pResult != mpEnd)
        {
            return static_cast<unsigned int>(pResult - mWString);
        }
        return npos;
    }
}
/**
 Searches for a character in the current string

 \param c The character to search for
 \param pos The start location in the current string
 \return The index of the first character found if any exist,
         otherwise WString::npos if none are found
*/
// 0x833C83F0
#line 1628
unsigned int WString::FindFirstOf(wchar_t c, unsigned int pos) const
{
    return Find(c, pos);
}
/**
 Searches for any of a set of characters in the current string, starting from the end

 \param s The set of characters to search for
 \param pos The start location in the current string, starting from the end
 \return The index of the first character found if any exist,
         otherwise WString::npos if none are found
*/
// 0x833CEB88
#line 1641
unsigned int WString::FindLastOf(const WString& s, unsigned int pos) const
{
   return FindLastOf(s.mWString, pos, s.mAllocator->GetLength(s.mWString));
}
/**
 Searches for any of a set of characters in the current string, starting from the end

 \param p The set of characters to search for
 \param pos The start location in the current string, starting from the end
 \return The index of the first character found if any exist,
         otherwise WString::npos if none are found
*/
// 0x833CEBD8
#line 1654
unsigned int WString::FindLastOf(const wchar_t* p, unsigned int pos) const
{
   return FindLastOf(p, pos, rw::core::stdc::WStringLength(p));
}
/**
 Searches for any of a set of characters in the current string, starting from the end

 \param p The set of characters to search for
 \param pos The start location in the current string, starting from the end
 \param n The number of characters in the search set
 \return The index of the first character found if any exist,
         otherwise WString::npos if none are found
*/
// 0x833C83F8
#line 1668
unsigned int WString::FindLastOf(const wchar_t* p, unsigned int pos, unsigned int n) const
{
    // If n is zero or pos is >= size, we return npos.
    const unsigned int nLength = mAllocator->GetLength(mWString);

    if (nLength == 0)
    {
        return npos;
    }
    else
    {
        const wchar_t* const pEnd    = mWString + rw::core::stdc::Min(nLength - 1, pos) + 1;

        const wchar_t* const pResult = WStringRFindFirstOf(pEnd, mWString, p, p + n);

        if (pResult != mWString)
        {
             return static_cast<unsigned int>((pResult - 1) - mWString);
        }
        return npos;
    }
}
/**
 Searches for a character in the current string, starting from the end

 \param c The character to search for
 \param pos The start location in the current string, starting from the end
 \return The index of the first character found if any exist,
         otherwise WString::npos if none are found
*/
// 0x833C84D0
#line 1698
unsigned int WString::FindLastOf(wchar_t c, unsigned int pos) const
{
    return Rfind(c, pos);
}
/**
 Searches for the first instance of a character that is not in a set of characters

 \param s The set of characters
 \param pos The start location in the current string
 \return The index of the first character found if any exist,
         otherwise WString::npos if none are found
*/
// 0x833CEC18
#line 1711
unsigned int WString::FindFirstNotOf(const WString& s, unsigned int pos) const
{
   return FindFirstNotOf(s.mWString, pos, s.mAllocator->GetLength(s.mWString));
}
/**
 Searches for the first instance of a character that is not in a set of characters

 \param p The set of characters
 \param pos The start location in the current string
 \return The index of the first character found if any exist,
         otherwise WString::npos if none are found
*/
// 0x833CEC68
#line 1724
unsigned int WString::FindFirstNotOf(const wchar_t* p, unsigned int pos) const
{
   return FindFirstNotOf(p, pos, rw::core::stdc::WStringLength(p));
}
/**
 Searches for the first instance of a character that is not in a set of characters

 \param p The set of characters
 \param pos The start location in the current string
 \param n The number of characters in the set
 \return The index of the first character found if any exist, otherwise WString::npos if none are found
*/
// 0x833C84D8
#line 1737
unsigned int WString::FindFirstNotOf(const wchar_t* p, unsigned int pos, unsigned int n) const
{
    // If pos is >= size, we return npos.
    if (pos > mAllocator->GetLength(mWString))
    {
        return npos;
    }
    else
    {
        const wchar_t *mpEnd = mWString + mAllocator->GetLength(mWString);
        const wchar_t * pResult = WStringFindFirstNotOf(mWString + pos, mpEnd, p, p + n);
        if (pResult != mpEnd)
        {
            return static_cast<unsigned int>(pResult - mWString);
        }
        return npos;
    }
}
/**
 Searches for the first instance of a character that is not the character specified

 \param c The character
 \param pos The start location in the current string

 \return The index of the first character found if any exist,
         otherwise WString::npos if none are found
*/
// 0x833C85B0
#line 1765
unsigned int WString::FindFirstNotOf(wchar_t c, unsigned int pos) const
{
    if (pos > mAllocator->GetLength(mWString))
    {
        return npos;
    }
    else
    {
        // Todo: Possibly make a specialized version of WStringFindFirstNotOf(pBegin, pEnd, c).
        const wchar_t *mpEnd = mWString + mAllocator->GetLength(mWString);
        const wchar_t *pResult = WStringFindFirstNotOf(mWString + pos, mpEnd, &c, &c + 1);
        return (pResult != mpEnd) ? (static_cast<unsigned int>(pResult - mWString)) : npos;
    }
}
/**
 Searches for the first instance of a character that is not in a set of characters,
 starting from the end

 \param s The set of characters
 \param pos The start location in the current string, starting from the end
 \return The index of the first character found if any exist,
         otherwise WString::npos if none are found
*/
// 0x833CECA8
#line 1789
unsigned int WString::FindLastNotOf(const WString& s,  unsigned int pos) const
{
   return FindLastNotOf(s.mWString, pos, s.mAllocator->GetLength(s.mWString));
}
/**
 Searches for the first instance of a character that is not in a set of characters,
 starting from the end

 \param p The set of characters
 \param pos The start location in the current string, starting from the end
 \return The index of the first character found if any exist,
         otherwise WString::npos if none are found
*/
// 0x833CECF8
#line 1803
unsigned int WString::FindLastNotOf(const wchar_t* p, unsigned int pos) const
{
   return FindLastNotOf(p, pos, rw::core::stdc::WStringLength(p));
}
/**
 Searches for the first instance of a character that is not in a set of characters,
 starting from the end

 \param p The set of characters
 \param pos The start location in the current string, starting from the end
 \param n The number of characters in the set
 \return The index of the first character found if any exist,
         otherwise WString::npos if none are found
*/
// 0x833C8680
#line 1818
unsigned int WString::FindLastNotOf(const wchar_t* p, unsigned int pos, unsigned int n) const
{
    const unsigned int nLength = mAllocator->GetLength(mWString);

    if (nLength == 0)
    {
        return npos;
    }
    else
    {
        const wchar_t* const pEnd    = mWString + rw::core::stdc::Min(nLength - 1, pos) + 1;

        const wchar_t* const pResult = WStringRFindFirstNotOf(pEnd, mWString, p, p + n);

        if (pResult != mWString)
        {
            return static_cast<unsigned int>((pResult - 1) - mWString);
        }
        return npos;
    }
}
/**
 Searches for the first instance of a character that is not the character specified,
 starting from the end

 \param c The character
 \param pos The start location in the current string, starting from the end
 \return The index of the first character found if any exist,
         otherwise WString::npos if none are found
*/
// 0x833C8760
#line 1848
unsigned int WString::FindLastNotOf(wchar_t c, unsigned int pos) const
{
    const unsigned int nLength = mAllocator->GetLength(mWString);

    if (nLength == 0)
    {
        return npos;
    }
    else
    {
        // Todo: Possibly make a specialized version of WStringRFindFirstNotOf(pBegin, pEnd, c).
        const wchar_t* const pEnd    = mWString + rw::core::stdc::Min(nLength - 1, pos) + 1;

        const wchar_t* const pResult = WStringRFindFirstNotOf(pEnd, mWString, &c, &c + 1);

        if (pResult != mWString)
        {
            return static_cast<unsigned int>((pResult - 1) - mWString);
        }
        return npos;
    }
}
/**
 Returns a new string that is a sub-string of the current string

 \param pos The start location in the current string
 \param n The number of characters desired
 \return A new string that is a copy of that portion of the current string
*/
// 0x833CED38
#line 1877
WString WString::Substr(unsigned int pos, unsigned int n) const
{
    // n is clipped to the end of the string.
    rwASSERTM(pos <= mAllocator->GetLength(mWString),
        ("WString::Substr position in current string is out of range"));

    return WString(mWString + pos, mWString + pos + rw::core::stdc::Min(n, mAllocator->GetLength(mWString) - pos));

}
/**
 Returns a new string that is the left most portion of the current string

 \param n The number of characters desired
 \return A new string that is the left most portion of the current string
*/
// 0x833CEE20
#line 1891
WString WString::Left(unsigned int n) const
{
    const unsigned int nLength = mAllocator->GetLength(mWString);
    if (n >= nLength)
    {
        return *this;
    }
    return Substr(0, n);
}
/**
 Returns a new string that is the right most portion of the current string

 \param n The number of characters desired
 \return A new string that is the right most portion of the current string
*/
// 0x833CEE88
#line 1907
WString WString::Right(unsigned int n) const
{
    const unsigned int nLength = mAllocator->GetLength(mWString);
    if (n >= nLength)
    {
        return *this;
    }
    return Substr(nLength - n, n);
}
/**
 Compares the contents of the current string with the one passed in

 \param s The string to compare
 \return < 0 if the current string is less than the one passed in \n
         0 if they are the same\n
         > 0 if the current string is greater than the one passed in
*/
// 0x833C8848
#line 1925
int WString::Compare(const WString& s) const
{
    return Compare(mWString, mWString + mAllocator->GetLength(mWString), s.mWString, s.mWString + s.mAllocator->GetLength(s.mWString));
}
/**
 Compares the contents of the current string with the one passed in

 \param pos1 The position to start comparing in the current string
 \param n1 The number of characters to compare
 \param s The string to compare

 \return < 0 if the current string is less than the one passed in \n
         0 if they are the same \n
         > 0 if the current string is greater than the one passed in
*/
// 0x833C88C0
#line 1941
int WString::Compare(unsigned int pos1, unsigned int n1, const WString& s) const
{
    // n1 is clipped to the end of the string.
    rwASSERTM(pos1 <= mAllocator->GetLength(mWString),
        ("WString::Compare position in current string is out of range"));

    return (Compare(mWString + pos1,
                   mWString + pos1 + rw::core::stdc::Min(n1, mAllocator->GetLength(mWString) - pos1),
                   s.mWString,
                   s.mWString + s.mAllocator->GetLength(s.mWString)));

}
/**
 Compares the contents of the current string with the one passed in

 \param pos1 The position to start comparing in the current string
 \param n1 The number of characters to compare in the current string
 \param s The string to compare
 \param pos2 The position to start comparing in the passed string
 \param n2 The number of characters to compare in the passed string
 \return < 0 if the current string is less than the one passed in \n
         0 if they are the same \n
         > 0 if the current string is greater than the one passed in
*/
// 0x833C89C0
#line 1964
int WString::Compare(unsigned int pos1, unsigned int n1, const WString& s, unsigned int pos2, unsigned int n2) const
{
    // n1 is clipped with this string's length, and so is n2 (not with s's length).
    rwASSERTM((pos1 <= mAllocator->GetLength(mWString)) || (pos2 <= s.mAllocator->GetLength(s.mWString)),
        ("WString::Compare position in current string or passed string is out of range"));

    return (Compare(mWString + pos1,
                   mWString + pos1 + rw::core::stdc::Min(n1, mAllocator->GetLength(mWString) - pos1),
                   s.mWString + pos2,
                   s.mWString + pos2 + rw::core::stdc::Min(n2, mAllocator->GetLength(mWString) - pos2)));

}
/**
 Compares the contents of the current string with the one passed in

 \param p The string to compare
 \return < 0 if the current string is less than the one passed in \n
         0 if they are the same \n
         > 0 if the current string is greater than the one passed in
*/
// 0x833C8B00
#line 1983
int WString::Compare(const wchar_t* p) const
{
    return Compare(mWString, mWString + mAllocator->GetLength(mWString), p, p + rw::core::stdc::WStringLength(p));
}
/**
 Compares the contents of the current string with the one passed in

 \param pos1 The position to start comparing in the current string
 \param n1 The number of characters to compare in the current string
 \param p The string to compare
 \return < 0 if the current string is less than the one passed in \n
         0 if they are the same \n
         > 0 if the current string is greater than the one passed in
*/
// 0x833C8B68
#line 1998
int WString::Compare(unsigned int pos1, unsigned int n1, const wchar_t* p) const
{
    // n1 is clipped to the end of the string.
    rwASSERTM(pos1 <= mAllocator->GetLength(mWString),
        ("WString::Compare position in current string is out of range"));

    return (Compare(mWString + pos1,
                   mWString + pos1 + rw::core::stdc::Min(n1, mAllocator->GetLength(mWString) - pos1),
                   p,
                   p + rw::core::stdc::WStringLength(p)));

}
/**
 Compares the contents of the current string with the one passed in

 \param pos1 The position to start comparing in the current string
 \param n1 The number of characters to compare in the current string
 \param p The string to compare
 \param n2 The number of characters to compare in the passed string
 \return < 0 if the current string is less than the one passed in \n
         0 if they are the same \n
         > 0 if the current string is greater than the one passed in
*/
// 0x833C8C58
#line 2020
int WString::Compare(unsigned int pos1, unsigned int n1, const wchar_t* p, unsigned int n2) const
{
    // n1 is clipped to the end of the string.
    rwASSERTM(pos1 <= mAllocator->GetLength(mWString),
        ("WString::Compare position in current string is out of range"));

    return (Compare(mWString + pos1,
                   mWString + pos1 + rw::core::stdc::Min(n1, mAllocator->GetLength(mWString) - pos1),
                   p,
                   p + n2));
}
/**
 Compares the contents of 2 strings

 \param pBegin1 The start of the first string to compare
 \param pEnd1 The end of the first string to compare
 \param pBegin2 The start of the second string to compare
 \param pEnd2 The end of the second string to compare
 \return < 0 if string1 is less than string2 \n
         0 if they are the same \n
         > 0 if string1 is greater than string2
*/
// 0x833BEF60
#line 2042
int WString::Compare(const wchar_t* pBegin1, const wchar_t* pEnd1, const wchar_t* pBegin2, const wchar_t* pEnd2)
{
    const unsigned int  n1   = static_cast<unsigned int>(pEnd1 - pBegin1);
    const unsigned int  n2   = static_cast<unsigned int>(pEnd2 - pBegin2);
    const unsigned int  nMin = rw::core::stdc::Min(n1, n2);
    const int cmp  = rw::core::stdc::MemCompare(pBegin1, pBegin2, nMin);

    return (cmp != 0) ? cmp : ((n1 < n2) ? -1 : ((n1 > n2) ? 1 : 0));
}
/**
 Computes a hash value for the current string
 \return the hash value
*/
// 0x833BEFE0
#line 2055
unsigned int WString::Hash() const
{
    unsigned long h(0);
    for (const wchar_t *i(mWString), *iEnd(mWString + mAllocator->GetLength(mWString)); i != iEnd; ++i)
    {
        h = (5 * h) + static_cast<unsigned char>(*i);
    }
    return static_cast<unsigned int>(h);
}

// This is a very simple ASCII-only lower case conversion function
// 0x833BF050
#line 2067
void WString::MakeLower()
{
    mAllocator->Modify(&mWString);
    // In place: the string is the destination and the source (the result is not stored back).
    rw::core::stdc::WStringToLowerCase(mWString, mWString);
}

// This is a very simple ASCII-only upper case conversion function
// 0x833BF0A0
#line 2076
void WString::MakeUpper()
{
    mAllocator->Modify(&mWString);
    // In place: the string is the destination and the source (the result is not stored back).
    rw::core::stdc::WStringToUpperCase(mWString, mWString);
}
/**
 Prints a formatted string into the current string, expanding if needed

 \param pFormat The sprintf style format string
 \param arglist The list of arguments
 \return A reference to the string
*/
// 0x833C8D40
#line 2090
WString& WString::Sprintf_va_list(const wchar_t* pFormat, va_list arglist)
{
    mAllocator->Modify(&mWString);

    // From unofficial C89 extension documentation:
    // The Vsnprintf The number of characters written into the array,
    // not counting the terminating null character, or a negative value
    // if count or more characters are requested to be generated.
    // An error can occur while converting a value for output.

    // From the C99 standard:
    // The Vsnprintf function returns the number of characters that would have
    // been written had n been sufficiently large, not counting the terminating
    // null character, or a negative value if an encoding error occurred.
    // Thus, the null-terminated output has been completely written if and only
    // if the returned value is nonnegative and less than n.

    int nReturnValue = rw::core::stdc::Wvsnprintf(mWString, mAllocator->GetCapacity(mWString), pFormat, arglist);

    if (nReturnValue >= static_cast<int>(mAllocator->GetCapacity(mWString)))
    {
        // In this case we definitely have C99 Vsnprintf behaviour.
        SetCapacity(static_cast<unsigned int>(nReturnValue+1)); //'+1' because 'nReturnValue' doesn't include the terminating 0.
        nReturnValue = rw::core::stdc::Wvsnprintf(mWString, mAllocator->GetCapacity(mWString), pFormat, arglist);
    }
    else if (nReturnValue < 0)
    {
        // In this case we either have C89 extension behaviour or C99 behaviour.
        unsigned int n = rw::core::stdc::Max(RW_WSTRING_INITIAL_CAPACITY - 1, mAllocator->GetCapacity(mWString) * 2); // - 1 because the resize call below will add one for NULL terminator and we want to keep allocations on fixed block sizes.

        for(; (nReturnValue < 0) && (n < 1000000); n *= 2)
        {
            SetCapacity(n);
            if( mAllocator->GetCapacity(mWString) )
                nReturnValue = rw::core::stdc::Wvsnprintf(mWString, mAllocator->GetCapacity(mWString)+1, pFormat, arglist);
        }
    }

    if (nReturnValue >= 0)
    {
        mAllocator->SetLength(mWString, static_cast<unsigned int>(nReturnValue));
    }

    return *this;
}
/**
 Prints a formatted string into the current string, expanding if needed

 \param pFormat The sprintf style format string
 \param ... The list of arguments
 \return A reference to the string
*/
// 0x833C8EE8
#line 2143
WString& WString::Sprintf(const wchar_t* pFormat, ...)
{
    va_list arguments;
    va_start(arguments, pFormat);
    Sprintf_va_list(pFormat, arguments);
    va_end(arguments);

    return *this;
}
/**
 Returns the number of potentially multibyte characters that the current string holds

 \return A number of characters
*/
// 0x833CEEF8
#line 2158
unsigned int WString::GetLengthUTF16() const
{
    return GetLengthUTF16(mWString);
}
/**
 Returns the number of potentially multibyte characters that the passed string holds

 \param p The string to check
 \return A number of characters
*/
// 0x833C8F40
#line 2169
unsigned int WString::GetLengthUTF16(const wchar_t *p)
{
    int     nSize = 0;
    int     iCharacter;
    const wchar_t *pBufferToParse = p;
    for(;; ++nSize)
    {
        pBufferToParse = ReadCharacterUTF16(pBufferToParse, &iCharacter);
        if (iCharacter == 0)
        {
            break;
        }
    }
    return static_cast<unsigned int>(nSize);
}
/**
 Returns the first potentially multibyte character in the string

 \param pBuffer The string to get the character from
 \return The character
*/
// 0x833C8F98
#line 2191
int WString::GetCharacterUTF16(const wchar_t *pBuffer)
{
    int iCharacter;
    ReadCharacterUTF16(pBuffer, &iCharacter);
    return iCharacter;
}
/**
 Reads the first potentially multibyte character in the string

 \param pBuffer The string to get the character from
 \param pCharacter OUTPUT The character that was read
*/
// 0x833BF0F0
#line 2204
const wchar_t* WString::ReadCharacterUTF16(const wchar_t *pBuffer, int *pCharacter)
{
    // Decodes one UTF-8 sequence (1 to 4 units, each holding one byte) into its code point.
    int         unicode = 0;
    unsigned char         cChar0, cChar1, cChar2, cChar3;
    const wchar_t *    pCurrentBuffer;

    cChar0 = static_cast<unsigned char>(*pBuffer);
    rwASSERT((cChar0 != 0xFE) && (cChar0 != 0xFF));   //  No byte can contain 0xFE or 0xFF
    if  (cChar0 <= 127)
    {
        unicode = cChar0;
        pCurrentBuffer = pBuffer + 1;
    }
    else
    {
        rwASSERT((cChar0 & 0xC0) == 0xC0);            //  The top two bits need to be equal to 1

        if ((cChar0 & 0xE0) == 0xC0)
        {
            unicode = (cChar0 & 0x1F) << 6;

            cChar1 = static_cast<unsigned char>(*(pBuffer + 1));
            rwASSERT((cChar1 & 0xC0) == 0x80);        //  All subsequent code should be b10xxxxxx
            unicode |= cChar1 & 0x3F;

            rwASSERT(unicode >= 0x80);                //  Check that we have the smallest coding
            rwASSERT(unicode < 0x0800);

            pCurrentBuffer = pBuffer + 2;
        }
        else if ((cChar0 & 0xF0) == 0xE0)
        {
            unicode = (cChar0 & 0xF) << 12;

            cChar1 = static_cast<unsigned char>(*(pBuffer + 1));
            rwASSERT((cChar1 & 0xC0) == 0x80);         //  All subsequent code should be b10xxxxxx
            unicode |= (cChar1 & 0x3F) << 6;

            cChar2 = static_cast<unsigned char>(*(pBuffer + 2));
            rwASSERT((cChar2 & 0xC0) == 0x80);        //  All subsequent code should be b10xxxxxx
            unicode |= cChar2 & 0x3F;

            rwASSERT(unicode >= 0x800);               //  Check that we have the smallest coding
            rwASSERT(unicode < 0x10000);

            pCurrentBuffer = pBuffer + 3;
        }
        else
        {
            rwASSERT((cChar0 & 0xf8) == 0xf0);        //  We handle the unicode but not UCS-4
            unicode = (cChar0 & 0x7) << 18;

            cChar1 = static_cast<unsigned char>(*(pBuffer + 1));
            rwASSERT((cChar1 & 0xC0) == 0x80);        //  All subsequent code should be b10xxxxxx
            unicode |= (cChar1 & 0x3F) << 12;

            cChar2 = static_cast<unsigned char>(*(pBuffer + 2));
            rwASSERT((cChar2 & 0xC0) == 0x80);        //  All subsequent code should be b10xxxxxx
            unicode |= (cChar2 & 0x3F) << 6;

            cChar3 = static_cast<unsigned char>(*(pBuffer + 3));
            rwASSERT((cChar3 & 0xC0) == 0x80);        //  All subsequent code should be b10xxxxxx
            unicode |= cChar3 & 0x3F;

            rwASSERT(unicode >= 0x10000);             //  Check that we have the smallest coding
            rwASSERT(unicode <= 0x10FFFF);            //  Unicode and not ucs-4

            pCurrentBuffer = pBuffer + 4;
        }
    }

    rwASSERT(UTF16_IsValid(unicode));
    *pCharacter = unicode;

    return pCurrentBuffer;
}
/**
 Returns the potentially multibyte character at the location specified in the current string

 \param n The position to get the character at
 \return The character
*/
// 0x833C8FC0
#line 2287
int WString::GetAtUTF16(unsigned int n) const
{
    const wchar_t *pBuffer;
    pBuffer = GetBufferUTF16(mWString, n);
    if (pBuffer == NULL)
    {
        //  After the end of the string
        return -1;
    }
    return GetCharacterUTF16(pBuffer);
}
/**
 Returns a pointer to the location specified in the potentially multibyte current string

 \param n The position to get
 \return A pointer to the location
*/
// 0x833C9010
#line 2305
const wchar_t *WString::GetBufferUTF16(unsigned int n) const
{
    return GetBufferUTF16(mWString, n);
}
/**
 Returns a pointer to the location specified in the potentially multibyte passed string

 \param p The string
 \param n The position to get
 \return A pointer to the location
*/
// 0x833BF7E0
#line 2317
const wchar_t *WString::GetBufferUTF16(const wchar_t *p, unsigned int n)
{
    unsigned int         i;
    int        iCharacter;
    const wchar_t *pBufferToParse = p;

    for(i = 0 ; i < n ; ++i)
    {
        pBufferToParse = ReadCharacterUTF16(pBufferToParse, &iCharacter);
        if (iCharacter == 0)
        {
            //  If iIndex is greater than the UTF16 size, we indicate it by a NULL wchar_t *
            return static_cast<wchar_t*>(NULL);
        }
    }
    return pBufferToParse;
}
/**
 Sets the potentially multibyte character at the location specified in the current string,
 this only works if the new character and old character are the same size

 \param n The position to set the character at
 \param c The character to set
 \return The character
*/
// 0x833D0850
#line 2343
void WString::SetAtUTF16(unsigned int n, int c)
{
    mAllocator->Modify(&mWString);

    unsigned int         i;
    int        iCharacter;
    const wchar_t *pBufferToParse = mWString;

    for(i = 0 ; i < n ; ++i)
    {
        pBufferToParse = ReadCharacterUTF16(pBufferToParse, &iCharacter);
        if (iCharacter == 0)
        {
            //  If iIndex is greater than the UTF16 size, we don't do anything
            return;
        }
    }
    SetCharacterUTF16(const_cast<wchar_t*>(pBufferToParse), c);
}
/**
 Sets the potentially multibyte character at the location specified in the passed string,
 this only works if the new character and old character are the same size

 \param pBuffer The string that points at the location to set
 \param iCharacter The character to set
 \return The character
*/
// 0x833CEF00
#line 2372
void WString::SetCharacterUTF16(wchar_t *pBuffer, int iCharacter)
{
    // The new character must take as many units as the one it replaces.
    rwASSERT(iCharacter != 0);
    rwASSERT(GetCharacterUTF16(pBuffer) != 0);
    rwASSERT(GetCharacterSizeUTF16(pBuffer) == GetCharacterSizeUTF16(iCharacter));
    rwASSERT(UTF16_IsValid(iCharacter));

    // UTF-8, one byte per unit: the lead byte has as many leading 1 bits as the sequence has
    // bytes (none for a single byte), and each following byte carries 6 bits after 10.
    if (iCharacter < 0x80)
    {
        *pBuffer = static_cast<wchar_t>(iCharacter);    // 0xxxxxxx
    }
    else if (iCharacter < 0x0800)
    {
        // 110xxxxx 10xxxxxx
        *(pBuffer + 0) = static_cast<wchar_t>((iCharacter >> 6) | 0xC0);
        *(pBuffer + 1) = static_cast<wchar_t>((iCharacter & 0x3F) | 0x80);
    }
    else if (iCharacter < 0x10000)
    {
        // 1110xxxx 10xxxxxx 10xxxxxx
        *(pBuffer + 0) = static_cast<wchar_t>((iCharacter >> 12) | 0xE0);
        *(pBuffer + 1) = static_cast<wchar_t>(((iCharacter >> 6) & 0x3F) | 0x80);
        *(pBuffer + 2) = static_cast<wchar_t>((iCharacter & 0x3F) | 0x80);
    }
    else
    {
        // 11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
        *(pBuffer + 0) = static_cast<wchar_t>((iCharacter >> 18) | 0xF0);
        *(pBuffer + 1) = static_cast<wchar_t>(((iCharacter >> 12) & 0x3F) | 0x80);
        *(pBuffer + 2) = static_cast<wchar_t>(((iCharacter >> 6) & 0x3F) | 0x80);
        *(pBuffer + 3) = static_cast<wchar_t>((iCharacter & 0x3F) | 0x80);
    }
}
/**
 Appends the potentially multibyte string to the current string

 \param p The string to append
 \param n The number of potentially multibyte characters in the passed string
 \return A reference to the current string
*/
// 0x833C9018
#line 2417
WString& WString::AppendUTF16(const wchar_t* p, unsigned int n)
{
    unsigned int         i;
    int         iCharacter;
    const wchar_t *    pBuffer = p;
    for (i = 0 ; i < n ; ++i)
    {
        pBuffer = ReadCharacterUTF16(pBuffer, &iCharacter);
        if (iCharacter == 0)
        {
            break;
        }
    }

    return Append(p, pBuffer);
}
/**
 Inserts the potentially multibyte string into the current string at the location specified

 \param pos The location in the current string
 \param p The string to append
 \param n The number of potentially multibyte characters in the passed string
 \return A reference to the current string
*/
// 0x833C9078
#line 2442
WString& WString::InsertUTF16(unsigned int pos, const wchar_t* p, unsigned int n)
{
    unsigned int         i;
    int         iCharacter;
    const wchar_t *    pBuffer = p;
    for (i = 0 ; i < n ; ++i)
    {
        pBuffer = ReadCharacterUTF16(pBuffer, &iCharacter);
        if (iCharacter == 0)
        {
            break;
        }
    }
    const wchar_t *pPos = GetBufferUTF16(mWString, pos);
    if (pPos == NULL)
    {
        // position is past end, append it instead
        return Append(p, pBuffer);
    }
    else
    {
        return Insert(static_cast<unsigned int>(pPos - mWString), p, static_cast<unsigned int>(pBuffer - p));
    }
}
/**
 Searches for a string in the potentially multibyte current string

 \param pStrText The string to search for
 \param iStart The start location in the current string
 \return The index of the search string in the current string if it exists,
         otherwise WString::npos if not found
*/
// 0x833CF178
#line 2475
unsigned int WString::FindUTF16(const wchar_t* pStrText, unsigned int iStart) const
{
    // The search runs on the units; the unit index found is then counted in characters.
    const wchar_t *    pBuffer;
    const wchar_t *    pBufferStart = mWString;
    pBuffer = GetBufferUTF16(pBufferStart, iStart);
    if (pBuffer == NULL)
    {
        //  The start is after the end, can't find it
        return npos;
    }

    unsigned int iStartASCII = static_cast<unsigned int>(pBuffer - pBufferStart);
    unsigned int iFoundASCII;

    //  We can use the standard search even in UTF16
    //  Because there is no ambiguity between ASCII and UTF16!
    iFoundASCII = Find(pStrText, iStartASCII);
    if (iFoundASCII == npos)
    {
        return npos;
    }

    //  We need now to convert the index found to the UTF16 index
    unsigned int          i;
    unsigned int          iFoundUTF16 = iStart;
    unsigned int          iSize;
    const wchar_t *    pCurrentBuffer = pBufferStart;
    for (i = iStartASCII ; i < iFoundASCII ; ++iFoundUTF16)
    {
        //  Read each UTF16 character, and update the ASCII index accordingly
        iSize = static_cast<unsigned int>(GetCharacterSizeUTF16(pCurrentBuffer));
        pCurrentBuffer += iSize;        //  Next UTF16 character
        i+= iSize;                      //  Fixup with the ASCII character

    }
    rwASSERT(i == iFoundASCII);   //  We check that the index are well synchronized
    return iFoundUTF16;
}
/**
 Returns a new string that is a sub-string of the potentially multibyte current string

 \param iFirst The start location in the current string
 \param iCount The number of characters desired
 \return A new string that is a copy of that portion of the current string
*/
// 0x833CF280
#line 2521
WString WString::SubstrUTF16(unsigned int iFirst, unsigned int iCount) const
{
    const wchar_t *    pBufferStart;
    const wchar_t *    pBufferFirst;
    const wchar_t *    pBufferCount;

    pBufferStart = mWString;
    pBufferFirst = GetBufferUTF16(pBufferStart, iFirst);
    if (pBufferFirst == NULL)
    {
        //  First is after the end of the string
        return WString();
    }
    pBufferCount = GetBufferUTF16(pBufferFirst, iCount);
    if (pBufferCount == NULL)
    {
        //  Count is after the end of the string
        return Substr(static_cast<unsigned int>(pBufferFirst - pBufferStart), npos);
    }

    return Substr(static_cast<unsigned int>(pBufferFirst - pBufferStart), static_cast<unsigned int>(pBufferCount - pBufferFirst));
}
/**
 This is a lower case conversion function that only converts the ASCII characters in the
 potentially multibyte current string
*/
// 0x833CF328
#line 2548
void WString::MakeLowerUTF16()
{
    mAllocator->Modify(&mWString);

    int  iCharacter;
    wchar_t *pBuffer = mWString;
    wchar_t *pPrevBuffer;
    for(;;)
    {
        pPrevBuffer = pBuffer;
        pBuffer = const_cast<wchar_t*>(ReadCharacterUTF16(pBuffer, &iCharacter));
        if (iCharacter == 0)
        {
            break;
        }
        SetCharacterUTF16(pPrevBuffer, tolower(iCharacter));
    }
}
/**
 This is an upper case conversion function that only converts the ASCII characters in the
 potentially multibyte current string
*/
// 0x833CF3C8
#line 2572
void WString::MakeUpperUTF16()
{
    mAllocator->Modify(&mWString);

    int  iCharacter;
    wchar_t *pBuffer = mWString;
    wchar_t *pPrevBuffer;
    for(;;)
    {
        pPrevBuffer = pBuffer;
        pBuffer = const_cast<wchar_t*>(ReadCharacterUTF16(pBuffer, &iCharacter));
        if (iCharacter == 0)
        {
            break;
        }
        SetCharacterUTF16(pPrevBuffer, toupper(iCharacter));
    }
}
/**
 Returns the size in bytes of the potentially multibyte character in the passed string

 \param p The string pointing to the character to check
 \return The size of the character
*/
// 0x833C9120
#line 2598
int WString::GetCharacterSizeUTF16(const wchar_t *p)
{
    unsigned char cChar0;

    // This version decodes the whole character first (which asserts on a malformed
    // sequence), although only the lead unit decides the size: the value itself is not used.
    // (Later RenderWare versions read the lead unit only.)
    GetCharacterUTF16(p);

    // The size follows from the lead unit, read as a UTF-8 lead byte: 0xxxxxxx is 1 unit,
    // 110xxxxx 2, 1110xxxx 3 and 11110xxx 4.
    cChar0 = static_cast<unsigned char>(*p);
    rwASSERT((cChar0 != 0xFE) && (cChar0 != 0xFF));   //  No byte can contain 0xFE or 0xFF
    if  (cChar0 <= 127)
    {
        return 1;
    }
    else
    {
        rwASSERT((cChar0 & 0xC0) == 0xC0);            //  The top two bits need to be equal to 1

        if ((cChar0 & 0xE0) == 0xC0)
        {
            return 2;
        }
        else if ((cChar0 & 0xF0) == 0xE0)
        {
            return 3;
        }
        else
        {
            //  We handle the unicode but not UCS-4
            return 4;
        }
    }
}
/**
 Returns the size in bytes of the potentially multibyte character passed in

 \param c The character to check
 \return The size of the character
*/
// 0x833BF848
#line 2640
int WString::GetCharacterSizeUTF16(const int c)
{
    // Code points up to 0x10FFFF take 1 to 4 units (one per UTF-8 byte).
    rwASSERT(UTF16_IsValid(c));
    if (c < 0x80)
    {
        return 1;
    }
    else if (c < 0x0800)
    {
        return 2;
    }
    else if (c < 0x10000)
    {
        return 3;
    }
    else
    {
        rwASSERT(c < 0x00200000);
        //  We handle the unicode but not UCS-4
        //  See here: http://www.cl.cam.ac.uk/~mgk25/unicode.html#utf-8
        //  This website explains why the max size is 4 and not 6
        return 4;
    }
}
/**
\internal
 helper function to initialize a string by copying the passed string
*/
// 0x833C9260
#line 2669
void WString::RangeInitialize(const wchar_t* p, unsigned int n)
{
    // Copies n characters of p and terminates them.
    rwASSERTM(n <= GetMaxSize(),
        ("WString::RangeInitialize source string cannot exceed size_t - 2"));

    rwASSERTM(!((p == NULL) && (n != 0)),
        ("WString::RangeInitialize called with an invalid buffer"));  // Only assert if n != 0.

    mWString = mAllocator->Allocate(n+1);

    wchar_t* pEnd = CharWStringUninitializedCopy(mWString, p, n);
    *pEnd = 0;
    mAllocator->SetLength(mWString, static_cast<unsigned int>(pEnd - mWString));
}
/**
\internal
 helper function to initialize a string by set all characters to the passed one
*/
// 0x833C9398
#line 2689
void WString::SizeInitialize(unsigned int n, wchar_t c)
{
    // n copies of c, terminated.
    rwASSERTM(n <= GetMaxSize(),
        ("WString::SizeInitialize source string cannot exceed size_t - 2"));

    mWString = mAllocator->Allocate(n+1);

    wchar_t* pEnd = CharWStringUninitializedFillN(mWString, n, c);
    *pEnd = 0;
    mAllocator->SetLength(mWString, static_cast<unsigned int>(pEnd - mWString));
}
/**
 CharTypeWStringFind
 Specialized char version of STL find() function.
*/
// 0x833BF988
#line 2706
const wchar_t* WString::WStringFind(const wchar_t* pBegin, const wchar_t* pEnd, const wchar_t c)
{
    while(pBegin < pEnd)
    {
        if(*pBegin == c)
        {
            return pBegin;
        }
        ++pBegin;
    }
    return pEnd;
}

/**
 WStringFindEnd
 Specialized char version of STL find() from back function.
 Not the same as RFind because search range is specified as forward iterators.
*/
// 0x833BF9B8
#line 2725
const wchar_t* WString::WStringFindEnd(const wchar_t* pBegin, const wchar_t* pEnd, wchar_t c)
{
    const wchar_t* pTemp = pEnd;
    while(--pTemp >= pBegin)
    {
        if(*pTemp == c)
        {
            return pTemp;
        }
    }

    return pEnd;
}

/**
 WStringRFind
 Specialized wchar_t version of STL find() function in reverse.
*/
// 0x833BF9F8
#line 2744
const wchar_t* WString::WStringRFind(const wchar_t* pRBegin, const wchar_t* pREnd, const wchar_t c)
{
    while(pRBegin > pREnd)
    {
        if(*(pRBegin-1) == c)
        {
            return pRBegin;
        }
        --pRBegin;
    }
    return pREnd;
}
/**
 CharTypeWStringFind
 Specialized wchar_t version of STL find() function
 Purpose: find first instance of p2 within p1. Return p1Begin if not found or if either string is zero length.
*/
// 0x833BFA28
#line 2762
const wchar_t* WString::WStringSearch(const wchar_t* p1Begin, const wchar_t* p1End, const wchar_t* p2Begin, const wchar_t* p2End)
{
    // Test for zero length strings, in which case we have a match or a failure,
    // but the return value is the same either way.
    if ((p1Begin == p1End) || (p2Begin == p2End))
    {
        return p1Begin;
    }

    // Test for a pattern of length 1.
    if ((p2Begin + 1) == p2End)
    {
        return WStringFind(p1Begin, p1End, *p2Begin);
    }

    // General case.
    const wchar_t* pTemp;
    const wchar_t* pTemp1 = (p2Begin + 1);
    const wchar_t* pCurrent = p1Begin;

    while (p1Begin != p1End)
    {
        p1Begin = WStringFind(p1Begin, p1End, *p2Begin);
        if (p1Begin == p1End)
        {
            return p1End;
        }

        pTemp = pTemp1;
        pCurrent = p1Begin;
        if (++pCurrent == p1End)
        {
            return p1End;
        }

        while (*pCurrent == *pTemp)
        {
            if (++pTemp == p2End)
            {
                return p1Begin;
            }
            if (++pCurrent == p1End)
            {
                return p1End;
            }
        }

        ++p1Begin;
    }

    return p1Begin;
}

/**
 WStringRSearch
 Specialized wchar_t version of STL find_end() function (which really is a reverse search function).
 Purpose: find last instance of p2 within p1. Return p1End if not found or if either string is zero length.
*/
// 0x833BFB28
#line 2821
const wchar_t* WString::WStringRSearch(const wchar_t* p1Begin, const wchar_t* p1End, const wchar_t* p2Begin, const wchar_t* p2End)
{
    // Test for zero length strings, in which case we have a match or a failure,
    // but the return value is the same either way.
    if ((p1Begin == p1End) || (p2Begin == p2End))
        return p1Begin;

    // Test for a pattern of length 1.
    if ((p2Begin + 1) == p2End)
        return WStringFindEnd(p1Begin, p1End, *p2Begin);

    // Test for search string length being longer than string length.
    if ((p2End - p2Begin) > (p1End - p1Begin))
        return p1End;

    // General case.
    const wchar_t* pSearchEnd = ((p1End - (p2End - p2Begin)) + 1);
    const wchar_t* pCurrent1;
    const wchar_t* pCurrent2;

    while (pSearchEnd != p1Begin)
    {
        // Search for the last occurrence of *p2Begin.
        pCurrent1 = WStringFindEnd(p1Begin, pSearchEnd, *p2Begin);
        if (pCurrent1 == pSearchEnd) // If the first char of p2 wasn't found,
            return p1End;            // then we immediately have failure.

        // In this case, *pTemp == *p2Begin. So compare the rest.
        pCurrent2 = p2Begin;
        while (*pCurrent1++ == *pCurrent2++)
        {
            if (pCurrent2 == p2End)
                return pCurrent1 - (p2End - p2Begin);
        }

        // A smarter algorithm might know to subtract more than just one,
        // but in most cases it won't make much difference anyway.
        --pSearchEnd;
    }

    return p1End;
}

/**
 WStringFindFirstOf
 Specialized wchar_t version of STL find_first_of() function.
 This function is much like the C runtime strtok function, except the strings aren't null-terminated.
*/
// 0x833BFC68
#line 2870
const wchar_t* WString::WStringFindFirstOf(const wchar_t* p1Begin, const wchar_t* p1End, const wchar_t* p2Begin, const wchar_t* p2End)
{
    for ( ; p1Begin != p1End; ++p1Begin)
    {
        for (const wchar_t* pTemp = p2Begin; pTemp != p2End; ++pTemp)
        {
            if (*p1Begin == *pTemp)
                return p1Begin;
        }
    }
    return p1End;
}

/**
 WStringRFindFirstOf
 Specialized wchar_t version of STL find_first_of() function in reverse.
 This function is much like the C runtime strtok function, except the strings aren't null-terminated.
*/
// 0x833BFCB0
#line 2889
const wchar_t* WString::WStringRFindFirstOf(const wchar_t* p1RBegin, const wchar_t* p1REnd, const wchar_t* p2Begin, const wchar_t* p2End)
{
    for ( ; p1RBegin != p1REnd; --p1RBegin)
    {
        for (const wchar_t* pTemp = p2Begin; pTemp != p2End; ++pTemp)
        {
            if (*(p1RBegin-1) == *pTemp)
                return p1RBegin;
        }
    }
    return p1REnd;
}

/**
 WStringFindFirstNotOf
 Specialized wchar_t version of STL find_first_not_of() function.
*/
// 0x833BFCF8
#line 2908
const wchar_t* WString::WStringFindFirstNotOf(const wchar_t* p1Begin, const wchar_t* p1End, const wchar_t* p2Begin, const wchar_t* p2End)
{
    for( ; p1Begin != p1End; ++p1Begin)
    {
        const wchar_t* pTemp;
        for(pTemp = p2Begin; pTemp != p2End; ++pTemp)
        {
            if (*p1Begin == *pTemp)
                break;
        }
        if (pTemp == p2End)
            return p1Begin;
    }
    return p1End;
}

/**
 WStringRFindFirstNotOf
 Specialized wchar_t version of STL find_first_not_of() function in reverse.
*/
// 0x833BFD48
#line 2929
const wchar_t* WString::WStringRFindFirstNotOf(const wchar_t* p1RBegin, const wchar_t* p1REnd, const wchar_t* p2Begin, const wchar_t* p2End)
{
    for( ; p1RBegin != p1REnd; --p1RBegin)
    {
        const wchar_t* pTemp;
        for(pTemp = p2Begin; pTemp != p2End; ++pTemp)
        {
            if (*(p1RBegin-1) == *pTemp)
                break;
        }
        if (pTemp == p2End)
            return p1RBegin;
    }
    return p1REnd;
}
namespace rw {
namespace core {
/**
 Appends the parameters together and creates a new string with the result

 \param x The first string
 \param y The second string
 \return The new string
*/
// 0x833CF468
#line 2952
WString operator+(const WString& x, const WString& y)
{
#if GCCOPTIMIZE // defined to 0: GCC 2.x mishandles the temporary tag object
    // !defined(__GNUC__) || (__GNUC__ >= 3)
    WString result(WString::CtorDoNotInitialize(), x.GetLength() + y.GetLength());
#else
    WString::CtorDoNotInitialize temp;
    WString result(temp, x.GetLength() + y.GetLength());
#endif
    result.Append(x);
    result.Append(y);
    return result;
}
/**
 Appends the parameters together and creates a new string with the result

 \param s The first character buffer
 \param y The second string
 \return The new string
*/
// 0x833CF568
#line 2973
WString operator+(const wchar_t* s, const WString& y)
{
    const unsigned int n = rw::core::stdc::WStringLength(s);
#if GCCOPTIMIZE // defined to 0: GCC 2.x mishandles the temporary tag object
    // !defined(__GNUC__) || (__GNUC__ >= 3)
    WString result(WString::CtorDoNotInitialize(), n + y.GetLength());
#else
    WString::CtorDoNotInitialize temp;
    WString result(temp, n + y.GetLength());
#endif
    result.Append(s, s + n);
    result.Append(y);
    return result;
}
/**
 Appends the parameters together and creates a new string with the result

 \param c The first character
 \param y The second string
 \return The new string
*/
// 0x833CF620
#line 2995
WString operator+(wchar_t c, const WString& y)
{
#if GCCOPTIMIZE // defined to 0: GCC 2.x mishandles the temporary tag object
    // !defined(__GNUC__) || (__GNUC__ >= 3)
    WString result(WString::CtorDoNotInitialize(), 1 + y.GetLength());
#else
    WString::CtorDoNotInitialize temp;
    WString result(temp, 1 + y.GetLength());
#endif
    result.PushOnBack(c);
    result.Append(y);
    return result;
}
/**
 Appends the parameters together and creates a new string with the result

 \param x The first string
 \param p The second character buffer
 \return The new string
*/
// 0x833CF6C0
#line 3016
WString operator+(const WString& x, const wchar_t* p)
{
    const unsigned int n = rw::core::stdc::WStringLength(p);
#if GCCOPTIMIZE // defined to 0: GCC 2.x mishandles the temporary tag object
    // !defined(__GNUC__) || (__GNUC__ >= 3)
    WString result(WString::CtorDoNotInitialize(), x.GetLength() + n);
#else
    WString::CtorDoNotInitialize temp;
    WString result(temp, x.GetLength() + n);
#endif
    result.Append(x);
    result.Append(p, p + n);
    return result;
}
/**
 Appends the parameters together and creates a new string with the result

 \param x The first string
 \param c The second character
 \return The new string
*/
// 0x833CF778
#line 3038
WString operator+(const WString& x, const wchar_t c)
{
#if GCCOPTIMIZE // defined to 0: GCC 2.x mishandles the temporary tag object
    // !defined(__GNUC__) || (__GNUC__ >= 3)
    WString result(WString::CtorDoNotInitialize(), x.GetLength() + 1);
#else
    WString::CtorDoNotInitialize temp;
    WString result(temp, x.GetLength() + 1);
#endif
    result.Append(x);
    result.PushOnBack(c);
    return result;
}

} // namespace core
} // namespace rw
