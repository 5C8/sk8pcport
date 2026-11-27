// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ChunkService: interface of the FESL chunk service (downloading data in chunks).

#ifndef FESL_CHUNKSERVICE_H
#define FESL_CHUNKSERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "service.h"

namespace Fesl {

class ServiceHubImpl;
class Transaction;

/// Interface of the FESL chunk service: its transactions fetch the next chunk of data
/// (CHUNK_TXN_GET_NEXT_CHUNK) or expire all chunks (CHUNK_TXN_EXPIRE_ALL_CHUNKS).
class ChunkService : public Service
{
public:
    virtual ~ChunkService();

    virtual void GetNextChunk(Transaction *) = 0;

    virtual void ExpireAllChunks(Transaction *) = 0;
};

/// Creates the chunk service implementation (ChunkServiceImpl) for a service hub.
Service *CreateChunkService(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_CHUNKSERVICE_H
