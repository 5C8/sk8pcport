// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The data buffer manager (DataSystem::DataBufferManager): the buffers a data tracker's frames are written to,
/// addressed by buffer id and byte location.

#include "dataman/datatracking/databuffer.h"
#include "dataman/datatracking/databuffermanager.h"
#include "xcore/impl/memory.h"

namespace DataSystem {

/**
  \brief Creates a manager with no buffers.
*/
// 0x83924828
DataBufferManager::DataBufferManager()
{
}

/**
  \brief Frees every buffer (SimpleDataBuffer objects only; their memory belongs to whoever added them).
*/
// 0x83924848
DataBufferManager::~DataBufferManager()
{
    for (tDataBufferContainer::iterator it = mBuffers.begin(), itEnd = mBuffers.end(); it != itEnd; ++it)
        delete *it;

    mBuffers.clear();
}

/**
  \brief Writes data into one of the buffers.
  \param buffer    The buffer id.
  \param location  The byte offset in the buffer.
  \param pdata     The data.
  \param size      Its size in bytes.
  \return          The number of bytes written.
*/
// 0x83924898
int DataBufferManager::WriteDataToBuffer(const int buffer, const int location, const void *pdata, const int size)
{
#line 61
    XCORE_ASSERT(buffer < GetNumBuffers());
    return mBuffers[buffer]->WriteData(location, pdata, size);
}

/**
  \brief Copies data out of one of the buffers.
  \param dest      Where to copy to.
  \param bufferID  The buffer id.
  \param location  The byte offset in the buffer.
  \param size      The number of bytes.
*/
// 0x83921920
void DataBufferManager::RetrieveMemory(void *dest, const int bufferID, const int location, const int size) const
{
    mBuffers[bufferID]->RetrieveMemory(dest, location, size);
}

/**
  \brief Reports the size of one of the buffers.
  \param bufferID       The buffer id.
  \param outBufferInfo  Receives the buffer's size.
*/
// 0x83924930
void DataBufferManager::GetDataBufferInfo(const int bufferID, tDataBufferInfo &outBufferInfo) const
{
    outBufferInfo._BufferSize = GetBufferSize(bufferID);
}

// 0x83921990
const int DataBufferManager::GetNumBuffers() const
{
    return mBuffers.size();
}

/**
  \brief Returns the size in bytes of one of the buffers.
  \param buffer  The buffer id.
*/
// 0x839219A8
int DataBufferManager::GetBufferSize(const int buffer) const
{
#line 86
    XCORE_ASSERT(buffer < GetNumBuffers());
    return mBuffers[buffer]->GetBufferSize();
}

/**
  \brief Adds a buffer of permanent data system memory; its id is the number of buffers before the call.
  \param size  The size of the buffer in bytes.
*/
// 0x83929910
void DataBufferManager::Add(int size)
{
    // The binary calls the core allocator directly: DataSys_Alloc is inlined in the dataman_lib bulk unit.
    char *data = static_cast<char *>(DataSys_Alloc(size, "DataBuffer", kMemoryAllocation_Perm));
    mBuffers.push_back(new SimpleDataBuffer(data, size));
}

} // namespace DataSystem
