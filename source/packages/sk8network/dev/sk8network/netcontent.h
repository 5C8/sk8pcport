// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Uploaded content: CRCs, the folder, name, stat key and blob type of each content type, and the
/// chunk and batch arithmetic of uploads.

#ifndef NETCONTENT_H
#define NETCONTENT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netmessages.h"
#include "fesl/blobservice.h"    // Fesl::BlobType, Fesl::BlobFormat

namespace Sk8 {
namespace Net {

unsigned int GetCRC(const void *data, unsigned int bytes);

const char *GetContentFolder(ContentType type);

const char *GetContentName(ContentType type);

const char *GetContentStatKey(ContentType type);

ContentType GetContentType(Fesl::BlobType type);

Fesl::BlobType GetBlobType(ContentType type);

Fesl::BlobFormat GetBlobFormat(ContentType type);

const char *GetContentAttrib(ContentAttribute attrib);

/**
  \brief The byte offset of an upload chunk in the uploaded data.
  \param chunkId  Index of the chunk.
  \return         chunkId * MAX_UPLOAD_CHUNK_SIZE.
*/
// 0x82C1D420
inline unsigned int GetChunkOffset(unsigned int chunkId)
{
    return chunkId * MAX_UPLOAD_CHUNK_SIZE;
}

/**
  \brief The number of upload chunks data of a size takes (the last one may be partly filled).
  \param size  Size of the data in bytes.
  \return      The chunk count.
*/
// 0x82C1D430
inline unsigned int GetChunkCount(unsigned int size)
{
    unsigned int chunkCount = size / MAX_UPLOAD_CHUNK_SIZE;
    return (chunkCount * MAX_UPLOAD_CHUNK_SIZE == size) ? chunkCount : chunkCount + 1;
}

/**
  \brief The number of upload batches a number of chunks takes (the last one may be partly filled).
  \param chunkCount  Number of chunks.
  \return            The batch count.
*/
// 0x82C1D458
inline unsigned int GetBatchCount(unsigned int chunkCount)
{
    unsigned int batchCount = chunkCount / MAX_UPLOAD_BATCH_SIZE;
    return (batchCount * MAX_UPLOAD_BATCH_SIZE == chunkCount) ? batchCount : batchCount + 1;
}

} // namespace Net
} // namespace Sk8

#endif // NETCONTENT_H
