// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The data tracking system's byte buffers: SimpleDataBuffer (write and read by offset) and DataBuffer (owns its memory).

#include "dataman/datatracking/databuffer.h"

#include "rw/core/stdc/string.h"

namespace DataSystem {

/**
  \brief Copies data into the buffer at a byte offset (asserting it fits).
  \param location  The byte offset to write at.
  \param pdata     The data.
  \param size      Its size in bytes (nothing is written when it is not positive).
  \return          size.
*/
// 0x8391F400
int SimpleDataBuffer::WriteData(int location, const void *pdata, int size)
{
#line 24
    XCORE_ASSERT_MSG(size >= 0, "Attempting to write Negative amount! (Write Size = %d)", size);

    if (size > 0)
    {
#line 28
        XCORE_ASSERT_MSG(location >= 0, "Can't write to a negative location(%d)\n", location);
        XCORE_ASSERT_MSG(location + size <= mBufferSize, "Attempt to write is larger than the buffer is sized for (Current location = %d, Write size = %d, Buffer Size = %d, Buffer Required = %d", location, size, mBufferSize, location + size);
        XCORE_ASSERT_MSG(&mData[location] != NULL, "The databuffer at this location is NULL !?? (Location = %d\n", location);
        XCORE_ASSERT_MSG(pdata != NULL, "Source Data is NULL!");
        rw::core::stdc::MemCopy(&mData[location], pdata, size);
    }

    return size;
}

/**
  \brief Copies data out of the buffer.
  \param dest      Where to copy to.
  \param location  The byte offset to read at.
  \param size      The number of bytes.
*/
// 0x8391F520
void SimpleDataBuffer::RetrieveMemory(void *dest, const int location, const int size) const
{
    rw::core::stdc::MemCopy(dest, &mData[location], size);
}

/**
  \brief Allocates the buffer's memory (permanent data system memory); the buffer starts empty.
  \param bufsize  The size of the buffer in bytes.
*/
// 0x83921848
DataBuffer::DataBuffer(int bufsize)
: SimpleDataBuffer(NULL, bufsize)
{
    _SetData(static_cast<char *>(DataSys_Alloc(bufsize, "DataBuffer", kMemoryAllocation_Perm)));
    Init();
}

/**
  \brief Frees the buffer's memory and empties it.
*/
// 0x839218B8
void DataBuffer::Purge()
{
    if (mData != NULL)
        DataSys_Free(mData);
    mData = NULL;
    Init();
}

} // namespace DataSystem
