// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::datacontainer::Buffer: the base of the RenderWare data containers (a memory range written and read
/// in batches), with its creation and lock parameters.

#ifndef RENDERENGINE_DATACONTAINER_BUFFER_H
#define RENDERENGINE_DATACONTAINER_BUFFER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace datacontainer {

/// How a data container is accessed: exclusively, shared or synchronized, for writing or reading.
enum AccessType
{
    ACCESSTYPE_EXCLUSIVEWRITE = 0,
    ACCESSTYPE_EXCLUSIVEREWRITE = 1,
    ACCESSTYPE_SHAREDWRITE = 2,
    ACCESSTYPE_SHAREDREAD = 3,
    ACCESSTYPE_SHAREDMODIFY = 4,
    ACCESSTYPE_SYNCHRONIZEDWRITE = 5,
    ACCESSTYPE_SYNCHRONIZEDREAD = 6,
};

/// Creation parameters of a data container buffer: id, size in bytes, memory type and two dimensions.
class BufferParameters
{
    unsigned int mId;
    unsigned int mSize;
    unsigned int mMemoryType;
    unsigned int mDimension0;
    unsigned int mDimension1;

public:
    BufferParameters(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);

    BufferParameters(unsigned int, unsigned int, unsigned int, unsigned int);

    BufferParameters(unsigned int, unsigned int, unsigned int);

    BufferParameters();

    unsigned int GetId() const;

    unsigned int GetSize() const;

    unsigned int GetMemoryType() const;

    unsigned int GetDimension0() const;

    unsigned int GetDimension1() const;

    // 0x833F9730
    void EndianSwap()
    {
    }
};

/// Lock parameters of a data container buffer: the id of the job that locks it.
class BufferLockParameters
{
    unsigned int mJobId;

public:
    // 0x833F9738
    BufferLockParameters(unsigned int jobId)
      : mJobId(jobId)
    {
    }

    // 0x833F9740
    unsigned int GetJobId() const
    {
        return mJobId;
    }
};

/// A data container buffer: the memory range it covers (minimum, end of the allocation, end of what is
/// used) and its creation parameters.
class Buffer
{
    typedef BufferParameters Parameters;
    typedef BufferLockParameters LockParameters;
    void *mMinimum;
    void *mMaximumAllocated;
    void *mMaximumUsed;
    BufferParameters mParameters;

public:
    static rw::ResourceDescriptor GetResourceDescriptor(const BufferParameters &);

    static Buffer *Initialize(rw::Resource &, const BufferParameters &);

    void Release();

    void GetParameters(BufferParameters &) const;

    // 0x833F9748
    void EndianSwap()
    {
    }
};

/// The extents of a data container buffer: its address range and its two dimensions.
struct Extents
{
    void *minimum;
    void *maximumAllocated;
    void *maximumUsed;
    unsigned int dimension0;
    unsigned int dimension1;
};

/// Whether a read found data.
enum ReadStatus
{
    READSTATUS_EMPTY = 0,
    READSTATUS_NONEMPTY = 1,
};

/// Whether a write operation stores its data.
enum WriteOperation
{
    WRITEOPERATION_WRITE = 0,
    WRITEOPERATION_DONTWRITE = 1,
};

} // namespace datacontainer
} // namespace rw

#endif // RENDERENGINE_DATACONTAINER_BUFFER_H
