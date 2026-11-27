// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Data buffers of the data tracking system: flat byte buffers that gathered frame data is streamed into.

#ifndef DATAMAN_DATATRACKING_DATABUFFER_H
#define DATAMAN_DATATRACKING_DATABUFFER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "coreallocator/icoreallocator.h"
#include "xcore/impl/assert.h"
#include "dataman/datatracking/util/datatracking_memory.h"

namespace DataSystem {

/// The memory a data tracking allocation comes from (DataSys_Alloc): permanent or temporary.
enum eMemoryAllocationType : int
{
    kMemoryAllocation_Perm = 0,
    kMemoryAllocation_Temp = 1,
};

struct tDataBufferInfo;

/// A fixed-size block of bytes that data is written into and read back from by byte offset.
class SimpleDataBuffer
{
protected:
    char *mData;
    int mBufferSize;

public:
    SimpleDataBuffer()
    : mData(NULL),
      mBufferSize(0)
    {
    }

    SimpleDataBuffer(char *data, int size)
    : mData(data),
      mBufferSize(size)
    {
    }

    int GetBufferSize() const
    {
        return mBufferSize;
    }

    int WriteData(int location, const void *pdata, int size);

    void RetrieveMemory(void *dest, const int location, const int size) const;

    const char *GetData(const int index) const
    {
        return &mData[index];
    }

protected:
    void _SetSize(int size)
    {
        mBufferSize = size;
    }

    void _SetData(char *data)
    {
        mData = data;
    }

    char *_GetData(const unsigned int index)
    {
        return &mData[index];
    }
};

/// A SimpleDataBuffer that owns its memory and is filled as a stream: each AddData appends at the
/// current location, aligned, and the buffer remembers the largest alignment its data needs.
class DataBuffer : public SimpleDataBuffer
{
    unsigned int mCurrentLocation : 25;
    unsigned int mMaxAlignment : 6;

public:
    DataBuffer(int bufsize);

    static void *operator new(unsigned int size)
    {
        return DataSys_Alloc(size, "DataBuffer", kMemoryAllocation_Perm);
    }

    static void *operator new(unsigned int, void *);

    static void operator delete(void *ptr)
    {
        DataSys_Free(ptr);
    }

    ~DataBuffer()
    {
        if (mData != NULL)
            DataSys_Free(mData);
        mData = NULL;
        Init();
    }

    void GetDataBufferInfo(tDataBufferInfo &) const;

    void Purge();

    char *GetData(const int index)
    {
        return &mData[index];
    }

    char *GetData() const
    {
        return mData;
    }

    /**
      \brief Appends size bytes of data at the current location, after zero padding up to the next
             multiple of alignment.
      \param data       The data to copy into the buffer.
      \param size       Its size in bytes.
      \param alignment  The alignment the data needs in the buffer (0: none).
    */
    void AddData(const void *data, const int size, unsigned int alignment)
    {
        unsigned int location = mCurrentLocation;
        unsigned int padding = 0;
        if (alignment != 0 && location % alignment != 0)
            padding = alignment - location % alignment;

        const unsigned int start = location + padding;

        for (; location != start; ++location)
            mData[location] = 0;

        // The buffer is as aligned as the most aligned data in it needs.
        if (alignment > mMaxAlignment)
        {
            mMaxAlignment = alignment;
#line 179   // the binary's __LINE__ for this assert
            XCORE_ASSERT_MSG(mMaxAlignment == alignment, "The bitfield isn't large enough to store this data!");
        }

        mCurrentLocation = start + WriteData(start, data, size);
    }

    /**
      \brief The number of bytes of padding that align the current location plus extrasize to alignment.
      \param alignment  The alignment wanted (0: none).
      \param extrasize  Bytes that will be written before the aligned data.
      \return           The padding in bytes, 0 when already aligned.
    */
    int GetAlignmentOffset(unsigned int alignment, unsigned int extrasize) const
    {
        int offset = 0;
        if (alignment != 0 && (mCurrentLocation + extrasize) % alignment != 0)
            offset = alignment - (mCurrentLocation + extrasize) % alignment;
        return offset;
    }

    int GetStreamedDataSize() const
    {
        return mCurrentLocation;
    }

    void SetStreamDataSize(int size)
    {
        mCurrentLocation = size;
    }

    void Init()
    {
        mCurrentLocation = 0;
        mMaxAlignment = 0;
    }

    void PrepareNextWrite();

    unsigned int GetRequiredAlignment() const
    {
        return mMaxAlignment;
    }
};

/// The core allocator the PS3 build hands its compression codec, allocating from a stack allocator
/// (no code of it in the Xbox 360 binary).
class DataSystemPS3AllocatorForCompressionCodec : public EA::Allocator::ICoreAllocator
{
public:
    virtual void *Alloc(unsigned int, const char *, unsigned int);

    virtual void *Alloc(unsigned int, const char *, unsigned int, unsigned int, unsigned int);

    virtual void Free(void *, unsigned int);

    static void *_StackAllocationFunction(unsigned int, unsigned int *, void *);

    static void _StackAllocationFreeFunction(void *, void *);

    DataSystemPS3AllocatorForCompressionCodec();

    virtual ~DataSystemPS3AllocatorForCompressionCodec();
};

/// What DataBufferManager::GetDataBufferInfo reports about one of its buffers.
struct tDataBufferInfo
{
    int _BufferSize;
};

} // namespace DataSystem

#endif // DATAMAN_DATATRACKING_DATABUFFER_H
