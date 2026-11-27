// (c) Electronic Arts. All Rights Reserved.

/// \file
/// \deprecated.  Use EASTL's String class intead of this one.
/// Implementation of the allocators of rw::core::String: core (allocated), ref-counted, const and
/// fixed.

#include "rw/core/string/string.h"

#include "rw/core/resource/resourceallocator.h"
#include "rw/core/stdc/string.h"

namespace rw {
namespace core {

/**
  \brief Constructor.
  \note  Default string allocator class, dynamicly allocates all memory from the core allocator
         supplied in the constructor. There is 4 bytes of overhead allocated at the start of the
         string buffer to cache the capacity and length of the string.
  \param allocator  The allocator the string buffers are taken from.
*/
// 0x833BE268
#line 19
StringCoreAllocator::StringCoreAllocator(rw::IResourceAllocator *allocator)
: mCoreAllocator(allocator)
{
}

/**
  \brief Modify function does nothing.
*/
// 0x833BE290
#line 28
void StringCoreAllocator::Modify(char **)
{
}

/**
  \brief Allocates memory for a string of n characters.
  \param n  Number of characters.
  \return   A pointer to the allocated memory.
*/
// 0x833CD688
#line 38
char *StringCoreAllocator::Allocate(unsigned int n)
{
    Data *pData = static_cast<Data *>(mCoreAllocator->Allocate(
        ResourceDescriptor(n + 4, 4),   // magic number 4 is used instead of sizeof(uint32_t) to avoid 64bit safety warnings
        RW_DEFAULT_NAMESTR).GetMemoryResource());
    pData->mCapacity = static_cast<unsigned short>(n);
    pData->mLength = 0;
    return pData->mBuffer;
}

/**
  \brief Deallocates the memory (the shared empty string is not allocated).
  \param p  The string buffer.
*/
// 0x833C6170
#line 52
void StringCoreAllocator::Deallocate(char *p)
{
    if (p != String::mEmpty)
    {
        Data *pData = reinterpret_cast<Data *>(p - 4);
        mCoreAllocator->Free(pData);
    }
}

/**
  \brief Returns STRING_TYPE_ALLOCATED.
*/
// 0x833BE298
#line 65
unsigned int StringCoreAllocator::GetAllocatorType() const
{
    return String::STRING_TYPE_ALLOCATED;
}

/**
  \brief Assigns one String to another (copies the characters).
*/
// 0x833C61D8
#line 73
void StringCoreAllocator::Assign(String &s1, char **, const String &s2, char *p2)
{
    s1.Assign(p2, p2 + s2.GetLength());
}

/**
  \brief It always returns false.
*/
// 0x833BE2A0
#line 82
int StringCoreAllocator::Compare(const char *, const char *)
{
    return false;
}

/**
  \brief Sets the length of the string.
*/
// 0x833BE2A8
#line 90
void StringCoreAllocator::SetLength(char *p, unsigned int n)
{
    Data *pData = reinterpret_cast<Data *>(p - 4);
    pData->mLength = static_cast<unsigned short>(n);
}

/**
  \brief Returns the length of the string.
*/
// 0x833BE2B0
#line 100
unsigned int StringCoreAllocator::GetLength(const char *p) const
{
    if (p == String::mEmpty)
    {
        return 0;
    }

    const Data *pData = reinterpret_cast<const Data *>(p - 4);
    return pData->mLength;
}

/**
  \brief Returns the capacity of the string (the allocated characters less the terminator).
*/
// 0x833BE2D0
#line 114
unsigned int StringCoreAllocator::GetCapacity(const char *p) const
{
    if (p == String::mEmpty)
    {
        return 0;
    }

    const Data *pData = reinterpret_cast<const Data *>(p - 4);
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
// 0x833BE2F8
#line 132
StringRefAllocator::StringRefAllocator(rw::IResourceAllocator *allocator)
: mCoreAllocator(allocator)
{
}

/**
  \brief If there are multiple strings referencing this data, Modify makes a copy of the string.
  \param p  The string buffer; replaced by the copy.
*/
// 0x833CD6E8
#line 141
void StringRefAllocator::Modify(char **p)
{
    if (*p != String::mEmpty)
    {
        Data *pData = reinterpret_cast<Data *>(*p - 6);
        // if we have multiple strings referencing this data, make a copy
        if (pData->mRefCount > 1)
        {
            Data *pNewData = static_cast<Data *>(mCoreAllocator->Allocate(ResourceDescriptor(
                static_cast<unsigned int>(pData->mCapacity + 6), 4),    // magic number 4 is used instead of sizeof(uint32_t) to avoid 64bit safety warnings
                RW_DEFAULT_NAMESTR).GetMemoryResource());
            stdc::MemCopy(pNewData, pData, static_cast<unsigned int>(pData->mCapacity + 6));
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
// 0x833CD790
#line 164
char *StringRefAllocator::Allocate(unsigned int n)
{
    Data *pData = static_cast<Data *>(mCoreAllocator->Allocate(
        ResourceDescriptor(n + 6, 4), // magic number 4 is used instead of sizeof(uint32_t) to avoid 64bit safety warnings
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
// 0x833C6280
#line 178
void StringRefAllocator::Deallocate(char *p)
{
    if (p != String::mEmpty)
    {
        Data *pData = reinterpret_cast<Data *>(p - 6);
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
// 0x833BE320
#line 195
unsigned int StringRefAllocator::GetAllocatorType() const
{
    return String::STRING_TYPE_REFCOUNT;
}

/**
  \brief Assigns one String to another: the target releases its buffer and shares the source's.
*/
// 0x833BE328
#line 203
void StringRefAllocator::Assign(String &, char **p1, const String &, char *p2)
{
    Deallocate(*p1);
    Data *pData = reinterpret_cast<Data *>(p2 - 6);
    pData->mRefCount++;
    *p1 = p2;
}

/**
  \brief Always returns false.
*/
// 0x833BE380
#line 215
int StringRefAllocator::Compare(const char *, const char *)
{
    return false;
}

/**
  \brief Sets the length of the string.
*/
// 0x833BE388
#line 223
void StringRefAllocator::SetLength(char *p, unsigned int n)
{
    Data *pData = reinterpret_cast<Data *>(p - 6);
    pData->mLength = static_cast<unsigned short>(n);
}

/**
  \brief Gets the length of the string.
*/
// 0x833BE390
#line 233
unsigned int StringRefAllocator::GetLength(const char *p) const
{
    if (p == String::mEmpty)
    {
        return 0;
    }

    const Data *pData = reinterpret_cast<const Data *>(p - 6);
    return pData->mLength;
}

/**
  \brief Returns the capacity of the string.
*/
// 0x833BE3B0
#line 247
unsigned int StringRefAllocator::GetCapacity(const char *p) const
{
    if (p == String::mEmpty)
    {
        return 0;
    }

    const Data *pData = reinterpret_cast<const Data *>(p - 6);
    return pData->mCapacity;
}

/**
  \brief Constructor.
  \note  Const string allocator class, this is intended to be used for read-only strings
         the buffer to use is passed in the constructor, any calls to the
         Modify/Assign/Allocate/Deallocate functions do nothing, GetLength and GetCapacity
         return the string length.
*/
// 0x833BE3D0
#line 265
StringConstAllocator::StringConstAllocator()
{
}

/**
  \brief Does nothing as the string is constant.
*/
// 0x833BE3F0
#line 273
void StringConstAllocator::Modify(char **)
{
    // not allowed
}

/**
  \brief Does nothing as the string is constant.
  \return  NULL.
*/
// 0x833BE3F8
#line 283
char *StringConstAllocator::Allocate(unsigned int)
{
    // not allowed
    return NULL;
}

/**
  \brief Does nothing: the deallocate is allowed as it is called when the string is freed.
*/
// 0x833BE400
#line 296
void StringConstAllocator::Deallocate(char *)
{
}

/**
  \brief Returns STRING_TYPE_CONST.
*/
// 0x833BE408
#line 305
unsigned int StringConstAllocator::GetAllocatorType() const
{
    return String::STRING_TYPE_CONST;
}

/**
  \brief Does nothing as the string is constant.
*/
// 0x833BE410
#line 313
void StringConstAllocator::Assign(String &, char **, const String &, char *)
{
    // not allowed
}

/**
  \brief Always returns false.
*/
// 0x833BE418
#line 323
int StringConstAllocator::Compare(const char *, const char *)
{
    return false;
}

/**
  \brief Does nothing as the string is constant.
*/
// 0x833BE420
#line 331
void StringConstAllocator::SetLength(char *, unsigned int)
{
}

/**
  \brief Returns the string length.
*/
// 0x833BE428
#line 340
unsigned int StringConstAllocator::GetLength(const char *p) const
{
    return stdc::StringLength(p);
}

/**
  \brief Returns the string capacity (its length).
*/
// 0x833BE430
#line 348
unsigned int StringConstAllocator::GetCapacity(const char *p) const
{
    return stdc::StringLength(p);
}

/**
  \brief Constructor.
  \note  Fixed string allocator class, this is a base class for the StringSizedAllocator template
         that will create an in-place buffer to use for the string. The Allocate/Deallocate
         functions do nothing and the GetCapacity needs to be implemented by the template.
*/
// 0x833BE438
#line 359
StringFixedAllocator::StringFixedAllocator()
{
}

/**
  \brief Does nothing as the string is fixed.
*/
// 0x833BE458
#line 367
void StringFixedAllocator::Modify(char **)
{
}

/**
  \brief Does nothing as the string is fixed.
  \return  NULL.
*/
// 0x833BE460
#line 375
char *StringFixedAllocator::Allocate(unsigned int)
{
    // not allowed
    return NULL;
}

/**
  \brief Does nothing: the deallocate is allowed as it is called when the string is freed.
*/
// 0x833BE468
#line 388
void StringFixedAllocator::Deallocate(char *)
{
}

/**
  \brief Returns STRING_TYPE_FIXED.
*/
// 0x833BE470
#line 397
unsigned int StringFixedAllocator::GetAllocatorType() const
{
    return String::STRING_TYPE_FIXED;
}

/**
  \brief Assigns one string to another (copies the characters).
*/
// 0x833C6350
#line 405
void StringFixedAllocator::Assign(String &s1, char **, const String &s2, char *p2)
{
    s1.Assign(p2, p2 + s2.GetLength());
}

/**
  \brief Always returns false.
*/
// 0x833BE478
#line 414
int StringFixedAllocator::Compare(const char *, const char *)
{
    return false;
}

/**
  \brief Does nothing as the string is fixed.
*/
// 0x833BE480
#line 422
void StringFixedAllocator::SetLength(char *, unsigned int)
{
}

/**
  \brief Returns the string length.
*/
// 0x833BE488
#line 431
unsigned int StringFixedAllocator::GetLength(const char *p) const
{
    return stdc::StringLength(p);
}

/**
  \brief Returns the string capacity (its length).
*/
// 0x833BE490
#line 439
unsigned int StringFixedAllocator::GetCapacity(const char *p) const
{
    return stdc::StringLength(p);
}

} // namespace core
} // namespace rw
