// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IAllocator: reference-counted allocator interface whose Alloc takes a list of allocation tags.

#ifndef EXT_INCLUDE_ALLOCATOR_IALLOCATOR_H
#define EXT_INCLUDE_ALLOCATOR_IALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {

struct TagValuePair;

namespace Allocator {

/// Abstract allocator interface: Alloc gets the size plus a linked list of tag/value pairs
/// (name, flags, alignment, ...) instead of fixed parameters; lifetime is reference counted.
class IAllocator
{
public:
    virtual void *Alloc(unsigned int size, const EA::TagValuePair &tags) = 0;

    virtual void Free(void *block, unsigned int size) = 0;

    virtual int AddRef() = 0;

    virtual int Release() = 0;

protected:
    // 0x831D3768
    virtual ~IAllocator()
    {
    }

public:
    // 0x831D3A60
    IAllocator()
    {
    }
};

} // namespace Allocator
} // namespace EA

#endif // EXT_INCLUDE_ALLOCATOR_IALLOCATOR_H
