// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ChunkServiceImpl: the Fesl chunk service ("chunk": fetch the next chunk of a chunked response, expire
/// all chunks).

#include "fesl/chunkservice.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/serviceimpl.h"

#include <string.h>

namespace Fesl {

// The service's name in its transaction kinds.
const char *CHUNK_SERVICE_NAME = "chunk";




// The service's transactions (named here and again by ChunkServiceImpl::Init).





TransactionKind CHUNK_TXN_GET_NEXT_CHUNK(CHUNK_SERVICE_NAME, "GetNextChunk");
TransactionKind CHUNK_TXN_EXPIRE_ALL_CHUNKS(CHUNK_SERVICE_NAME, "ExpireAllChunks");

// The service's transaction kinds, NULL-terminated (GetTransactionKind looks a TXN name up in them).
const TransactionKind *gFeslChunkServiceTxnKinds[3] =
{
    &CHUNK_TXN_GET_NEXT_CHUNK,
    &CHUNK_TXN_EXPIRE_ALL_CHUNKS
};

/// Implementation of the chunk service: GetNextChunk and ExpireAllChunks only fill the transaction (kind
/// 'chnk' with the "TXN" name of CHUNK_TXN_GET_NEXT_CHUNK / CHUNK_TXN_EXPIRE_ALL_CHUNKS).
class ChunkServiceImpl : private ChunkService, private ServiceImpl
{
    friend Service *CreateChunkService(ServiceHubImpl *shi);
    static bool mInitialized;
    /// Creates the service and initializes its transaction kinds.
    // 0x8325BCD8
    ChunkServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
        Init();
    }
    // 0x8325BD48
    void Init()
    {
        if (!mInitialized)
        {
            CHUNK_TXN_GET_NEXT_CHUNK.Init(CHUNK_SERVICE_NAME, "GetNextChunk");
            CHUNK_TXN_EXPIRE_ALL_CHUNKS.Init(CHUNK_SERVICE_NAME, "ExpireAllChunks");
            mInitialized = true;
        }
    }
    /// Starts a transaction of this service: cleared, kind 'chnk', its name in the "TXN" field.
    // 0x8325BE10
    void InitTxn(Transaction *ft, const char *txnType)
    {
        ft->Clear();
        ft->SetKind('chnk');
        ft->AddString("TXN", txnType);
    }
    // 0x8325BDD0
    virtual void GetNextChunk(Transaction *ft)
    {
        InitTxn(ft, CHUNK_TXN_GET_NEXT_CHUNK.GetTransactionName());
    }
    // 0x8325BE68
    virtual void ExpireAllChunks(Transaction *ft)
    {
        InitTxn(ft, CHUNK_TXN_EXPIRE_ALL_CHUNKS.GetTransactionName());
    }
    // 0x8325BEA8
    virtual Transactor *GetTransactor()
    {
        return GetServiceHubImpl()->GetFeslConnTransactor();
    }
    // 0x8325BEF0
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)
    {
        char txnName[32];

        if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        {
            return NULL;
        }
        for (const TransactionKind *const *ftkpp = gFeslChunkServiceTxnKinds; *ftkpp != NULL; ++ftkpp)
        {
            const char *curName = (*ftkpp)->GetTransactionName();
            if (strcmp(curName, txnName) == 0)
            {
                return *ftkpp;
            }
        }
        return NULL;
    }
};

bool ChunkServiceImpl::mInitialized;  // Whether the transaction kinds are initialized (Init, once for all instances).






/// Creates the chunk service of a service hub.
// 0x83224A10
Service *CreateChunkService(ServiceHubImpl *shi)
{
    return static_cast<ChunkService *>(new ChunkServiceImpl(shi));
}

// 0x83224A80
ChunkService::~ChunkService()
{
}

} // namespace Fesl
