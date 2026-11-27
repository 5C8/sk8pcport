// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::String implementation: strings whose storage, length and capacity are kept by an
/// IStringAllocator (so ref-counted, constant and fixed strings share one implementation).
#include "rw/core/string/string.h"
#include "rw/core/debug/debug.h"
#include "rw/core/hash/hash.h"
#include "rw/core/stdc/string.h"
#include "rw/core/stdc/util.h"
#include <ctype.h>      // toupper, tolower
#define GCCOPTIMIZE 0   // 1 would construct operator+'s results from a temporary tag
using namespace rw::core;

// (Not const: it gets assigned to the non-const strings of this module.)
char *String::mEmpty = const_cast<char *>("");

IStringAllocator *String::mDefaultAllocator = NULL;
// RW_STRING_INITIAL_CAPACITY
// As of this writing, this must be > 0.
const unsigned int RW_STRING_INITIAL_CAPACITY = 8;
const unsigned int RW_STRING_MAX_CAPACITY = 1000000;

// Data the generator put in this file, by RenderWare home:
//   RWHASH32_INIT, RWHASH64_INIT (the FNV-1 hash seeds): hash/rwhash.cpp, defined there.
//   gDebugPrintAssertCallback (the debug assert hook): debug/rwdebug.cpp, defined there.
//   rwHashContainerAssertOnHalfFull: hash/rwhashcontainer.cpp, which this tree does not
//   have, so it is still defined here.
namespace rw
{

/**
A state variable used to assert on the first time the hash table reaches 50% capacity
(the hash containers of rw/core/hash/hashcontainer.h clear it after asserting once).
*/
unsigned int rwHashContainerAssertOnHalfFull = 1;

} // namespace rw


/**
utility function to verify if a character is UTF8
*/
// 0x833BCAD0
inline bool UTF8_IsValid(const int iCharacter)
{
    if (iCharacter > 0x10FFFF)
    {
        return false;
    }
    return true;
}
/**
 CharStringUninitializedCopy
 This is similar to STL's uninitialized_copy but can make the
 assumption that CharType variables don't need to be constructed,
 but merely assigned.
*/
// 0x833BCAF0
inline char* CharStringUninitializedCopy(char* pDestination, const char* pSource, unsigned int n)
{
   rw::core::stdc::MemMove(pDestination, pSource, n);
   return pDestination + n;
}
/**
 CharStringUninitializedFillN
 This is similar to STL's uninitialized_fill_n but can make the assumption that
 CharType variables don't need to be constructed, but merely assigned.
*/
// 0x833BCB30
inline char* CharStringUninitializedFillN(char* pDestination, unsigned int n, char c)
{
    rw::core::stdc::MemFill8(pDestination, static_cast<unsigned char>(c), n);
    return pDestination + n;
}
/**
 Constructor for the String class
*/
// 0x833C3150
String::String()
: mAllocator(mDefaultAllocator), mString(mEmpty)
{
    // The default allocator (SetDefaultAllocator) must have been set.
    rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
}
/**
 Constructor for the String class
 \param a The string allocator to use for this string
*/
// 0x833C31F0
String::String(IStringAllocator *a)
: mAllocator(a), mString(mEmpty)
{
    // Without an allocator, the string takes the default one.
    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
    }
}
/**
 Constructor for the String class

 \param p Pointer to a buffer to use for this string
 \param a The string allocator to use for this string
*/
// 0x833C32A0
String::String(CtorBuffer, char* p, IStringAllocator *a)
: mAllocator(a), mString(p)
{
    // Without an allocator, the string takes the default one.
    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
    }
}
/**
 Constructor for the String class

 \param s A source string to copy into this string
*/
// 0x833CB6D8
String::String(const String& s)
: mAllocator(mDefaultAllocator), mString(mEmpty)
{
    // The default allocator (SetDefaultAllocator) must have been set.
    rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));

    RangeInitialize(s.GetPointer(), s.GetLength());
}
/**
 Constructor for the String class

 \param s A source string to copy into this string
 \param a The string allocator to use for this string
*/
// 0x833CB7B0
String::String(const String& s, IStringAllocator *a)
: mAllocator(a), mString(mEmpty)
{
    // Without an allocator, the string takes the default one.
    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
    }

    RangeInitialize(s.GetPointer(), s.GetLength());
}
/**
 Constructor for the String class

 \param s A source string to copy into this string
 \param pos The start of the portion to copy
 \param n The size of the portion to copy
*/
// 0x833CB890
String::String(const String& s, unsigned int pos, unsigned int n)
: mAllocator(mDefaultAllocator), mString(mEmpty)
{
    // The default allocator (SetDefaultAllocator) must have been set.
    rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
    rwASSERTM(pos <= s.mAllocator->GetLength(s.mString),
        ("String::String called with a start position in the source string that is out of range"));

    RangeInitialize(s.GetPointer() + pos, rw::core::stdc::Min(n, static_cast<unsigned int>(s.mAllocator->GetLength(s.mString) - pos)));

}
/**
 Constructor for the String class
 \param s A source string to copy into this string
 \param pos The start of the portion to copy
 \param n The size of the portion to copy
 \param a The string allocator to use for this string
*/
// 0x833CB9D8
String::String(const String& s, unsigned int pos, unsigned int n, IStringAllocator *a)
: mAllocator(a), mString(mEmpty)
{
    // Without an allocator, the string takes the default one.
    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
    }

    rwASSERTM(pos <= s.mAllocator->GetLength(s.mString),
        ("String::String called with a start position in the source string that is out of range"));

    RangeInitialize(s.GetPointer() + pos, rw::core::stdc::Min(n, s.mAllocator->GetLength(s.mString) - pos));

}
/**
 Constructor for the String class
 \param p A char buffer to copy into this string
 \param n The number of characters to use from the char buffer
*/
// 0x833CBB28
String::String(const char* p, unsigned int n)
: mAllocator(mDefaultAllocator), mString(mEmpty)
{
    // The default allocator (SetDefaultAllocator) must have been set.
    rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
    rwASSERTM(p != 0, ("String::String called with an invalid buffer"));

    RangeInitialize(p, n);
}
/**
 Constructor for the String class

 \param p A char buffer to copy into this string
 \param n The number of characters to use from the char buffer
 \param a The string allocator to use for this string
*/
// 0x833CBC28
String::String(const char* p, unsigned int n, IStringAllocator *a)
: mAllocator(a), mString(mEmpty)
{
    // The allocator must be given: this one does not fall back to the default allocator.
    rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
    rwASSERTM(p != 0, ("String::String called with an invalid buffer"));

    RangeInitialize(p, n);
}
/**
 Constructor for the String class

 \param p A char buffer to copy into this string
*/
// 0x833CBD18
String::String(const char* p)
: mAllocator(mDefaultAllocator), mString(mEmpty)
{
    // The default allocator (SetDefaultAllocator) must have been set.
    rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
    rwASSERTM(p != 0, ("String::String called with an invalid buffer"));

    RangeInitialize(p, rw::core::stdc::StringLength(p));
}
/**
 Constructor for the String class

 \param p A char buffer to copy into this string
 \param a The string allocator to use for this string
*/
// 0x833CBE18
String::String(const char* p, IStringAllocator *a)
: mAllocator(a), mString(mEmpty)
{
    // The buffer is checked before the allocator is chosen.
    rwASSERTM(p != 0, ("String::String called with an invalid buffer"));

    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
    }
    RangeInitialize(p, rw::core::stdc::StringLength(p));
}
/**
 Constructor for the String class

 \param n The number of character to initialize the string to
 \param c A character to use
*/
// 0x833CBF28
String::String(unsigned int n, char c)
: mAllocator(mDefaultAllocator), mString(mEmpty)
{
    // The default allocator (SetDefaultAllocator) must have been set.
    rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
    SizeInitialize(n, c);
}
/**
 Constructor for the String class

 \param n The number of character to initialize the string to
 \param c A character to use
 \param a The string allocator to use for this string
*/
// 0x833CBFD0
String::String(unsigned int n, char c, IStringAllocator *a)
: mAllocator(a), mString(mEmpty)
{
    // Without an allocator, the string takes the default one.
    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
    }
    SizeInitialize(n, c);
}
/**
 Constructor for the String class

 \param pBegin The start of a string to copy
 \param pEnd The end of the string
*/
// 0x833CC088
String::String(const char* pBegin, const char* pEnd)
: mAllocator(mDefaultAllocator), mString(mEmpty)
{
    // The default allocator (SetDefaultAllocator) must have been set.
    rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));

    RangeInitialize(pBegin, static_cast<unsigned int>(pEnd - pBegin));
}
/**
 Constructor for the String class

 \param pBegin The start of a string to copy
 \param pEnd The end of the string
 \param a The string allocator to use for this string
*/
// 0x833CC130
String::String(const char* pBegin, const char* pEnd, IStringAllocator *a)
: mAllocator(a), mString(mEmpty)
{
    // Without an allocator, the string takes the default one.
    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
    }
    RangeInitialize(pBegin, static_cast<unsigned int>(pEnd - pBegin));
}
/**
 Constructor for the String class

 \param n The size of space to reserve
*/
// 0x833C3348
String::String(CtorDoNotInitialize, unsigned int n)
: mAllocator(mDefaultAllocator), mString(mEmpty)
{
    // Room for n characters and the terminator; the string is left empty.
    rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
    rwASSERTM(n <= GetMaxSize(),
        ("String::String called with a space to reserve size that is larger than size_t - 2"));

    mString = mAllocator->Allocate(n+1);
    mAllocator->SetLength(mString, 0);
}
/**
 Constructor for the String class

 \param n The size of space to reserve
 \param a The string allocator to use for this string
*/
// 0x833C3470
String::String(CtorDoNotInitialize, unsigned int n, IStringAllocator *a)
: mAllocator(a), mString(mEmpty)
{
    // Room for n characters and the terminator; the string is left empty.
    rwASSERTM(n <= GetMaxSize(),
        ("String::String called with a space to reserve size that is larger than size_t - 2"));

    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
    }
    mString = mAllocator->Allocate(n+1);
    mAllocator->SetLength(mString, 0);
}
/**
 Constructor for the String class
 The string is formatted as by Sprintf.

 \param pFormat The sprintf style format string
 \param ... The sprintf parameters
*/
// 0x833CC1E8
String::String(CtorSprintf, const char* pFormat, ...)
: mAllocator(mDefaultAllocator), mString(mEmpty)
{
    // Room for the format string to start with; Sprintf_va_list grows it as needed.
    rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));

    mString = mAllocator->Allocate(rw::core::stdc::StringLength(pFormat) + 1); // We'll need at least this much.

    va_list arguments;
    va_start(arguments, pFormat);
    Sprintf_va_list(pFormat, arguments);
    va_end(arguments);
}
/**
 Constructor for the String class
 The string is formatted as by Sprintf.

 \param a The string allocator to use for this string
 \param pFormat The sprintf style format string
 \param ... The sprintf parameters
*/
// 0x833CC2E0
String::String(CtorSprintf, IStringAllocator *a, const char* pFormat, ...)
: mAllocator(a), mString(mEmpty)
{
    // Room for the format string to start with; Sprintf_va_list grows it as needed.
    if (mAllocator == NULL)
    {
        mAllocator = mDefaultAllocator;
        rwASSERTM(mAllocator != 0, ("String::String mAllocator is NULL"));
    }

    mString = mAllocator->Allocate(rw::core::stdc::StringLength(pFormat) + 1); // We'll need at least this much.

    va_list arguments;
    va_start(arguments, pFormat);
    Sprintf_va_list(pFormat, arguments);
    va_end(arguments);
}

// 0x833BCB78
void String::PreDerivedDtorBaseCleanUp()
{
    mAllocator->Deallocate(mString);
    mString = NULL;
    mAllocator = NULL;
}

/**
Destructor for the String class

*/
// 0x833BCBC8
String::~String()
{
    if (mAllocator != NULL && mString != NULL)
    {
        PreDerivedDtorBaseCleanUp();
    }
}

/**
 Assignment operator
 \param s The source string to assign

 \return A reference to the destination string
*/
// 0x833D0370
String& String::operator=(const String& s)
{
    if (&s != this)
    {
        if (mAllocator->GetAllocatorType() == s.GetAllocator()->GetAllocatorType())
        {
            mAllocator->Assign(*this, &mString, s, s.mString);
        }
        else
        {
            Assign(s.mString, s.GetLength());
        }
    }
    return *this;
}
/**
 Assignment operator

 \param p The source character buffer to assign

 \return A reference to the destination string
*/
// 0x833D0450
String& String::operator=(const char* p)
{
    return Assign(p, rw::core::stdc::StringLength(p));
}
/**
 Assignment operator

 \param c The source character to assign

 \return A reference to the destination string
*/
// 0x833CC3E0
String& String::operator=(char c)
{
    return Assign(1, c);
}
/**
 Returns the capacity of the string

 \return The capacity of the string, does not include space for the NULL terminator
*/
// 0x833BCC28
unsigned int String::GetCapacity() const
{
    return mAllocator->GetCapacity(mString);
}
/**
 Returns the length of the current string

 \return The string length in bytes, does not include the NULL terminator
*/
// 0x833BCC48
unsigned int String::GetLength() const
{
    return mAllocator->GetLength(mString);
}
/**
 Returns if the string is empty

 \return true if the string is empty, false otherwise
*/
// 0x833BCC68
bool String::IsEmpty() const
{
    return *mString == '\0';
}
/**
 Sets the capacity of the string. This will not allow the capacity to shrink smaller than
 the current string length.

 \param n The size of the capacity to use, does not include the NULL terminator
*/
// 0x833C35A8
void String::SetCapacity(unsigned int n)
{
    // The capacity never drops below the length of the string.
    rwASSERTM(n <= GetMaxSize(),
        ("String::SetCapacity called with a space to reserve size that is larger than size_t - 2"));

    n = rw::core::stdc::Max(n, mAllocator->GetLength(mString)) + 1;

    if((n - 1) != mAllocator->GetCapacity(mString))  //If there is something to do...
    {
        char* pNewBegin = mAllocator->Allocate(n);
        char* pNewEnd   = pNewBegin;

        pNewEnd = CharStringUninitializedCopy(pNewBegin, mString, mAllocator->GetLength(mString));
        *pNewEnd = 0;

        unsigned int originalLength = mAllocator->GetLength(mString);

        mAllocator->Deallocate(mString);
        mString      = pNewBegin;
        mAllocator->SetLength(mString, originalLength);
    }
}
/**
Clears out the string contents
*/
// 0x833BCC80
void String::Clear()
{
    if (!IsEmpty())
    {
        mAllocator->Modify(&mString);
        *mString = 0;
        mAllocator->SetLength(mString, 0);
    }
}
/**
 Returns the character at the specified position
 (Same as GetAt.)

 \param n The index of the character to return

 \return The character
*/
// 0x833C3720
char String::operator[](unsigned int n) const
{
    // n must index a character of the string (not its terminator).
    rwASSERTM(n < mAllocator->GetLength(mString),
        ("String::operator[] called with an index out of range"));

    return mString[n];
}
/**
 Returns the character at the specified position
 \param n The index of the character to return

 \return The character
*/
// 0x833C37D0
char String::GetAt(unsigned int n) const
{
    // n must index a character of the string (not its terminator).
    rwASSERTM(n < mAllocator->GetLength(mString),
        ("String::GetAt called with an index out of range"));

    return mString[n];
}
/**
 Sets the character at the specified position to a new value
 \param n The index of the character to set
 \param c The character to set
*/
// 0x833C3880
void String::SetAt(unsigned int n, char c)
{
    // n must index a character of the string (not its terminator).
    rwASSERTM(n < mAllocator->GetLength(mString),
        ("String::SetAt called with an index out of range"));

    mAllocator->Modify(&mString);
    mString[n] = c;
    if (c == '\0')
    {
        mAllocator->SetLength(mString, n);
    }
}
/**
 Appends the parameters to the current string

 \param s The source string to append

 \return A reference to the new string
*/
// 0x833D04A8
String& String::operator+=(const String& s)
{
    mAllocator->Modify(&mString);
    return Append(s.GetPointer(), s.mAllocator->GetLength(s.mString));
}
/**
 Appends the parameters to the current string

 \param p The source character buffer to append

 \return A reference to the new string
*/
// 0x833D0530
String& String::operator+=(const char* p)
{
    mAllocator->Modify(&mString);
    return Append(p, rw::core::stdc::StringLength(p));
}
/**
 Appends the parameters to the current string

 \param c The source character to append

 \return A reference to the new string
*/
// 0x833CC3F0
String& String::operator+=(char c)
{
    PushOnBack(c);
    return *this;
}
/**
 Appends the parameters to the current string

 \param s The source string to append

 \return A reference to the new string
*/
// 0x833CC420
String& String::Append(const String& s)
{
    mAllocator->Modify(&mString);
    return Append(s.mString, s.mString + s.mAllocator->GetLength(s.mString));
}
/**
 Appends the parameters to the current string

 \param s The source string to append
 \param pos The start position in the source string
 \param n The number of characters from the source string

 \return A reference to the new string
*/
// 0x833CC480
String& String::Append(const String& s, unsigned int pos, unsigned int n)
{
    // pos is a position in the source string; n is clipped to its end.
    unsigned int len = s.mAllocator->GetLength(s.mString);

    rwASSERTM(pos <= len,
        ("String::Append called with a start position in the source string that is out of range"));

    mAllocator->Modify(&mString);

    return Append(s.mString + pos, s.mString + pos + rw::core::stdc::Min(n, len - pos));
}
/**
 Appends the parameters to the current string
 \param p The source character buffer to append
 \param n The number of characters from the source buffer
 \return A reference to the new string
*/
// 0x833CC560
String& String::Append(const char* p, unsigned int n)
{
    mAllocator->Modify(&mString);
    return Append(p, p + n);
}
/**
 Appends the parameters to the current string

 \param p The source character buffer to append

 \return A reference to the new string
*/
// 0x833CC5A8
String& String::Append(const char* p)
{
    mAllocator->Modify(&mString);
    return Append(p, p + rw::core::stdc::StringLength(p));
}
/**
 Appends the parameters to the current string

 \param n The number of characters to append
 \param c The character to append

 \return A reference to the new string
*/
// 0x833C3960
String& String::Append(unsigned int n, char c)
{
    const unsigned int s = mAllocator->GetLength(mString);

    rwASSERTM((n <= GetMaxSize()) || (s <= (GetMaxSize() - n)),
        ("String::Append size param or destination string cannot exceed size_t - 2"));

    if (n > 0)
    {
        mAllocator->Modify(&mString);
    }

    if ((s + n) > mAllocator->GetCapacity(mString))
    {

        SetCapacity(s + rw::core::stdc::Max(s, n));

    }

    if (n > 0)
    {
        CharStringUninitializedFillN(mString + mAllocator->GetLength(mString), n, c);
        mString[s+n] = '\0';
        mAllocator->SetLength(mString, s+n);
    }
    return *this;
}
/**
 Appends the parameters to the current string
 \param pBegin The start of the source string to append
 \param pEnd The end of the source string to append
 \return A reference to the new string
*/
// 0x833C3AD0
String& String::Append(const char* pBegin, const char* pEnd)
{
    // Appending nothing leaves the string (and the allocator's copy of it) untouched.
    if (pBegin != pEnd)
    {
        mAllocator->Modify(&mString);
        const unsigned int nOldSize(mAllocator->GetLength(mString));
        const unsigned int n(static_cast<unsigned int>(pEnd - pBegin));

        rwASSERTM((n <= GetMaxSize()) || (nOldSize < (GetMaxSize() - n)),
            ("String::Append source string or destination string cannot exceed size_t - 2"));

        if ((nOldSize + n) > mAllocator->GetCapacity(mString))
        {

            const unsigned int nLength = nOldSize + rw::core::stdc::Max(nOldSize, n) + 1;

            char *pNewBegin = mAllocator->Allocate(nLength);
            char *pNewEnd   = pNewBegin;

            pNewEnd = CharStringUninitializedCopy(pNewBegin, mString, nOldSize);
            pNewEnd = CharStringUninitializedCopy(pNewEnd, pBegin,  n);
            *pNewEnd = 0;
            mAllocator->Deallocate(mString);
            mString      = pNewBegin;
            mAllocator->SetLength(mString, static_cast<unsigned int>(pNewEnd - mString));
        }
        else
        {
            char *mpEnd = mString + nOldSize;
            CharStringUninitializedCopy(mpEnd, pBegin, n);
            mString[nOldSize + n] = 0;
            mAllocator->SetLength(mString, nOldSize + n);
        }
    }
    return *this;
}
/**
 Appends the character to the end of the string
 \param c The source string to append
*/
// 0x833C3C88
void String::PushOnBack(char c)
{
    mAllocator->Modify(&mString);
    const unsigned int s = mAllocator->GetLength(mString);
    if ((s + 1) > mAllocator->GetCapacity(mString))
    {
        SetCapacity(s + rw::core::stdc::Max(s, static_cast<unsigned int>(1)));
    }
    mString[s] = c;
    mString[s+1] = 0;
    mAllocator->SetLength(mString, s+1);
}

/**
Removes the last character from the end of the string

*/
// 0x833BCD08
void String::PopFromBack()
{
    mAllocator->Modify(&mString);
    const unsigned int s = mAllocator->GetLength(mString);
    mString[s-1] = 0;
    mAllocator->SetLength(mString, s-1);
}
/**
 Assigns the current string based on the parameters
 Strings of the same allocator type let the allocator assign (e.g. share a ref-counted buffer).

 \param s The source string to assign

 \return A reference to the destination string
*/
// 0x833CC610
String& String::Assign(const String& s)
{
    mAllocator->Modify(&mString);
    if (mAllocator->GetAllocatorType() == s.mAllocator->GetAllocatorType())
    {
        mAllocator->Assign(*this, &mString, s, s.mString);
        return *this;
    }
    else
    {
        return Assign(s.mString, s.mString + s.mAllocator->GetLength(s.mString));
    }
}
/**
 Assigns the current string based on the parameters

 \param s The source string to assign
 \param pos The starting position in the string
 \param n The number of characters to copy

 \return A reference to the destination string
*/
// 0x833CC6E0
String& String::Assign(const String& s, unsigned int pos, unsigned int n)
{
    // pos is a position in the source string; n is clipped to its end.
    rwASSERTM(pos <= s.mAllocator->GetLength(s.mString),
        ("String::Assign called with a start position in the source string that is out of range"));

    mAllocator->Modify(&mString);
    return Assign(s.mString + pos, s.mString + pos + rw::core::stdc::Min(n, s.mAllocator->GetLength(s.mString) - pos));
}
/**
 Assigns the current string based on the parameters
 \param p The source character bugger to assign
 \param n The number of characters to copy

 \return A reference to the destination string
*/
// 0x833CC7D0
String& String::Assign(const char* p, unsigned int n)
{
    mAllocator->Modify(&mString);
    return Assign(p, p + n);
}
/**
 Assigns the current string based on the parameters

 \param p The source character bugger to assign

 \return A reference to the destination string
*/
// 0x833CC818
String& String::Assign(const char* p)
{
    mAllocator->Modify(&mString);
    return Assign(p, p + rw::core::stdc::StringLength(p));
}
/**
 Assigns the current string based on the parameters

 \param n The number of characters to assign
 \param c The character to assign

 \return A reference to the destination string
*/
// 0x833C3D58
String& String::Assign(unsigned int n, char c)
{
    mAllocator->Modify(&mString);
    const unsigned int s = mAllocator->GetLength(mString);
    if (n <= mAllocator->GetCapacity(mString))
    {
        rw::core::stdc::MemFill8(mString, static_cast<unsigned char>(c), n);
        Erase(mString + n, mString + s);
    }
    else
    {
        rw::core::stdc::MemFill8(mString, static_cast<unsigned char>(c), s);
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
// 0x833C3E20
String& String::Assign(const char* pBegin, const char* pEnd)
{
    mAllocator->Modify(&mString);
    const unsigned int n = static_cast<unsigned int>(pEnd - pBegin);
    unsigned int len = mAllocator->GetLength(mString);
    if (static_cast<unsigned int>(n) <= len)
    {
        rw::core::stdc::MemCopy(mString, pBegin, n );
        Erase(mString + n, mString + len);
    }
    else
    {
        rw::core::stdc::MemCopy(mString, pBegin, len);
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
// 0x833C3ED0
String& String::Insert(unsigned int pos, const String& s)
{
    // pos may be the length of the string (insert at the end).
    rwASSERTM(pos <= mAllocator->GetLength(mString),
        ("String::Insert called with a start position in the current string that is out of range"));
    rwASSERTM(mAllocator->GetLength(mString) <= (GetMaxSize() - s.mAllocator->GetLength(s.mString)),
        ("String::Insert destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mString);
    Insert(mString + pos, s.mString, s.mString + s.mAllocator->GetLength(s.mString));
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
// 0x833C4040
String& String::Insert(unsigned int pos, const String& s, unsigned int beg, unsigned int n)
{
    // pos may be the length of the string (insert at the end).
    rwASSERTM((pos <= mAllocator->GetLength(mString)) || (beg <= s.mAllocator->GetLength(s.mString)),
        ("String::Insert position in current string, or start location in source string is out of range"));

    unsigned int nLength = rw::core::stdc::Min(n, s.mAllocator->GetLength(s.mString) - beg);

    rwASSERTM(mAllocator->GetLength(mString) <= (GetMaxSize() - nLength),
        ("String::Insert destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mString);
    Insert(mString + pos, s.mString + beg, s.mString + beg + nLength);
    return *this;
}
/**
 Inserts the parameters into the current string
 \param pos Position in the current string
 \param p The character buffer to insert
 \param n The number of characters in the source buffer

 \return A reference to the destination string
*/
// 0x833C41D0
String& String::Insert(unsigned int pos, const char* p, unsigned int n)
{
    // pos may be the length of the string (insert at the end).
    rwASSERTM(pos <= mAllocator->GetLength(mString),
        ("String::Insert position in current string is out of range"));

    rwASSERTM(mAllocator->GetLength(mString) <= (GetMaxSize() - n),
        ("String::Insert destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mString);
    Insert(mString + pos, p, p + n);
    return *this;
}
/**
 Inserts the parameters into the current string
 \param pos Position in the current string
 \param p The character buffer to insert

 \return A reference to the destination string
*/
// 0x833C4310
String& String::Insert(unsigned int pos, const char* p)
{
    // pos may be the length of the string (insert at the end).
    rwASSERTM(pos <= mAllocator->GetLength(mString),
        ("String::Insert position in current string is out of range"));

    unsigned int nLength = rw::core::stdc::StringLength(p);

    rwASSERTM(mAllocator->GetLength(mString) <= (GetMaxSize() - nLength),
        ("String::Insert destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mString);
    Insert(mString + pos, p, p + nLength);
    return *this;
}
/**
 Inserts the parameters into the current string
 \param pos Position in the current string
 \param n The number of characters to insert
 \param c The character to insert

 \return A reference to the destination string
*/
// 0x833BCD98
String& String::Insert(unsigned int pos, unsigned int n, char c)
{
    if (n != 0)
    {
        mAllocator->Modify(&mString);

        char *p = mString + pos;
        const unsigned int len = mAllocator->GetLength(mString);
        char *mpEnd = mString + len;
        if ((mAllocator->GetCapacity(mString) - len) >= (n + 1))
        {
            const unsigned int nElementsAfter = static_cast<unsigned int>(mpEnd - p);
            const char *pOldEnd = mpEnd;

            if (nElementsAfter >= n)
            {
                CharStringUninitializedCopy(mpEnd + 1, (mpEnd - n) + 1, n);
                mpEnd += n;
                rw::core::stdc::MemMove(p + n, p, (nElementsAfter - n) + 1);
                rw::core::stdc::MemFill8(p, static_cast<unsigned char>(c), n);
            }
            else
            {
                CharStringUninitializedFillN(mpEnd + 1, (n - nElementsAfter) - 1, c);
                mpEnd += n - nElementsAfter;
                // Move the tail (with its terminator) behind the new characters.
                CharStringUninitializedCopy(mpEnd, p, static_cast<unsigned int>((pOldEnd + 1) - p));
                mpEnd += nElementsAfter;

                rw::core::stdc::MemFill8(p, static_cast<unsigned char>(c), nElementsAfter + 1);
            }
            mAllocator->SetLength(mString, static_cast<unsigned int>(mpEnd - mString));
        }
        else
        {
            const unsigned int nOldSize = mAllocator->GetLength(mString);

            const unsigned int nLength = nOldSize + rw::core::stdc::Max(nOldSize, n) + 1;

            char *pNewBegin = mAllocator->Allocate(nLength);
            char *pNewEnd   = pNewBegin;

            pNewEnd = CharStringUninitializedCopy(pNewBegin, mString, static_cast<unsigned int>(p - mString));
            pNewEnd = CharStringUninitializedFillN(pNewEnd, n, c);
            pNewEnd = CharStringUninitializedCopy(pNewEnd, p, static_cast<unsigned int>(mpEnd - p));
            *pNewEnd = 0;

            mAllocator->Deallocate(mString);
            mString      = pNewBegin;
            mAllocator->SetLength(mString, static_cast<unsigned int>(pNewEnd - mString));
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
// 0x833BCF90
void String::Insert(char *p, const char* pBegin, const char* pEnd)
{
    const unsigned int n = static_cast<unsigned int>(pEnd - pBegin);

    if (n != 0)
    {
        mAllocator->Modify(&mString);

        const unsigned int len = mAllocator->GetLength(mString);
        char *mpEnd = mString + len;
        if (((mAllocator->GetCapacity(mString) - len) >= (n + 1)) && ((pBegin > mpEnd) || (pEnd < mString))) // If we don't need to reallocate...
        {
            const unsigned int nElementsAfter = static_cast<unsigned int>(mpEnd - p);
            const char *pOldEnd = mpEnd;

            if (nElementsAfter >= n) // If the newly inserted characters entirely fit within the size of the original string...
            {
                rw::core::stdc::MemMove(mpEnd + 1, (mpEnd - n) + 1, n);
                mpEnd += n;
                rw::core::stdc::MemMove(p + n, p, ((nElementsAfter - n) + 1));
                rw::core::stdc::MemCopy(p, pBegin, static_cast<unsigned int>(pEnd - pBegin));
            }
            else
            {
                const char* pMid = pBegin;

                pMid += (nElementsAfter + 1);
                rw::core::stdc::MemMove(mpEnd + 1, pMid, static_cast<unsigned int>(pEnd - pMid));
                mpEnd += n - nElementsAfter;
                // Move the tail (with its terminator) behind the new characters.
                rw::core::stdc::MemMove(mpEnd, p, static_cast<unsigned int>((pOldEnd - p) + 1));
                mpEnd += nElementsAfter;

                rw::core::stdc::MemCopy(p, pBegin, static_cast<unsigned int>(pMid - pBegin));
            }
            mAllocator->SetLength(mString, static_cast<unsigned int>(mpEnd - mString));
        }
        else // Else we need to reallocate to implement this.
        {
            const unsigned int nOldSize = len;

            const unsigned int nLength  = nOldSize + rw::core::stdc::Max(nOldSize, static_cast<unsigned int>(n)) + 1; // We grow the capacity by an amount possibly greater than needed.

            char *pNewBegin       = mAllocator->Allocate(nLength);
            char *pNewEnd         = pNewBegin;

            pNewEnd = CharStringUninitializedCopy(pNewBegin, mString, static_cast<unsigned int>(p - mString));
            pNewEnd = CharStringUninitializedCopy(pNewEnd,   pBegin,  static_cast<unsigned int>(pEnd - pBegin));
            pNewEnd = CharStringUninitializedCopy(pNewEnd,   p,       static_cast<unsigned int>(mpEnd - p));
            *pNewEnd = 0;

            mAllocator->Deallocate(mString);
            mString      = pNewBegin;
            mAllocator->SetLength(mString, static_cast<unsigned int>(pNewEnd - mString));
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
// 0x833C4458
String& String::Erase(unsigned int pos, unsigned int n)
{
    // n is clipped to the end of the string.
    rwASSERTM(pos <= mAllocator->GetLength(mString),
        ("String::Erase position in current string is out of range"));

    mAllocator->Modify(&mString);

    Erase(mString + pos, mString + pos + rw::core::stdc::Min(n, mAllocator->GetLength(mString) - pos));
    return *this;
}
/**
 Erases a portion of the current string, the end of the string will be moved forward if a
 portion of the middle of the string is erased.
 \param pBegin The start of the string to erase
 \param pEnd The end of the string to erase
 \return A reference to the string
*/
// 0x833BD180
String& String::Erase(char *pBegin, const char *pEnd)
{
    if (pBegin != pEnd)
    {
        mAllocator->Modify(&mString);

        const char *mpEnd = mString + mAllocator->GetLength(mString);
        rw::core::stdc::MemMove(pBegin, pEnd, static_cast<unsigned int>((mpEnd - pEnd) + 1));
        const char *pNewEnd = (mpEnd - (pEnd - pBegin));
        mAllocator->SetLength(mString, static_cast<unsigned int>(pNewEnd - mString));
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
// 0x833C4550
String& String::Replace(unsigned int pos, unsigned int n, const String& s)
{
    // n1 is clipped to the end of the string.
    rwASSERTM(pos <= mAllocator->GetLength(mString),
        ("String::Replace position in current string is out of range"));

    const unsigned int nLength = rw::core::stdc::Min(n, mAllocator->GetLength(mString) - pos);

    rwASSERTM(mAllocator->GetLength(mString) <= (GetMaxSize() - nLength),
        ("String::Replace destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mString);
    return Replace(mString + pos, mString + pos + nLength, s.mString, s.mString + s.mAllocator->GetLength(s.mString));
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
// 0x833C46D8
String& String::Replace(unsigned int pos1, unsigned int n1, const String& s, unsigned int pos2, unsigned int n2)
{
    // n1 is clipped to the end of the string.
    rwASSERTM((pos1 <= mAllocator->GetLength(mString)) || (pos2 <= s.mAllocator->GetLength(s.mString)),
        ("String::Replace position in current string, or start location in source string is out of range"));

    const unsigned int nLength1 = rw::core::stdc::Min(n1, mAllocator->GetLength(mString)   - pos1);
    const unsigned int nLength2 = rw::core::stdc::Min(n2, s.mAllocator->GetLength(s.mString) - pos2);

    rwASSERTM((mAllocator->GetLength(mString) - nLength1) < (GetMaxSize() - nLength2),
        ("String::Replace destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mString);
    return Replace(mString + pos1, mString + pos1 + nLength1, s.mString + pos2, s.mString + pos2 + nLength2);
}
/**
 Replaces a portion of the current string with something new
 \param pos Position in the current string to replace
 \param n1 The number of characters to replace
 \param p The source character buffer
 \param n2 The number of characters from the source buffer

 \return A reference to the new string
*/
// 0x833C48A0
String& String::Replace(unsigned int pos, unsigned int n1, const char* p, unsigned int n2)
{
    // n1 is clipped to the end of the string.
    rwASSERTM(pos <= mAllocator->GetLength(mString),
        ("String::Replace position in current string is out of range"));

    const unsigned int nLength = rw::core::stdc::Min(n1, mAllocator->GetLength(mString) - pos);

    rwASSERTM((n2 <= GetMaxSize()) || ((mAllocator->GetLength(mString) - nLength) < (GetMaxSize() - n2)),
        ("String::Replace source string or destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mString);
    return Replace(mString + pos, mString + pos + nLength, p, p + n2);
}
/**
 Replaces a portion of the current string with something new
 \param pos Position in the current string to replace
 \param n1 The number of characters to replace
 \param p The source character buffer

 \return A reference to the new string
*/
// 0x833C4A20
String& String::Replace(unsigned int pos, unsigned int n1, const char* p)
{
    // n1 is clipped to the end of the string.
    rwASSERTM(pos <= mAllocator->GetLength(mString),
        ("String::Replace position in current string is out of range"));

    const unsigned int nLength = rw::core::stdc::Min(n1, mAllocator->GetLength(mString) - pos);

    rwASSERTM((rw::core::stdc::StringLength(p) <= GetMaxSize()) ||
        ((mAllocator->GetLength(mString) - nLength) < (GetMaxSize() - rw::core::stdc::StringLength(p))),
        ("String::Replace source string or destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mString);
    return Replace(mString + pos, mString + pos + nLength, p, p + rw::core::stdc::StringLength(p));
}
/**
 Replaces a portion of the current string with something new
 \param pos Position in the current string to replace
 \param n1 The number of characters to replace
 \param n2 The number of source characters to insert
 \param c The source character

 \return A reference to the new string
*/
// 0x833C4BB8
String& String::Replace(unsigned int pos, unsigned int n1, unsigned int n2, char c)
{
    // n1 is clipped to the end of the string.
    rwASSERTM(pos <= mAllocator->GetLength(mString),
        ("String::Replace position in current string is out of range"));

    const unsigned int nLength = rw::core::stdc::Min(n1, mAllocator->GetLength(mString) - pos);

    rwASSERTM((n2 <= GetMaxSize()) || ((mAllocator->GetLength(mString) - nLength) < (GetMaxSize() - n2)),
        ("String::Replace source string or destination string cannot exceed size_t - 2"));

    mAllocator->Modify(&mString);

    char       *pBegin = mString + pos;
    const char *pEnd = mString + pos + nLength;

    if(nLength >= n2)
    {
        rw::core::stdc::MemFill8(pBegin, static_cast<unsigned char>(c), n2);
        Erase(pBegin + n2, pEnd);
    }
    else
    {
        rw::core::stdc::MemFill8(pBegin, static_cast<unsigned char>(c), nLength);
        Insert(static_cast<unsigned int>(pEnd - mString), n2 - nLength, c);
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
// 0x833BD220
String& String::Replace(char *pBegin1, char *pEnd1, const char *pBegin2, const char *pEnd2)
{
    mAllocator->Modify(&mString);

    const unsigned int nLength1 = static_cast<unsigned int>(pEnd1 - pBegin1);
    const unsigned int nLength2 = static_cast<unsigned int>(pEnd2 - pBegin2);

    if (nLength1 >= nLength2) // If we have a non-expanding operation...
    {
        if ((pBegin2 > pEnd1) || (pEnd2 <= pBegin1))  // If we have a non-overlapping operation...
        {
            rw::core::stdc::MemCopy(pBegin1, pBegin2, static_cast<unsigned int>(pEnd2 - pBegin2));
        }
        else
        {
            rw::core::stdc::MemMove(pBegin1, pBegin2, static_cast<unsigned int>(pEnd2 - pBegin2));
        }
        Erase(pBegin1 + nLength2, pEnd1);
    }
    else // Else we are expanding.
    {
        if ((pBegin2 > pEnd1) || (pEnd2 <= pBegin1)) // If we have a non-overlapping operation...
        {
            const char* const pMid2 = pBegin2 + nLength1;

            if ((pEnd2 <= pBegin1) || (pBegin2 > pEnd1))
            {
                rw::core::stdc::MemCopy(pBegin1, pBegin2, static_cast<unsigned int>(pMid2 - pBegin2));
            }
            else
            {
                rw::core::stdc::MemMove(pBegin1, pBegin2, static_cast<unsigned int>(pMid2 - pBegin2));
            }
            Insert(pEnd1, pMid2, pEnd2);
        }
        else // else we have an overlapping operation.
        {
            // I can't think of any easy way of doing this without allocating temporary memory.
            const unsigned int nOldSize     = mAllocator->GetLength(mString);

            const unsigned int nNewCapacity = nOldSize + rw::core::stdc::Max(nOldSize, nLength2 - nLength1) + 1; // We grow the capacity by an amount possibly greater than needed.

            const char *mpEnd      = mString + nOldSize;
            char *pNewBegin        = mAllocator->Allocate(nNewCapacity);
            char *pNewEnd          = pNewBegin;

            pNewEnd = CharStringUninitializedCopy(pNewBegin, mString, static_cast<unsigned int>(pBegin1 - mString));
            pNewEnd = CharStringUninitializedCopy(pNewEnd,   pBegin2, static_cast<unsigned int>(pEnd2 - pBegin2));
            pNewEnd = CharStringUninitializedCopy(pNewEnd,   pEnd1,   static_cast<unsigned int>(mpEnd - pEnd1));
            *pNewEnd = 0;

            mAllocator->Deallocate(mString);
            mString = pNewBegin;
            mAllocator->SetLength(mString, static_cast<unsigned int>(pNewEnd - pNewBegin));
        }
    }
    return *this;
}
/**
 Searches for a string in the current string
 \param s The string to search for
 \param pos The start location in the current string
 \return The index of the search string in the current string if it exists,
         otherwise String::npos if not found
*/
// 0x833CC880
unsigned int String::Find(const String& s, unsigned int pos) const
{
    return Find(s.mString, pos, s.mAllocator->GetLength(s.mString));
}
/**
 Searches for a string in the current string

 \param p The string to search for
 \param pos The start location in the current string

 \return The index of the search string in the current string if it exists,
         otherwise String::npos if not found
*/
// 0x833CC8D0
unsigned int String::Find(const char* p, unsigned int pos) const
{
    return Find(p, pos, rw::core::stdc::StringLength(p));
}
/**
 Searches for a string in the current string

 \param p The string to search for
 \param pos The start location in the current string
 \param n The number of characters in the search string

 \return The index of the search string in the current string if it exists,
         otherwise String::npos if not found
*/
// 0x833C4D80
unsigned int String::Find(const char* p, unsigned int pos, unsigned int n) const
{
    // Note that a search for a zero length string starting at position = end() returns end() and not npos.
    const unsigned int len = mAllocator->GetLength(mString);
    if ((pos + n) > len)
    {
        return npos;
    }
    else
    {
        const char* const pBegin  = mString + pos;
        const char *mpEnd = mString + len;
        const char* const pResult = StringSearch(pBegin, mpEnd, p, p + n);

        if (static_cast<unsigned int>(mpEnd - pResult) >= n) // Don't check for simply 'if (mpEnd - pResult)', as it doesn't yield true when n == 0.
        {
            return static_cast<unsigned int>(pResult - mString);
        }
        return npos;
    }
}
/**
 Searches for a character in the current string

 \param c The character to search for
 \param pos The start location in the current string

 \return The index of the search character in the current string if it exists,
         otherwise String::npos if not found
*/
// 0x833C4E08
unsigned int String::Find(char c, unsigned int pos) const
{
    if (pos >= mAllocator->GetLength(mString))
    {
        return npos;
    }
    else
    {
        const char* const pBegin  = mString + pos;
        const char *mpEnd = mString + mAllocator->GetLength(mString);
        const char * pResult = StringFind(pBegin, mpEnd, c);

        if (pResult != mpEnd)
        {
             return static_cast<unsigned int>(pResult - mString);
        }
        return npos;
    }
}
/**
 Searches for a string in the current string, starting from the end

 \param s The string to search for
 \param pos The start location in the current string, starting from the end

 \return The index of the search string in the current string if it exists,
         otherwise String::npos if not found
*/
// 0x833CC910
unsigned int String::Rfind(const String& s, unsigned int pos) const
{
    return Rfind(s.mString, pos, s.mAllocator->GetLength(s.mString));
}
/**
 Searches for a string in the current string, starting from the end

 \param p The string to search for
 \param pos The start location in the current string, starting from the end

 \return The index of the search string in the current string if it exists,
         otherwise String::npos if not found
*/
// 0x833CC960
unsigned int String::Rfind(const char* p, unsigned int pos) const
{
    return Rfind(p, pos, rw::core::stdc::StringLength(p));
}
/**
 Searches for a string in the current string, starting from the end

 \param p The string to search for
 \param pos The start location in the current string, starting from the end
 \param n The number of characters in the search string

 \return The index of the search string in the current string if it exists,
         otherwise String::npos if not found
*/
// 0x833C4EB8
unsigned int String::Rfind(const char* p, unsigned int pos, unsigned int n) const
{
    // Note that a search for a zero length string starting at position = end() returns end() and not npos.
    // Note by Paul Pedriana: I am not sure how this should behave in the case of n == 0 and pos > size.
    // The standard seems to suggest that rfind doesn't act exactly the same as find in that input pos
    // can be > size and the return value can still be other than npos. Thus, if n == 0 then you can
    // never return npos, unlike the case with find.
    const unsigned int nLength = mAllocator->GetLength(mString);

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
        const char * pEnd    = mString + rw::core::stdc::Min(nLength - n, pos) + n;

        const char * pResult = StringRSearch(mString, pEnd, p, p + n);

        if (pResult != pEnd)
        {
            return static_cast<unsigned int>(pResult - mString);
        }
        return npos;
    }
}
/**
 Searches for a character in the current string, starting from the end

 \param c The character to search for
 \param pos The start location in the current string, starting from the end
 \return The index of the search character in the current string if it exists,
         otherwise String::npos if not found
*/
// 0x833C4F60
unsigned int String::Rfind(char c, unsigned int pos) const
{
    // If n is zero or pos is >= size, we return npos.
    const unsigned int nLength = mAllocator->GetLength(mString);

    if (nLength  == 0)
    {
        return npos;
    }
    else
    {
        const char* const pEnd    = mString + rw::core::stdc::Min(nLength - 1, pos) + 1;

        const char* const pResult = StringRFind(pEnd, mString, c);

        if (pResult != mString)
        {
            return static_cast<unsigned int>((pResult - 1) - mString);
        }
        return npos;
    }
}
/**
 Searches for any of a set of characters in the current string

 \param s The set of characters to search for
 \param pos The start location in the current string
 \return The index of the first character found if any exist,
         otherwise String::npos if none are found
*/
// 0x833CC9A0
unsigned int String::FindFirstOf(const String& s, unsigned int pos) const
{
   return FindFirstOf(s.mString, pos, s.mAllocator->GetLength(s.mString));
}
/**
 Searches for any of a set of characters in the current string

 \param p The set of characters to search for
 \param pos The start location in the current string

 \return The index of the first character found if any exist,
         otherwise String::npos if none are found
*/
// 0x833CC9F0
unsigned int String::FindFirstOf(const char* p, unsigned int pos) const
{
   return FindFirstOf(p, pos, rw::core::stdc::StringLength(p));
}
/**
 Searches for any of a set of characters in the current string

 \param p The set of characters to search for
 \param pos The start location in the current string
 \param n The number of characters in the search set

 \return The index of the first character found if any exist,
         otherwise String::npos if none are found
*/
// 0x833C5008
unsigned int String::FindFirstOf(const char* p, unsigned int pos, unsigned int n) const
{
    // If n is zero or pos is >= size, we return npos.
    if (pos >= mAllocator->GetLength(mString))
    {
        return npos;
    }
    else
    {
        const char* const pBegin = mString + pos;
        const char *mpEnd = mString + mAllocator->GetLength(mString);
        const char * pResult = StringFindFirstOf(pBegin, mpEnd, p, p + n);

        if (pResult != mpEnd)
        {
            return static_cast<unsigned int>(pResult - mString);
        }
        return npos;
    }
}
/**
 Searches for a character in the current string

 \param c The character to search for
 \param pos The start location in the current string

 \return The index of the first character found if any exist,
         otherwise String::npos if none are found
*/
// 0x833C50D8
unsigned int String::FindFirstOf(char c, unsigned int pos) const
{
    return Find(c, pos);
}
/**
 Searches for any of a set of characters in the current string, starting from the end

 \param s The set of characters to search for
 \param pos The start location in the current string, starting from the end

 \return The index of the first character found if any exist,
         otherwise String::npos if none are found
*/
// 0x833CCA30
unsigned int String::FindLastOf(const String& s, unsigned int pos) const
{
   return FindLastOf(s.mString, pos, s.mAllocator->GetLength(s.mString));
}
/**
 Searches for any of a set of characters in the current string, starting from the end

 \param p The set of characters to search for
 \param pos The start location in the current string, starting from the end

 \return The index of the first character found if any exist,
         otherwise String::npos if none are found
*/
// 0x833CCA80
unsigned int String::FindLastOf(const char* p, unsigned int pos) const
{
   return FindLastOf(p, pos, rw::core::stdc::StringLength(p));
}
/**
 Searches for any of a set of characters in the current string, starting from the end

 \param p The set of characters to search for
 \param pos The start location in the current string, starting from the end
 \param n The number of characters in the search set

 \return The index of the first character found if any exist,
         otherwise String::npos if none are found
*/
// 0x833C50E0
unsigned int String::FindLastOf(const char* p, unsigned int pos, unsigned int n) const
{
    // If n is zero or pos is >= size, we return npos.
    const unsigned int nLength = mAllocator->GetLength(mString);

    if (nLength == 0)
    {
        return npos;
    }
    else
    {

        const char* const pEnd    = mString + rw::core::stdc::Min(nLength - 1, pos) + 1;

        const char* const pResult = StringRFindFirstOf(pEnd, mString, p, p + n);

        if (pResult != mString)
        {
             return static_cast<unsigned int>((pResult - 1) - mString);
        }
        return npos;
    }
}
/**
 Searches for a character in the current string, starting from the end
 \param c The character to search for
 \param pos The start location in the current string, starting from the end
 \return The index of the first character found if any exist,
         otherwise String::npos if none are found
*/
// 0x833C51B8
unsigned int String::FindLastOf(char c, unsigned int pos) const
{
    return Rfind(c, pos);
}
/**
 Searches for the first instance of a character that is not in a set of characters

 \param s The set of characters
 \param pos The start location in the current string

 \return The index of the first character found if any exist,
         otherwise String::npos if none are found
*/
// 0x833CCAC0
unsigned int String::FindFirstNotOf(const String& s, unsigned int pos) const
{
   return FindFirstNotOf(s.mString, pos, s.mAllocator->GetLength(s.mString));
}
/**
 Searches for the first instance of a character that is not in a set of characters

 \param p The set of characters
 \param pos The start location in the current string

 \return The index of the first character found if any exist,
         otherwise String::npos if none are found
*/
// 0x833CCB10
unsigned int String::FindFirstNotOf(const char* p, unsigned int pos) const
{
   return FindFirstNotOf(p, pos, rw::core::stdc::StringLength(p));
}
/**
 Searches for the first instance of a character that is not in a set of characters

 \param p The set of characters
 \param pos The start location in the current string
 \param n The number of characters in the set

 \return The index of the first character found if any exist,
         otherwise String::npos if none are found
*/
// 0x833C51C0
unsigned int String::FindFirstNotOf(const char* p, unsigned int pos, unsigned int n) const
{
    // If pos is >= size, we return npos.
    if (pos > mAllocator->GetLength(mString))
    {
        return npos;
    }
    else
    {
        const char *mpEnd = mString + mAllocator->GetLength(mString);
        const char * pResult = StringFindFirstNotOf(mString + pos, mpEnd, p, p + n);
        if (pResult != mpEnd)
        {
            return static_cast<unsigned int>(pResult - mString);
        }
        return npos;
    }
}
/**
 Searches for the first instance of a character that is not the character specified

 \param c The character
 \param pos The start location in the current string

 \return The index of the first character found if any exist,
         otherwise String::npos if none are found
*/
// 0x833C5248
unsigned int String::FindFirstNotOf(char c, unsigned int pos) const
{
    if (pos > mAllocator->GetLength(mString))
    {
        return npos;
    }
    else
    {
        // Todo: Possibly make a specialized version of StringFindFirstNotOf(pBegin, pEnd, c).
        const char *mpEnd = mString + mAllocator->GetLength(mString);
        const char *pResult = StringFindFirstNotOf(mString + pos, mpEnd, &c, &c + 1);
        return (pResult != mpEnd) ? (static_cast<unsigned int>(pResult - mString)) : npos;
    }
}
/**
 Searches for the first instance of a character that is not in a set of characters,
 starting from the end

 \param s The set of characters
 \param pos The start location in the current string, starting from the end

 \return The index of the first character found if any exist,
         otherwise String::npos if none are found
*/
// 0x833CCB50
unsigned int String::FindLastNotOf(const String& s,  unsigned int pos) const
{
   return FindLastNotOf(s.mString, pos, s.mAllocator->GetLength(s.mString));
}
/**
 Searches for the first instance of a character that is not in a set of characters,
 starting from the end

 \param p The set of characters
 \param pos The start location in the current string, starting from the end

 \return The index of the first character found if any exist,
         otherwise String::npos if none are found
*/
// 0x833CCBA0
unsigned int String::FindLastNotOf(const char* p, unsigned int pos) const
{
   return FindLastNotOf(p, pos, rw::core::stdc::StringLength(p));
}
/**
 Searches for the first instance of a character that is not in a set of characters,
 starting from the end

 \param p The set of characters
 \param pos The start location in the current string, starting from the end
 \param n The number of characters in the set

 \return The index of the first character found if any exist,
         otherwise String::npos if none are found
*/
// 0x833C52C8
unsigned int String::FindLastNotOf(const char* p, unsigned int pos, unsigned int n) const
{
    const unsigned int nLength = mAllocator->GetLength(mString);

    if (nLength == 0)
    {
        return npos;
    }
    else
    {

        const char* const pEnd    = mString + rw::core::stdc::Min(nLength - 1, pos) + 1;

        const char* const pResult = StringRFindFirstNotOf(pEnd, mString, p, p + n);

        if (pResult != mString)
        {
            return static_cast<unsigned int>((pResult - 1) - mString);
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
         otherwise String::npos if none are found
*/
// 0x833C5358
unsigned int String::FindLastNotOf(char c, unsigned int pos) const
{
    const unsigned int nLength = mAllocator->GetLength(mString);

    if (nLength == 0)
    {
        return npos;
    }
    else
    {
        // Todo: Possibly make a specialized version of StringRFindFirstNotOf(pBegin, pEnd, c).

        const char* const pEnd    = mString + rw::core::stdc::Min(nLength - 1, pos) + 1;

        const char* const pResult = StringRFindFirstNotOf(pEnd, mString, &c, &c + 1);

        if (pResult != mString)
        {
            return static_cast<unsigned int>((pResult - 1) - mString);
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
// 0x833CCBE0
String String::Substr(unsigned int pos, unsigned int n) const
{
    // n is clipped to the end of the string.
    rwASSERTM(pos <= mAllocator->GetLength(mString),
        ("String::Substr position in current string is out of range"));

    return String(mString + pos, mString + pos + rw::core::stdc::Min(n, mAllocator->GetLength(mString) - pos));

}
/**
 Returns a new string that is the left most portion of the current string
 \param n The number of characters desired
 \return A new string that is the left most portion of the current string
*/
// 0x833CCCC0
String String::Left(unsigned int n) const
{
    const unsigned int nLength = mAllocator->GetLength(mString);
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
// 0x833CCD28
String String::Right(unsigned int n) const
{
    const unsigned int nLength = mAllocator->GetLength(mString);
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
         0 if they are the same \n
         > 0 if the current string is greater than the one passed in
*/
// 0x833C53F8
int String::Compare(const String& s) const
{
    return Compare(mString, mString + mAllocator->GetLength(mString), s.mString, s.mString + s.mAllocator->GetLength(s.mString));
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
// 0x833C54A0
int String::Compare(unsigned int pos1, unsigned int n1, const String& s) const
{
    // n1 is clipped to the end of the string.
    rwASSERTM(pos1 <= mAllocator->GetLength(mString),
        ("String::Compare position in current string is out of range"));

    return (Compare(mString + pos1,
        mString + pos1 + rw::core::stdc::Min(n1, mAllocator->GetLength(mString) - pos1),
               s.mString,
               s.mString + s.mAllocator->GetLength(s.mString)));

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
// 0x833C55D8
int String::Compare(unsigned int pos1, unsigned int n1, const String& s, unsigned int pos2, unsigned int n2) const
{
    // n1 is clipped with this string's length, and so is n2 (not with s's length).
    rwASSERTM((pos1 <= mAllocator->GetLength(mString)) || (pos2 <= s.mAllocator->GetLength(s.mString)),
        ("String::Compare position in current string or passed string is out of range"));

    return (Compare(mString + pos1,
        mString + pos1 + rw::core::stdc::Min(n1, mAllocator->GetLength(mString) - pos1),
               s.mString + pos2,
               s.mString + pos2 + rw::core::stdc::Min(n2, mAllocator->GetLength(mString) - pos2)));

}
/**
 Compares the contents of the current string with the one passed in
 \param p The string to compare
 \return < 0 if the current string is less than the one passed in \n
         0 if they are the same \n
         > 0 if the current string is greater than the one passed in
*/
// 0x833C5748
int String::Compare(const char* p) const
{
    return Compare(mString, mString + mAllocator->GetLength(mString), p, p + rw::core::stdc::StringLength(p));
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
// 0x833C57E0
int String::Compare(unsigned int pos1, unsigned int n1, const char* p) const
{
    // n1 is clipped to the end of the string.
    rwASSERTM(pos1 <= mAllocator->GetLength(mString),
        ("String::Compare position in current string is out of range"));

    return (Compare(mString + pos1,
                   mString + pos1 + rw::core::stdc::Min(n1, mAllocator->GetLength(mString) - pos1),
                   p,
                   p + rw::core::stdc::StringLength(p)));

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
// 0x833C5900
int String::Compare(unsigned int pos1, unsigned int n1, const char* p, unsigned int n2) const
{
    // n1 is clipped to the end of the string.
    rwASSERTM(pos1 <= mAllocator->GetLength(mString),
        ("String::Compare position in current string is out of range"));

    return (Compare(mString + pos1,
                   mString + pos1 + rw::core::stdc::Min(n1, mAllocator->GetLength(mString) - pos1),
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
// 0x833BD420
int String::Compare(const char* pBegin1, const char* pEnd1, const char* pBegin2, const char* pEnd2)
{
    const unsigned int  n1   = static_cast<unsigned int>(pEnd1 - pBegin1);
    const unsigned int  n2   = static_cast<unsigned int>(pEnd2 - pBegin2);

    const unsigned int  nMin = rw::core::stdc::Min(n1, n2);
    const int cmp  = rw::core::stdc::MemCompare(pBegin1, pBegin2, nMin);
    return ((cmp != 0) ? cmp : ((n1 < n2) ? -1 : ((n1 > n2) ? 1 : 0)));
}
/**
 Computes a hash value for the current string
 \return the hash value
*/
// 0x833BD498
unsigned int String::Hash() const
{
    unsigned long h(0);
    for (const char *i(mString), *iEnd(mString + mAllocator->GetLength(mString)); i != iEnd; ++i)
    {
        h = (5 * h) + static_cast<unsigned char>(*i);
    }
    return  static_cast<unsigned int>(h);
}

// This is a very simple ASCII-only lower case conversion function
// 0x833BD500
void String::MakeLower()
{
    mAllocator->Modify(&mString);
    // In place: the string is the destination and the source (the result is not stored back).
    rw::core::stdc::StringToLowerCase(mString, mString);
}

// This is a very simple ASCII-only upper case conversion function
// 0x833BD550
void String::MakeUpper()
{
    mAllocator->Modify(&mString);
    // In place: the string is the destination and the source (the result is not stored back).
    rw::core::stdc::StringToUpperCase(mString, mString);
}
/**
 Prints a formatted string into the current string, expanding if needed

 \param pFormat The sprintf style format string
 \param arglist The list of arguments

 \return A reference to the string
*/
// 0x833C5A18
String& String::Sprintf_va_list(const char* pFormat, va_list arglist)
{
    mAllocator->Modify(&mString);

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
	int nReturnValue = rw::core::stdc::Vsnprintf(mString, mAllocator->GetCapacity(mString), pFormat, arglist);
    if (nReturnValue >= static_cast<int>(mAllocator->GetCapacity(mString)))
    {
        // In this case we definitely have C99 Vsnprintf behaviour.
        SetCapacity(static_cast<unsigned int>(nReturnValue+1)); //'+1' because 'nReturnValue' doesn't include the terminating 0.
        nReturnValue = rw::core::stdc::Vsnprintf(mString, mAllocator->GetCapacity(mString), pFormat, arglist);
    }
    else if (nReturnValue < 0)
    {
        // In this case we either have C89 extension behaviour or C99 behaviour.
        unsigned int n = rw::core::stdc::Max(RW_STRING_INITIAL_CAPACITY - 1, mAllocator->GetCapacity(mString) * 2); // - 1 because the resize call below will add one for NULL terminator and we want to keep allocations on fixed block sizes.

        for(; (nReturnValue < 0) && (n < RW_STRING_MAX_CAPACITY); n *= 2)
        {
            SetCapacity(n);
            if( mAllocator->GetCapacity(mString) )
			{

				nReturnValue = rw::core::stdc::Vsnprintf(mString, mAllocator->GetCapacity(mString)+1, pFormat, arglist);
			}
        }
    }

    if (nReturnValue >= 0)
    {
        mAllocator->SetLength(mString, static_cast<unsigned int>(nReturnValue));
    }

    return *this;
}
/**
 Prints a formatted string into the current string, expanding if needed
 \param pFormat The sprintf style format string
 \param ... The list of arguments

 \return A reference to the string
*/
// 0x833C5BC0
String& String::Sprintf(const char* pFormat, ...)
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
// 0x833CCD98
unsigned int String::GetLengthUTF8() const
{
    return GetLengthUTF8(mString);
}
/**
 Returns the number of potentially multibyte characters that the passed string holds

 \param p The string to check

 \return A number of characters
*/
// 0x833C5C18
unsigned int String::GetLengthUTF8(const char *p)
{
    int     nSize = 0;
    int     iCharacter(0);
    const char *pBufferToParse = p;
    for(;; ++nSize)
    {
        pBufferToParse = ReadCharacterUTF8(pBufferToParse, &iCharacter);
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
// 0x833C5C70
int String::GetCharacterUTF8(const char *pBuffer)
{
    int iCharacter(0);
    ReadCharacterUTF8(pBuffer, &iCharacter);
    return iCharacter;
}
/**
 Reads the first potentially multibyte character in the string

 \param pBuffer The string to get the character from
 \param pCharacter OUTPUT The character that was read
*/
// 0x833BD5A0
const char* String::ReadCharacterUTF8(const char *pBuffer, int *pCharacter)
{
    // Decodes one UTF-8 sequence (1 to 4 bytes) into its code point.
    int         unicode = 0;
    unsigned char         cChar0, cChar1, cChar2, cChar3;
    const char *    pCurrentBuffer;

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

    rwASSERT(UTF8_IsValid(unicode));
    *pCharacter = unicode;

    return pCurrentBuffer;
}
/**
 Returns the potentially multibyte character at the location specified in the current string
 \param n The position to get the character at

 \return The character
*/
// 0x833C5C98
int String::GetAtUTF8(unsigned int n) const
{
    const char *pBuffer;
    pBuffer = GetBufferUTF8(mString, n);
    if (pBuffer == NULL)
    {
        //  After the end of the string
        return -1;
    }
    return GetCharacterUTF8(pBuffer);
}
/**
 Returns a pointer to the location specified in the potentially multibyte current string

 \param n The position to get

 \return A pointer to the location
*/
// 0x833C5CE8
const char *String::GetBufferUTF8(unsigned int n) const
{
    return GetBufferUTF8(mString, n);
}
/**
 Returns a pointer to the location specified in the potentially multibyte passed string

 \param p The string
 \param n The position to get

 \return A pointer to the location
*/
// 0x833BDC88
const char *String::GetBufferUTF8(const char *p, unsigned int n)
{
    unsigned int         i;
    int        iCharacter(0);
    const char *pBufferToParse = p;

    for(i = 0 ; i < n ; ++i)
    {
        pBufferToParse = ReadCharacterUTF8(pBufferToParse, &iCharacter);
        if (iCharacter == 0)
        {
            //  If iIndex is greater than the UTF8 size, we indicate it by a NULL char *
            return static_cast<char*>(NULL);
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
// 0x833D05A0
void String::SetAtUTF8(unsigned int n, int c)
{
    mAllocator->Modify(&mString);

    unsigned int         i;
    int        iCharacter(0);
    const char *pBufferToParse = mString;

    for(i = 0 ; i < n ; ++i)
    {
        pBufferToParse = ReadCharacterUTF8(pBufferToParse, &iCharacter);
        if (iCharacter == 0)
        {
            //  If iIndex is greater than the UTF8 size, we don't do anything
            return;
        }
    }
    SetCharacterUTF8(const_cast<char*>(pBufferToParse), c);
}
/**
 Sets the potentially multibyte character at the location specified in the passed string,

 this only works if the new character and old character are the same size

 \param pBuffer The string that points at the location to set
 \param iCharacter The character to set

 \return The character
*/
// 0x833CCDA0
void String::SetCharacterUTF8(char *pBuffer, int iCharacter)
{
    // The new character must take as many bytes as the one it replaces.
    rwASSERT(iCharacter != 0);
    rwASSERT(GetCharacterUTF8(pBuffer) != 0);
    rwASSERT(GetCharacterSizeUTF8(pBuffer) == GetCharacterSizeUTF8(iCharacter));
    rwASSERT(UTF8_IsValid(iCharacter));

    // UTF-8: the lead byte has as many leading 1 bits as the sequence has bytes (none for a
    // single byte), and each following byte carries 6 bits after 10.
    if (iCharacter < 0x80)
    {
        *pBuffer = static_cast<char>(iCharacter);    // 0xxxxxxx
    }
    else if (iCharacter < 0x0800)
    {
        // 110xxxxx 10xxxxxx
        *(pBuffer + 0) = static_cast<char>((iCharacter >> 6) | 0xC0);
        *(pBuffer + 1) = static_cast<char>((iCharacter & 0x3F) | 0x80);
    }
    else if (iCharacter < 0x10000)
    {
        // 1110xxxx 10xxxxxx 10xxxxxx
        *(pBuffer + 0) = static_cast<char>((iCharacter >> 12) | 0xE0);
        *(pBuffer + 1) = static_cast<char>(((iCharacter >> 6) & 0x3F) | 0x80);
        *(pBuffer + 2) = static_cast<char>((iCharacter & 0x3F) | 0x80);
    }
    else
    {
        // 11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
        *(pBuffer + 0) = static_cast<char>((iCharacter >> 18) | 0xF0);
        *(pBuffer + 1) = static_cast<char>(((iCharacter >> 12) & 0x3F) | 0x80);
        *(pBuffer + 2) = static_cast<char>(((iCharacter >> 6) & 0x3F) | 0x80);
        *(pBuffer + 3) = static_cast<char>((iCharacter & 0x3F) | 0x80);
    }
}
/**
 Appends the potentially multibyte string to the current string

 \param p The string to append
 \param n The number of potentially multibyte characters in the passed string

 \return A reference to the current string
 n counts characters, not bytes; the copy stops early at the end of p.
*/
// 0x833C5CF0
String& String::AppendUTF8(const char* p, unsigned int n)
{
    unsigned int         i;
    int         iCharacter(0);
    const char *    pBuffer = p;
    for (i = 0 ; i < n ; ++i)
    {
        pBuffer = ReadCharacterUTF8(pBuffer, &iCharacter);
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
// 0x833C5D50
String& String::InsertUTF8(unsigned int pos, const char* p, unsigned int n)
{
    unsigned int         i;
    int         iCharacter(0);
    const char *    pBuffer = p;
    for (i = 0 ; i < n ; ++i)
    {
        pBuffer = ReadCharacterUTF8(pBuffer, &iCharacter);
        if (iCharacter == 0)
        {
            break;
        }
    }
    const char *pPos = GetBufferUTF8(mString, pos);
    if (pPos == NULL)
    {
        // position is past end, append it instead
        return Append(p, pBuffer);
    }
    else
    {
        return Insert(static_cast<unsigned int>(pPos - mString), p, static_cast<unsigned int>(pBuffer - p));
    }
}
/**
 Searches for a string in the potentially multibyte current string

 \param pStrText The string to search for
 \param iStart The start location in the current string

 \return The index of the search string in the current string if it exists,
         otherwise String::npos if not found
*/
// 0x833CD030
unsigned int String::FindUTF8(const char* pStrText, unsigned int iStart) const
{
    // The search runs on the bytes; the byte index found is then counted in characters.
    const char *    pBuffer;
    const char *    pBufferStart = mString;
    pBuffer = GetBufferUTF8(pBufferStart, iStart);
    if (pBuffer == NULL)
    {
        //  The start is after the end, can't find it
        return npos;
    }

    unsigned int iStartASCII = static_cast<unsigned int>(pBuffer - pBufferStart);
    unsigned int iFoundASCII;

    //  We can use the standard search even in UTF8
    //  Because there is no ambiguity between ASCII and UTF8!
    iFoundASCII = Find(pStrText, iStartASCII);
    if (iFoundASCII == npos)
    {
        return npos;
    }

    //  We need now to convert the index found to the UTF8 index
    unsigned int          i;
    unsigned int          iFoundUTF8 = iStart;
    unsigned int          iSize;
    const char *    pCurrentBuffer = pBufferStart;
    for (i = iStartASCII ; i < iFoundASCII ; ++iFoundUTF8)
    {
        //  Read each UTF8 character, and update the ASCII index accordingly
        iSize = static_cast<unsigned int>(GetCharacterSizeUTF8(pCurrentBuffer));
        pCurrentBuffer += iSize;        //  Next UTF8 character
        i+= iSize;                      //  Fixup with the ASCII character

    }
    rwASSERT(i == iFoundASCII);   //  We check that the index are well synchronized
    return iFoundUTF8;
}
/**
 Returns a new string that is a sub-string of the potentially multibyte current string
 \param iFirst The start location in the current string
 \param iCount The number of characters desired

 \return A new string that is a copy of that portion of the current string
*/
// 0x833CD130
String String::SubstrUTF8(unsigned int iFirst, unsigned int iCount) const
{
    const char *    pBufferStart;
    const char *    pBufferFirst;
    const char *    pBufferCount;

    pBufferStart = mString;
    pBufferFirst = GetBufferUTF8(pBufferStart, iFirst);
    if (pBufferFirst == NULL)
    {
        //  First is after the end of the string
        return String();
    }
    pBufferCount = GetBufferUTF8(pBufferFirst, iCount);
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
// 0x833CD1B0
void String::MakeLowerUTF8()
{
    mAllocator->Modify(&mString);

    int  iCharacter(0);
    char *pBuffer = mString;
    char *pPrevBuffer;
    for(;;)
    {
        pPrevBuffer = pBuffer;
        pBuffer = const_cast<char*>(ReadCharacterUTF8(pBuffer, &iCharacter));
        if (iCharacter == 0)
        {
            break;
        }
        SetCharacterUTF8(pPrevBuffer, tolower(iCharacter));
    }
}
/**
 This is an upper case conversion function that only converts the ASCII characters in the

 potentially multibyte current string
*/
// 0x833CD250
void String::MakeUpperUTF8()
{
    mAllocator->Modify(&mString);

    int  iCharacter(0);
    char *pBuffer = mString;
    char *pPrevBuffer;
    for(;;)
    {
        pPrevBuffer = pBuffer;
        pBuffer = const_cast<char*>(ReadCharacterUTF8(pBuffer, &iCharacter));
        if (iCharacter == 0)
        {
            break;
        }
        SetCharacterUTF8(pPrevBuffer, toupper(iCharacter));
    }
}
/**
 Returns the size in bytes of the potentially multibyte character in the passed string
 (from its lead byte).

 \param p The string pointing to the character to check

 \return The size of the character
*/
// 0x833C5DF0
int String::GetCharacterSizeUTF8(const char *p)
{
    unsigned char cChar0;

    // This version decodes the whole character first (which asserts on a malformed
    // sequence), although only the lead byte decides the size: the value itself is not used.
    // (Later RenderWare versions read the lead byte only.)
    GetCharacterUTF8(p);

    // The size follows from the lead byte: 0xxxxxxx is 1 byte, 110xxxxx 2, 1110xxxx 3 and
    // 11110xxx 4.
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
// 0x833BDCF0
int String::GetCharacterSizeUTF8(const int c)
{
    // Code points up to 0x10FFFF take 1 to 4 bytes.
    rwASSERT(UTF8_IsValid(c));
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
 \internal Helper that initializes the string with a copy of the passed characters.
*/
// 0x833C5F28
void String::RangeInitialize(const char* p, unsigned int n)
{
    // Copies n characters of p and terminates them.
    rwASSERTM(n <= GetMaxSize(),
        ("String::RangeInitialize source string cannot exceed size_t - 2"));

    rwASSERTM(!((p == 0) && (n != 0)),
        ("String::RangeInitialize called with an invalid buffer"));  // Only assert if n != 0.

    mString = mAllocator->Allocate(n+1);
    char* pEnd = CharStringUninitializedCopy(mString, p, n);
    *pEnd = 0;
    mAllocator->SetLength(mString, static_cast<unsigned int>(pEnd - mString));
}
/**
\internal

 helper function to initialize a string by set all characters to the passed one
*/
// 0x833C6058
void String::SizeInitialize(unsigned int n, char c)
{
    // n copies of c, terminated.
    rwASSERTM(n <= GetMaxSize(),
        ("String::SizeInitialize source string cannot exceed size_t - 2"));

    mString = mAllocator->Allocate(n+1);

    char* pEnd = CharStringUninitializedFillN(mString, n, c);
    *pEnd = 0;
    mAllocator->SetLength(mString, static_cast<unsigned int>(pEnd - mString));
}
/**
 CharTypeStringFind
 Specialized char version of STL find() function.
*/
// 0x833BDE30
const char* String::StringFind(const char* pBegin, const char* pEnd, const char c)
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
 StringFindEnd
 Specialized char version of STL find() from back function.
 Not the same as RFind because search range is specified as forward iterators.
*/
// 0x833BDE60
const char* String::StringFindEnd(const char* pBegin, const char* pEnd, char c)
{
    const char* pTemp = pEnd;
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
 StringRFind
 Specialized char version of STL find() function in reverse.
*/
// 0x833BDEA0
const char* String::StringRFind(const char* pRBegin, const char* pREnd, const char c)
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
 CharTypeStringFind
 Specialized char version of STL find() function
 Purpose: find first instance of p2 within p1. Return p1Begin if not found or if either string is zero length.
*/
// 0x833BDED0
const char* String::StringSearch(const char* p1Begin, const char* p1End, const char* p2Begin, const char* p2End)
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
        return StringFind(p1Begin, p1End, *p2Begin);
    }

    // General case.
    const char* pTemp;
    const char* pTemp1 = (p2Begin + 1);
    const char* pCurrent = p1Begin;

    while (p1Begin != p1End)
    {
        p1Begin = StringFind(p1Begin, p1End, *p2Begin);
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
 StringRSearch
 Specialized char version of STL find_end() function (which really is a reverse search function).
 Purpose: find last instance of p2 within p1. Return p1End if not found or if either string is zero length.
*/
// 0x833BDFE0
const char* String::StringRSearch(const char* p1Begin, const char* p1End, const char* p2Begin, const char* p2End)
{
    // Test for zero length strings, in which case we have a match or a failure,
    // but the return value is the same either way.
    if ((p1Begin == p1End) || (p2Begin == p2End))
        return p1Begin;

    // Test for a pattern of length 1.
    if ((p2Begin + 1) == p2End)
        return StringFindEnd(p1Begin, p1End, *p2Begin);

    // Test for search string length being longer than string length.
    if ((p2End - p2Begin) > (p1End - p1Begin))
        return p1End;

    // General case.
    const char* pSearchEnd = ((p1End - (p2End - p2Begin)) + 1);
    const char* pCurrent1;
    const char* pCurrent2;

    while (pSearchEnd != p1Begin)
    {
        // Search for the last occurrence of *p2Begin.
        pCurrent1 = StringFindEnd(p1Begin, pSearchEnd, *p2Begin);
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
 StringFindFirstOf
 Specialized char version of STL find_first_of() function.
 This function is much like the C runtime strtok function, except the strings aren't null-terminated.
*/
// 0x833BE118
const char* String::StringFindFirstOf(const char* p1Begin, const char* p1End, const char* p2Begin, const char* p2End)
{
    for ( ; p1Begin != p1End; ++p1Begin)
    {
        for (const char* pTemp = p2Begin; pTemp != p2End; ++pTemp)
        {
            if (*p1Begin == *pTemp)
                return p1Begin;
        }
    }
    return p1End;
}

/**
 StringRFindFirstOf
 Specialized char version of STL find_first_of() function in reverse.
 This function is much like the C runtime strtok function, except the strings aren't null-terminated.
*/
// 0x833BE168
const char* String::StringRFindFirstOf(const char* p1RBegin, const char* p1REnd, const char* p2Begin, const char* p2End)
{
    for ( ; p1RBegin != p1REnd; --p1RBegin)
    {
        for (const char* pTemp = p2Begin; pTemp != p2End; ++pTemp)
        {
            if (*(p1RBegin-1) == *pTemp)
                return p1RBegin;
        }
    }
    return p1REnd;
}

/**
 StringFindFirstNotOf

 Specialized char version of STL find_first_not_of() function.
*/
// 0x833BE1B8
const char* String::StringFindFirstNotOf(const char* p1Begin, const char* p1End, const char* p2Begin, const char* p2End)
{
    for( ; p1Begin != p1End; ++p1Begin)
    {
        const char* pTemp;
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
 StringRFindFirstNotOf
 Specialized char version of STL find_first_not_of() function in reverse.
*/
// 0x833BE210
const char* String::StringRFindFirstNotOf(const char* p1RBegin, const char* p1REnd, const char* p2Begin, const char* p2End)
{
    for( ; p1RBegin != p1REnd; --p1RBegin)
    {
        const char* pTemp;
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
// 0x833CD2F0
String operator+(const String& x, const String& y)
{
#if GCCOPTIMIZE // defined to 0: GCC 2.x mishandles the temporary tag object
    // !defined(__GNUC__) || (__GNUC__ >= 3)
    String result(String::CtorDoNotInitialize(), x.GetLength() + y.GetLength());
#else
    String::CtorDoNotInitialize temp;
    String result(temp, x.GetLength() + y.GetLength());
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
// 0x833CD3E8
String operator+(const char* s, const String& y)
{
    const unsigned int n = rw::core::stdc::StringLength(s);
#if GCCOPTIMIZE // defined to 0: GCC 2.x mishandles the temporary tag object
    // !defined(__GNUC__) || (__GNUC__ >= 3)
    String result(String::CtorDoNotInitialize(), n + y.GetLength());
#else
    String::CtorDoNotInitialize temp;
    String result(temp, n + y.GetLength());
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
// 0x833CD498
String operator+(char c, const String& y)
{
#if GCCOPTIMIZE // defined to 0: GCC 2.x mishandles the temporary tag object
    // !defined(__GNUC__) || (__GNUC__ >= 3)
    String result(String::CtorDoNotInitialize(), 1 + y.GetLength());
#else
    String::CtorDoNotInitialize temp;
    String result(temp, 1 + y.GetLength());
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
// 0x833CD538
String operator+(const String& x, const char* p)
{
    const unsigned int n = rw::core::stdc::StringLength(p);
#if GCCOPTIMIZE // defined to 0: GCC 2.x mishandles the temporary tag object
    // !defined(__GNUC__) || (__GNUC__ >= 3)
    String result(String::CtorDoNotInitialize(), x.GetLength() + n);
#else
    String::CtorDoNotInitialize temp;
    String result(temp, x.GetLength() + n);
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
// 0x833CD5E8
String operator+(const String& x, const char c)
{
#if GCCOPTIMIZE // defined to 0: GCC 2.x mishandles the temporary tag object
    // !defined(__GNUC__) || (__GNUC__ >= 3)
    String result(String::CtorDoNotInitialize(), x.GetLength() + 1);
#else
    String::CtorDoNotInitialize temp;
    String result(temp, x.GetLength() + 1);
#endif
    result.Append(x);
    result.PushOnBack(c);
    return result;
}

} // namespace core
} // namespace rw
