// (c) Electronic Arts. All Rights Reserved.

/// \file
/// \deprecated.  Use EASTL's String class intead of this one.
/// Implementation of the allocators of rw::core::WString (wide character strings): core
/// (allocated), ref-counted, const and fixed.

#include "rw/core/string/wstring.h"

#include "rw/core/resource/resourceallocator.h"
#include "rw/core/stdc/string.h"
#include "rw/core/stdc/wstring.h"

/// Size in bytes of the header in front of a WStringCoreAllocator buffer (capacity, length).
#define SIZEOFDATAHEADER (sizeof(short) * 2)
/// Size in bytes of the header in front of a WStringRefAllocator buffer (ref count, capacity, length).
#define SIZEOFREFDATAHEADER (sizeof(short) * 3)

namespace rw {
namespace core {

/**
  \brief Constructor.
  \note  Default string allocator class, dynamicly allocates all memory from the core allocator
         supplied in the constructor. There is 4 bytes of overhead allocated at the start of the
         string buffer to cache the capacity and length of the string.
  \param allocator  The allocator the string buffers are taken from.
*/
// 0x833BFD98
#line 24
WStringCoreAllocator::WStringCoreAllocator(rw::IResourceAllocator *allocator)
: mCoreAllocator(allocator)
{
}

/**
  \brief Does nothing.
*/
// 0x833BFDC0
#line 33
void WStringCoreAllocator::Modify(wchar_t **)
{
}

/**
  \brief Allocates memory for a string of n characters.
  \param n  Number of characters.
  \return   A pointer to the allocated memory.
*/
// 0x833CF818
#line 43
wchar_t *WStringCoreAllocator::Allocate(unsigned int n)
{
    // Two bytes per wchar_t (the header's size in bytes is counted as characters too).
    Data *pData = static_cast<Data *>(mCoreAllocator->Allocate(
        ResourceDescriptor((n + SIZEOFDATAHEADER) * 2, sizeof(unsigned int)),
        RW_DEFAULT_NAMESTR).GetMemoryResource());
    pData->mCapacity = static_cast<unsigned short>(n);
    pData->mLength = 0;
    return pData->mBuffer;
}

/**
  \brief Deallocates the memory (the shared empty string is not allocated).
  \param p  The string buffer.
*/
// 0x833C94B8
#line 57
void WStringCoreAllocator::Deallocate(wchar_t *p)
{
    if (p != WString::mEmpty)
    {
        Data *pData = reinterpret_cast<Data *>(reinterpret_cast<char *>(p) - SIZEOFDATAHEADER);
        mCoreAllocator->Free(pData);
    }
}

/**
  \brief Returns STRING_TYPE_ALLOCATED.
*/
// 0x833BFDC8
#line 70
unsigned int WStringCoreAllocator::GetAllocatorType() const
{
    return WString::STRING_TYPE_ALLOCATED;
}

/**
  \brief Assigns one WString to another (copies the characters).
*/
// 0x833C9520
#line 78
void WStringCoreAllocator::Assign(WString &s1, wchar_t **, const WString &s2, wchar_t *p2)
{
    s1.Assign(p2, p2 + s2.GetLength());
}

/**
  \brief It always returns false.
*/
// 0x833BFDD0
#line 87
int WStringCoreAllocator::Compare(const wchar_t *, const wchar_t *)
{
    return false;
}

/**
  \brief Sets the length of the string.
*/
// 0x833BFDD8
#line 95
void WStringCoreAllocator::SetLength(wchar_t *p, unsigned int n)
{
    Data *pData = reinterpret_cast<Data *>(reinterpret_cast<char *>(p) - SIZEOFDATAHEADER);
    pData->mLength = static_cast<unsigned short>(n);
}

/**
  \brief Returns the length of the string.
*/
// 0x833BFDE0
#line 105
unsigned int WStringCoreAllocator::GetLength(const wchar_t *p) const
{
    if (p == WString::mEmpty)
    {
        return 0;
    }

    const Data *pData = reinterpret_cast<const Data *>(reinterpret_cast<const char *>(p) - SIZEOFDATAHEADER);
    return pData->mLength;
}

/**
  \brief Returns the capacity of the string (the allocated characters less the terminator).
*/
// 0x833BFE00
#line 119
unsigned int WStringCoreAllocator::GetCapacity(const wchar_t *p) const
{
    if (p == WString::mEmpty)
    {
        return 0;
    }

    const Data *pData = reinterpret_cast<const Data *>(reinterpret_cast<const char *>(p) - SIZEOFDATAHEADER);
    return static_cast<unsigned int>(pData->mCapacity - 1);
}

/**
  \brief Constructor.
  \note  Ref-counted string allocator class, dynamicly allocates all memory from the core
         allocator supplied in the constructor. There is 6 bytes of overhead allocated at
         the start of the string buffer to cache the capacity and length of the string and to
         store the current reference count.
  \param allocator  The allocator the string buffers are taken from.
*/
// 0x833BFE28
#line 137
WStringRefAllocator::WStringRefAllocator(rw::IResourceAllocator *allocator)
: mCoreAllocator(allocator)
{
}

/**
  \brief If there are multiple strings referencing this data, Modify makes a copy of the string.
  \param p  The string buffer; replaced by the copy.
*/
// 0x833CF878
#line 147
void WStringRefAllocator::Modify(wchar_t **p)
{
    if (*p != WString::mEmpty)
    {
        Data *pData = reinterpret_cast<Data *>(reinterpret_cast<char *>(*p) - SIZEOFREFDATAHEADER);
        // if we have multiple strings referencing this data, make a copy
        if (pData->mRefCount > 1)
        {
            // Two bytes per wchar_t (the header's size in bytes is counted as characters too).
            Data *pNewData = static_cast<Data *>(mCoreAllocator->Allocate(ResourceDescriptor(
                static_cast<unsigned int>(pData->mCapacity + SIZEOFREFDATAHEADER) * 2, sizeof(unsigned int)),
                RW_DEFAULT_NAMESTR).GetMemoryResource());
            stdc::MemCopy(pNewData, pData, static_cast<unsigned int>(pData->mCapacity + SIZEOFREFDATAHEADER) * 2);
            pNewData->mRefCount = 1;
            pData->mRefCount--;
            *p = pNewData->mBuffer;
        }
    }
}

/**
  \brief Allocates memory for a string of n characters, with a reference count of 1.
  \param n  Number of characters.
  \return   A pointer to the allocated memory.
*/
// 0x833CF928
#line 171
wchar_t *WStringRefAllocator::Allocate(unsigned int n)
{
    // Two bytes per wchar_t (the header's size in bytes is counted as characters too).
    Data *pData = static_cast<Data *>(mCoreAllocator->Allocate(
        ResourceDescriptor((n + SIZEOFREFDATAHEADER) * 2, sizeof(unsigned int)),
        RW_DEFAULT_NAMESTR).GetMemoryResource());
    pData->mRefCount = 1;
    pData->mCapacity = static_cast<unsigned short>(n);
    pData->mLength = 0;
    return pData->mBuffer;
}

/**
  \brief Releases a reference; the last one frees the memory.
  \param p  The string buffer.
*/
// 0x833C95C8
#line 185
void WStringRefAllocator::Deallocate(wchar_t *p)
{
    if (p != WString::mEmpty)
    {
        Data *pData = reinterpret_cast<Data *>(reinterpret_cast<char *>(p) - SIZEOFREFDATAHEADER);
        pData->mRefCount--;
        if (pData->mRefCount == 0)
        {
            mCoreAllocator->Free(pData);
        }
    }
}

/**
  \brief Returns STRING_TYPE_REFCOUNT.
*/
// 0x833BFE50
#line 202
unsigned int WStringRefAllocator::GetAllocatorType() const
{
    return WString::STRING_TYPE_REFCOUNT;
}

/**
  \brief Assigns one WString to another: the target releases its buffer and shares the source's.
*/
// 0x833BFE58
#line 210
void WStringRefAllocator::Assign(WString &, wchar_t **p1, const WString &, wchar_t *p2)
{
    Deallocate(*p1);
    Data *pData = reinterpret_cast<Data *>(reinterpret_cast<char *>(p2) - SIZEOFREFDATAHEADER);
    pData->mRefCount++;
    *p1 = p2;
}

/**
  \brief Always returns false.
*/
// 0x833BFEB0
#line 222
int WStringRefAllocator::Compare(const wchar_t *, const wchar_t *)
{
    return false;
}

/**
  \brief Sets the length of the string.
*/
// 0x833BFEB8
#line 230
void WStringRefAllocator::SetLength(wchar_t *p, unsigned int n)
{
    Data *pData = reinterpret_cast<Data *>(reinterpret_cast<char *>(p) - SIZEOFREFDATAHEADER);
    pData->mLength = static_cast<unsigned short>(n);
}

/**
  \brief Gets the length of the string.
*/
// 0x833BFEC0
#line 240
unsigned int WStringRefAllocator::GetLength(const wchar_t *p) const
{
    if (p == WString::mEmpty)
    {
        return 0;
    }

    const Data *pData = reinterpret_cast<const Data *>(reinterpret_cast<const char *>(p) - SIZEOFREFDATAHEADER);
    return pData->mLength;
}

/**
  \brief Returns the capacity of the string.
*/
// 0x833BFEE0
#line 254
unsigned int WStringRefAllocator::GetCapacity(const wchar_t *p) const
{
    if (p == WString::mEmpty)
    {
        return 0;
    }

    const Data *pData = reinterpret_cast<const Data *>(reinterpret_cast<const char *>(p) - SIZEOFREFDATAHEADER);
    return pData->mCapacity;
}

/**
  \brief Constructor.
  \note  Const string allocator class, this is intended to be used for read-only strings
         the buffer to use is passed in the constructor, any calls to the
         Modify/Assign/Allocate/Deallocate functions do nothing, GetLength and GetCapacity
         return the string length.
*/
// 0x833BFF00
#line 272
WStringConstAllocator::WStringConstAllocator()
{
}

/**
  \brief Does nothing as the string is constant.
*/
// 0x833BFF20
#line 280
void WStringConstAllocator::Modify(wchar_t **)
{
    // not allowed
}

/**
  \brief Does nothing as the string is constant.
  \return  NULL.
*/
// 0x833BFF28
#line 290
wchar_t *WStringConstAllocator::Allocate(unsigned int)
{
    // not allowed
    return NULL;
}

/**
  \brief Does nothing: the deallocate is allowed as it is called when the string is freed.
*/
// 0x833BFF30
#line 303
void WStringConstAllocator::Deallocate(wchar_t *)
{
}

/**
  \brief Returns STRING_TYPE_CONST.
*/
// 0x833BFF38
#line 312
unsigned int WStringConstAllocator::GetAllocatorType() const
{
    return WString::STRING_TYPE_CONST;
}

/**
  \brief Does nothing as the string is constant.
*/
// 0x833BFF40
#line 320
void WStringConstAllocator::Assign(WString &, wchar_t **, const WString &, wchar_t *)
{
    // not allowed
}

/**
  \brief Always returns false.
*/
// 0x833BFF48
#line 330
int WStringConstAllocator::Compare(const wchar_t *, const wchar_t *)
{
    return false;
}

/**
  \brief Does nothing as the string is constant.
*/
// 0x833BFF50
#line 338
void WStringConstAllocator::SetLength(wchar_t *, unsigned int)
{
}

/**
  \brief Returns the string length.
*/
// 0x833BFF58
#line 347
unsigned int WStringConstAllocator::GetLength(const wchar_t *p) const
{
    return stdc::WStringLength(p);
}

/**
  \brief Returns the string capacity (its length).
*/
// 0x833BFF60
#line 355
unsigned int WStringConstAllocator::GetCapacity(const wchar_t *p) const
{
    return stdc::WStringLength(p);
}

/**
  \brief Constructor.
  \note  Fixed string allocator class, this is a base class for the WStringSizedAllocator template
         that will create an in-place buffer to use for the string. The Allocate/Deallocate
         functions do nothing and the GetCapacity needs to be implemented by the template.
*/
// 0x833BFF68
#line 366
WStringFixedAllocator::WStringFixedAllocator()
{
}

/**
  \brief Does nothing as the string is fixed.
*/
// 0x833BFF88
#line 374
void WStringFixedAllocator::Modify(wchar_t **)
{
}

/**
  \brief Does nothing as the string is fixed.
  \return  NULL.
*/
// 0x833BFF90
#line 382
wchar_t *WStringFixedAllocator::Allocate(unsigned int)
{
    // not allowed
    return NULL;
}

/**
  \brief Does nothing: the deallocate is allowed as it is called when the string is freed.
*/
// 0x833BFF98
#line 395
void WStringFixedAllocator::Deallocate(wchar_t *)
{
}

/**
  \brief Returns STRING_TYPE_FIXED.
*/
// 0x833BFFA0
#line 404
unsigned int WStringFixedAllocator::GetAllocatorType() const
{
    return WString::STRING_TYPE_FIXED;
}

/**
  \brief Assigns one string to another (copies the characters).
*/
// 0x833C9698
#line 412
void WStringFixedAllocator::Assign(WString &s1, wchar_t **, const WString &s2, wchar_t *p2)
{
    s1.Assign(p2, p2 + s2.GetLength());
}

/**
  \brief Always returns false.
*/
// 0x833BFFA8
#line 421
int WStringFixedAllocator::Compare(const wchar_t *, const wchar_t *)
{
    return false;
}

/**
  \brief Does nothing as the string is fixed.
*/
// 0x833BFFB0
#line 429
void WStringFixedAllocator::SetLength(wchar_t *, unsigned int)
{
}

/**
  \brief Returns the string length.
*/
// 0x833BFFB8
#line 438
unsigned int WStringFixedAllocator::GetLength(const wchar_t *p) const
{
    return stdc::WStringLength(p);
}

/**
  \brief Returns the string capacity (its length).
*/
// 0x833BFFC0
#line 446
unsigned int WStringFixedAllocator::GetCapacity(const wchar_t *p) const
{
    return stdc::WStringLength(p);
}

} // namespace core
} // namespace rw
