// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::TransactorImpl: sends transactions over an AriesTransport (Base64 fragments for large ones), keeps the
/// outstanding TransactionStates (responses, callbacks, timeouts, debug error overrides) and routes unsolicited
/// transactions to the async callbacks.

#include "lobbybase64.h"
#include "lobbytagfield.h"
#include "fesl/connection.h"
#include "fesl/debug.h"
#include "fesl/feslgeneral.h"
#include "fesl/hubsingle.h"
#include "fesl/service.h"
#include "fesl/threads.h"
#include "fesl/transaction.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/statemachine.h"
#include "fesl/internal/titleparametersimpl.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/internal/transactorpacketize.h"
#include "fesl/juice/juiceplasmaapi.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

namespace Fesl {

// The transaction kinds whose chunked results arrive as CHUNK_TXN_GET_NEXT_CHUNK (defined by their services).
extern TransactionKind CLUB_TXN_LIST_CLUBS;
extern TransactionKind BLOB_TXN_LIST_BLOB_INFO;
extern TransactionKind BLOB_TXN_GET_TOP_N_DOWNLOADS;
extern TransactionKind BLOB_TXN_GET_TOP_N_RATINGS;
extern TransactionKind CHUNK_TXN_GET_NEXT_CHUNK;

enum
{
    kTxnStateIdle = 0, kTxnStatePending = 1, kTxnStateComplete = 2,  // TransactionState::mState: free/unsent, sent, answered
    kMaxAsyncCallbacks = 32,                                          // the size of mAsyncCallbacks
    kNonblockTimeoutMillis = 10000,                                   // the timeout of Nonblock(request)
    kFragmentHeaderRoom = 32                                          // room in a fragment for its fields beside the data
};




/// The async callback of a transaction whose results come as chunks: the one registered for the transaction named
/// by the chunk's "chunkTxn" field.
// 0x83247778
AsyncCallback *TransactorImpl::FindChunkAsyncCallback(const char *chunkTxn)
{
    if (strcmp(chunkTxn, CLUB_TXN_LIST_CLUBS.GetTransactionName()) == 0)

        return FindAsyncCallback(&CLUB_TXN_LIST_CLUBS);

    else if (strcmp(chunkTxn, BLOB_TXN_LIST_BLOB_INFO.GetTransactionName()) == 0)

        return FindAsyncCallback(&BLOB_TXN_LIST_BLOB_INFO);

    else if (strcmp(chunkTxn, BLOB_TXN_GET_TOP_N_DOWNLOADS.GetTransactionName()) == 0)

        return FindAsyncCallback(&BLOB_TXN_GET_TOP_N_DOWNLOADS);

    else if (strcmp(chunkTxn, BLOB_TXN_GET_TOP_N_RATINGS.GetTransactionName()) == 0)

        return FindAsyncCallback(&BLOB_TXN_GET_TOP_N_RATINGS);

    return NULL;
}



/// A transactor for the given hub: room for the title's default number of simultaneous transactions.
// 0x83247888
TransactorImpl::TransactorImpl(ServiceHubImpl *shi)
{
    mCurrentTid = 0;
    mCurrentAsyncTid = 0;
    mNumAsyncCallbacks = 0;
    mSoonestTimeout = 0;
    mPendingDebugErrors = 0;
    mTransport = NULL;
    mPacketize = NULL;
    mServiceHub = shi;

    unsigned int defaultMaxTxnCount = mServiceHub->GetTitleParameters()->GetFrameworkParameters()->GetDefaultMaxSimultaneousTransactionCount();
    mTransactions.reserve(defaultMaxTxnCount);
    for (unsigned int i = 0; i < defaultMaxTxnCount; i++)
        mTransactions.push_back();
    mStateMachine = StateMachine::Create();
    mCallbackNestLevel = 0;
}

// 0x83247A68
TransactorImpl::~TransactorImpl()
{
    delete mStateMachine;
    mStateMachine = NULL;
}
/// The socket connected.
// 0x83247BB0
void TransactorImpl::ConnMade()
{
    Debug::Instance()->Log("conn made\n");
    mStateMachine->ChangeState(kFeslConnConnected, NULL);
}

// 0x83247C30
void TransactorImpl::ConnBroken()
{
    Debug::Instance()->Log("conn broken\n");
    mStateMachine->ChangeState(kFeslConnDisconnected, NULL);
}
/// The connection failed: the state machine gets the error with the change.
// 0x83247CB0
void TransactorImpl::ConnError(int err)
{
    ErrorEvent evt(err);
    Debug::Instance()->Logf(0, "conn err %d\n", err);
    mStateMachine->ChangeState(kFeslConnDisconnected, &evt);
}
/// A packet arrived: fragments are reassembled, requests go to the async callbacks, responses to their state.
// 0x83247D60
void TransactorImpl::PacketArrived(AriesPacket &fap)
{
    Transaction ft;
    ft.SetBuffer(fap.mBody);
    ft.SetSize(fap.mSize);
    ft.SetCode(fap.mCode);
    ft.SetKind(fap.mKind);
    ft.SetAddress(&fap.mAddress);
    ft.SetErrorCode(mPacketize->GetErrorCode(&ft));

    int tid = mPacketize->GetTransactionId(&ft);
    ft.SetId(tid);

    // A fragment: kept until the transaction is complete (PacketArrived gets that then).
    if (mPacketize->IsFragment(&ft))
    {
        if (!DefragmentTransaction(&ft, tid))
        {

            DiscardFragment(fap);
        }
        return;
    }

    // Unsolicited.
    if ((tid == 0) || mPacketize->IsIncomingRequest(&ft))
    {


        LogPacket(fap, "<-A");
        AsyncEventCallback(&ft);
        return;
    }

    TransactionState *fts = FindTxnState(tid);
    if (fts == NULL)
    {
        // No request with this id: maybe an async callback wants it.


        LogPacket(fap, "<-U");
        if (!AsyncEventCallback(&ft))
        {
            Debug::Instance()->Logf(0, "Error: Unknown inbound txn (tid %d not found).  Dropping txn...\n", tid);
        }

        return;
    }

    if (fts->mResponse != NULL)
    {
        LogPacket(fap, "<-B");

        // A Block: the response goes into its response transaction.

        fts->mResponse->SetCode(ft.GetCode());
        fts->mResponse->SetKind(ft.GetKind());
        fts->mResponse->SetErrorCode(ft.GetErrorCode());

        if (!fts->mResponse->IsBufferReady())
        {

            fts->mResponse->AddRawData(fap.mBody, fap.mSize);
        }
        else if (fts->mResponse->GetSize() < fap.mSize)
        {
            // Too large for the caller's buffer: an internal one grows.


            if (fts->mResponse->IsInternallyAllocating())

                fts->mResponse->AddRawData(fap.mBody, fap.mSize);
            else

                fts->mResponse->SetErrorCode(ERR_BUFFER_TOO_SMALL);
        }
        else
        {
            fts->mResponse->SetUsed(fap.mSize);
            memcpy(fts->mResponse->GetBuffer(), fap.mBody, fap.mSize);
        }

        fts->mState = kTxnStateComplete;
        return;
    }

    // A Nonblock.


    LogPacket(fap, fts->HasCallback() ? "<-N" : "<-O");

    if (fts->HasCallback())
    {
        // Callbacks may not Block (Block checks the nesting level).

        mCallbackNestLevel++;
        fts->DoCallback(&ft);
        mCallbackNestLevel--;
    }

    ReleaseTxnState(fts);



}


/// Logs a packet ("note req|res kind code {fields}"), in lines of the string's capacity.
// 0x832481D0
void TransactorImpl::LogPacket(AriesPacket &fap, const char *note)
{
    if ((Debug::Instance() == NULL) || !Debug::Instance()->HasLogger())
        return;

    char strBuf[256];
    plasma_eastl::fixed_string<char,256,1> str;

    if (note != NULL)
    {
        sprintf(strBuf, "%s ", note);
        str.append(strBuf);
    }

    if ((fap.mCode & 0x80000000) != 0)
    {
        if ((fap.mCode & 0x40000000u) != 0)

            str.append("req ");

        else

            str.append("res ");
    }

    char ch0 = (fap.mKind >> 24) & 0xff;
    char ch1 = (fap.mKind >> 16) & 0xff;
    char ch2 = (fap.mKind >> 8) & 0xff;
    char ch3 = fap.mKind & 0xff;
    if (isprint(ch0) && isprint(ch1) && isprint(ch2) && isprint(ch3))
    {
        sprintf(strBuf, "%c%c%c%c ", ch0, ch1, ch2, ch3);
        str.append(strBuf);
    }
    else
    {
        sprintf(strBuf, "0x%02x%02x%02x%02x ", ch0, ch1, ch2, ch3);
        str.append(strBuf);
    }
    if (fap.mCode != 0)
    {
        sprintf(strBuf, "0x%08x ", fap.mCode);
        str.append(strBuf);
    }

    // The fields.
    str.append("{");
    const char *data = fap.mBody;
    bool first = true;
    for (;;)
    {
        char buf[128];
        int len = TagFieldGetRaw(data, buf, sizeof(buf), "");
        if (len == 0)

            break;

        // A full line is logged first.
        const char *prefix = first ? "" : ", ";
        sprintf(strBuf, "%s%.120s", prefix, buf);
        if (str.size() + strlen(strBuf) >= str.capacity())
        {
            Debug::Instance()->Log(str.c_str());
            str.clear();
        }
        str.append(strBuf);
        data += len;
        if (*data == '\n')
        {
            data++;
            first = false;
        }
        else
        {

            first = true;
        }

    }
    str.append("}\n");
    Debug::Instance()->Log(str.c_str());

}





/// An unsolicited transaction: the async callback of its kind gets it (for a chunk, the one of the transaction it
/// belongs to). False if there is none.
// 0x832485C8
bool TransactorImpl::AsyncEventCallback(Transaction *ft)
{
    Service *fs = mPacketize->GetService(mServiceHub, ft);
    if (fs == NULL)
    {
        char txnstr[32] = "";
        ft->GetString("TXN", txnstr, sizeof(txnstr));
        Debug::Instance()->Logf(0, "Received serviceless TXN: %s\n", txnstr);
        FESL_VERIFY(false && "Received serviceless TXN");
        return false;
    }

    const TransactionKind *ftk = fs->GetTransactionKind(ft);

    if (ftk == NULL)
    {

        FESL_VERIFY(false && "Unknown transaction");
        return false;
    }

    AsyncCallback *fac = NULL;
    if (*ftk == CHUNK_TXN_GET_NEXT_CHUNK)
    {
        const unsigned int MAX_TXN_NAME_LEN = 32;
        char buffer[MAX_TXN_NAME_LEN] = "";
        ft->GetString("chunkTxn", buffer, MAX_TXN_NAME_LEN);
        fac = FindChunkAsyncCallback(buffer);
    }
    else
    {
        fac = FindAsyncCallback(ftk);
    }

    if (fac != NULL)
    {
        mCallbackNestLevel++;
        fac->mFunctor(ft, fac->mUserData);
        mCallbackNestLevel--;
        return true;
    }

    return false;
}




/// A fragment that cannot be reassembled: only logged.
// 0x83248890
void TransactorImpl::DiscardFragment(AriesPacket &fap)
{

    LogPacket(fap, "<-[bad]");
}



/// Adds a fragment to the TransactionState of its transaction (an async one gets a state of its own, kept in
/// mCurrentAsyncTid); the state is released when the transaction is complete. False if there is no state.
// 0x832488C8
bool TransactorImpl::DefragmentTransaction(Transaction *ft, int tid)
{
    TransactionState *fts = NULL;

    // A response.
    if (tid != 0)
    {

        fts = FindTxnState(tid);
    }
    else
    {
        if (mCurrentAsyncTid != 0)
        {
            // The async transaction being reassembled.
            fts = FindTxnState(mCurrentAsyncTid);
        }
        else
        {
            // A new async transaction.
            fts = ReserveTxnState();
            if (fts != NULL)
            {
                mCurrentAsyncTid = fts->mId;
            }
            else
            {
                FESL_VERIFY(false && "Could not reserve transactionState to re-assemble framgented async packet");
                return false;
            }
        }
    }


    if (fts == NULL)
    {
        FESL_VERIFY(false && "Couldn't find TransactionState for fragmented packet reassembly!");
        return false;
    }


    if (ProcessFragmentedPacket(ft, fts))
    {

        ReleaseTxnState(fts);
    }

    return true;
}

/// Decodes a fragment's Base64 "data" into the state's reassembly buffer; when the transaction is complete it is
/// passed to PacketArrived as one packet (true).
// 0x83248A68
bool TransactorImpl::ProcessFragmentedPacket(Transaction *t, TransactionState *fts)
{
    AllocNamePusher tempMemPusher("TransactorImpl::ProcessFragmentedPacket");

    IncomingFragmentData *ifd = fts->mFragmentData;

    // The first fragment: the buffer for the whole transaction.
    if (ifd == NULL)
    {
        ifd = new IncomingFragmentData();
        fts->mFragmentData = ifd;
        ifd->mNaturalSize = mPacketize->GetFragmentSize(t);
        ifd->mBuffer = (char *)AllocatorImpl::InternalInstance()->Alloc(ifd->mNaturalSize + 4, ALLOCATION_TYPE_LARGE_INBOUND_PACKET);
    }

    // Decode this fragment's part.
    char *encodedData = (char *)AllocatorImpl::InternalInstance()->Alloc(t->GetSize(), ALLOCATION_TYPE_DEFAULT);
    t->GetString("data", encodedData, t->GetSize());
    unsigned int len = strlen(encodedData);
    FESL_VERIFY((len & 0x3) == 0);
    unsigned int decodeLen = len / 4 * 3;
    int result = LobbyBase64Decode(len, encodedData, ifd->mBuffer + ifd->mBufferPos);
    FESL_VERIFY(result);
    ifd->mBufferPos += decodeLen;
    AllocatorImpl::InternalInstance()->Free(encodedData, ALLOCATION_TYPE_DEFAULT);

    // More to come?
    if (ifd->mBufferPos < ifd->mNaturalSize)
        return false;

    AriesPacket fap;
    fap.mKind = t->GetKind();
    fap.mCode = t->GetCode();
    fap.mCode &= ~0x20000000;  // no longer a fragment
    fap.mBody = ifd->mBuffer;
    fap.mSize = ifd->mNaturalSize;
    fap.mAddress = *t->GetAddress();
    PacketArrived(fap);
    return true;
}

/// Sends req and waits (pumping the hub) for its response in res; res gets an error code when req cannot be sent.
// 0x83248DE8
void TransactorImpl::Block(Transaction *req, Transaction *res, unsigned long timeoutMillis)
{
    res->Clear();
    if (req->IsInError())
    {
        FESL_VERIFY(false && "Error in Transactor::Block.  ERR_REQUEST_IN_ERROR");
        res->SetErrorCode(ERR_REQUEST_IN_ERROR);
        return;
    }
    if (req->GetAllowedServiceState() != mStateMachine->GetState())
    {
        FESL_VERIFY(false && "Error in Transactor::Block.  ERR_BAD_SERVICE_STATE");
        res->SetErrorCode(ERR_BAD_SERVICE_STATE);
        return;
    }
    if (mCallbackNestLevel != 0)
    {
        FESL_VERIFY(false && "Error in Transactor::Block.  ERR_NO_BLOCK_FROM_COMPLETION");
        res->SetErrorCode(ERR_NO_BLOCK_FROM_COMPLETION);
        return;
    }
    TransactionState *fts = ReserveTxnState();
    fts->mResponse = res;
    SetTimeout(fts, timeoutMillis);

    mPacketize->SetTransactionId(req, fts->mId);
    req->SetId(fts->mId);
    res->SetId(fts->mId);
    fts->mState = kTxnStatePending;

    req->SetCode(mPacketize->GetOutgoingCode(req, true, false));

    // A debug error override is returned by Idle instead of sending.
    int error = ERR_OK;
    if ((fts->mDebugOverrideError = Juice::PlasmaApi::cPlasmaBase::Instance()->GetDebugError(req, mPacketize->GetService(ServiceHubImpl::Instance(), req))) == 0)
        error = Send(req, "->B");
    else
        mPendingDebugErrors++;





    if (error != ERR_OK)
    {
        FESL_VERIFY(false && "Error in Transactor::Block.  ERR_SEND_TRANSMISSION_FAILED");
        res->SetErrorCode(ERR_SEND_TRANSMISSION_FAILED);
        return;
    }

    // Wait for the response (or the timeout, or the connection's end).
    for (;;)
    {

        HubSingle::Idle();
        Threads::Instance()->Sleep(10);

        if (HubSingle::ConnInstance()->GetStatus() == CONNECTION_NONE)
        {


            break;
        }

        // Answered, or timed out (ErrorOut).



        if ((fts->mState == kTxnStateComplete) || (fts->mState == kTxnStateIdle))
        {
            ReleaseTxnState(fts);
            break;
        }
    }


}
/// Nonblock with a plain function callback.
// 0x832491F8
void TransactorImpl::Nonblock(Transaction *request, void (*cb)(Transaction *, void *), void *userData, unsigned long timeoutMillis)
{
    Functor2<Transaction *,void *> func(cb);
    Nonblock(request, func, userData, timeoutMillis);
}
/// Sends req; the functor gets the response (or, from the next Idle, an error transaction when req cannot be sent).
// 0x83249288
void TransactorImpl::Nonblock(Transaction *req, Functor2<Transaction *,void *> &functor, void *userData, unsigned long timeoutMillis)
{
    FESL_VERIFY(functor.IsValid());

    if (!functor.IsValid())
    {
        // No callback: as Nonblock(req).

        Nonblock(req);
        return;
    }

    if (req->IsInError())
    {
        FESL_VERIFY(false && "Error in TransactorImpl::Nonblock: ERR_REQUEST_IN_ERROR");
        mNonBlockError.AddNewErrorCase(ERR_REQUEST_IN_ERROR, functor, userData);
        return;
    }
    if (req->GetAllowedServiceState() != mStateMachine->GetState())
    {
        FESL_VERIFY(false && "Error in TransactorImpl::Nonblock: ERR_BAD_SERVICE_STATE");
        mNonBlockError.AddNewErrorCase(ERR_BAD_SERVICE_STATE, functor, userData);
        return;
    }
    TransactionState *fts = ReserveTxnState();
    SetTimeout(fts, timeoutMillis);
    fts->mFunctor = functor;
    fts->mUserData = userData;
    fts->mState = kTxnStatePending;

    mPacketize->SetTransactionId(req, fts->mId);
    req->SetId(fts->mId);
    req->SetCode(mPacketize->GetOutgoingCode(req, true, false));


    int error = ERR_OK;
    if ((fts->mDebugOverrideError = Juice::PlasmaApi::cPlasmaBase::Instance()->GetDebugError(req, mPacketize->GetService(ServiceHubImpl::Instance(), req))) == 0)
        error = Send(req, "->N");
    else
        mPendingDebugErrors++;





    if (error != ERR_OK)
    {
        FESL_VERIFY(false && "Error in TransactorImpl::Nonblock: ERR_SEND_TRANSMISSION_FAILED");
        mNonBlockError.AddNewErrorCase(ERR_SEND_TRANSMISSION_FAILED, functor, userData);
    }



}




/// Sends request without a callback (its response is dropped); returns the error.
// 0x832496B0
int TransactorImpl::Nonblock(Transaction *request)
{
    if (request->IsInError())
    {
        FESL_VERIFY(false && "Error in TransactorImpl::Nonblock: ERR_REQUEST_IN_ERROR");
        return ERR_REQUEST_IN_ERROR;
    }

    if (request->GetAllowedServiceState() != mStateMachine->GetState())
    {
        FESL_VERIFY(false && "Error in TransactorImpl::Nonblock: ERR_BAD_SERVICE_STATE");
        return ERR_BAD_SERVICE_STATE;
    }

    TransactionState *fts = ReserveTxnState();
    SetTimeout(fts, kNonblockTimeoutMillis);
    fts->mState = kTxnStatePending;

    mPacketize->SetTransactionId(request, fts->mId);
    request->SetId(fts->mId);
    request->SetCode(mPacketize->GetOutgoingCode(request, true, false));


    int error = ERR_OK;
    if ((fts->mDebugOverrideError = Juice::PlasmaApi::cPlasmaBase::Instance()->GetDebugError(request, mPacketize->GetService(ServiceHubImpl::Instance(), request))) == 0)
        error = Send(request, "->O");
    else
        mPendingDebugErrors++;




    FESL_VERIFY(error == ERR_OK && "Error in TransactorImpl::Nonblock: ERR_SEND_TRANSMISSION_FAILED");
    return error;
}






/// Sends the response to a request from the server (req keeps the request's id).
// 0x83249978
int TransactorImpl::Respond(Transaction *req)
{
    if (req->IsInError())
    {
        FESL_VERIFY(false && "Error in TransactorImpl::Respond: ERR_REQUEST_IN_ERROR");
        return ERR_REQUEST_IN_ERROR;
    }
    if (req->GetAllowedServiceState() != mStateMachine->GetState())
    {
        FESL_VERIFY(false && "Error in TransactorImpl::Respond: ERR_BAD_SERVICE_STATE");
        return ERR_BAD_SERVICE_STATE;
    }

    mPacketize->SetTransactionId(req, req->GetId());
    req->SetCode(mPacketize->GetOutgoingCode(req, false, false));


    int error = ERR_OK;
    if (Juice::PlasmaApi::cPlasmaBase::Instance()->GetDebugError(req, mPacketize->GetService(ServiceHubImpl::Instance(), req)) == 0)
        error = Send(req, "->R");
    else
        mPendingDebugErrors++;




    FESL_VERIFY(error == ERR_OK && "Error in TransactorImpl::Nonblock: ERR_SEND_TRANSMISSION_FAILED");
    return error;
}



/// Sends req: fragmented when the packetizer says so, else queued behind earlier queued packets, or when the
/// transport cannot take it now.
// 0x83249C18
int TransactorImpl::Send(Transaction *req, const char *logPrefix)
{
    if (mPacketize->ShouldFragment(req))
    {
        AriesPacket fap;
        bool bAriesBufferAllocated = GetAriesPacketFromTransaction(fap, req);
        LogPacket(fap, logPrefix);

        if (bAriesBufferAllocated)
        {

            AllocatorImpl::InternalInstance()->Free(fap.mBody, ALLOCATION_TYPE_TEMPORARY_USE);
        }

        return FragmentOutbound(req);
    }
    else if (mSendQueue.NumElements() != 0)
    {
        // Keep the order.
        return QueuePacket(req);
    }
    else
    {

        int senderr = SendTransaction(req, logPrefix, mTransport);
        if (senderr < 0)

            return QueuePacket(req);
        // (Sent.)
        else

            return ERR_OK;
    }

}





/// Queues req as fragments: its record in Base64, cut into "size"/"data" transactions of the fragmentation size.
// 0x83249D90
int TransactorImpl::FragmentOutbound(Transaction *req)
{
    AllocNamePusher tempMemPusher("TransactorImpl::FragmentOutbound");

    // The whole record in Base64.




    unsigned int origSize = req->GetUsed();
    unsigned int base64Size = ((origSize + 2) / 3) * 4;
    char *base64Buf = (char *)AllocatorImpl::InternalInstance()->Alloc(base64Size + 1, ALLOCATION_TYPE_DEFAULT);

    if (!req->IsInternallyContiguous())
    {
        memset(base64Buf, 0, base64Size + 1);
        req->Encode64TransactionToContiguousBuffer(base64Buf, base64Size + 1);
    }
    else
        LobbyBase64Encode(origSize, req->GetBuffer(), base64Buf);

    // The fragment transaction: req's header, a fragment code.

    Transaction frag;
    frag.SetAddress(req->GetAddress());
    frag.SetAllowedServiceState(req->GetAllowedServiceState());
    frag.SetMode(req->GetMode());
    frag.SetId(req->GetId());
    frag.SetKind(req->GetKind());
    frag.SetErrorCode(req->GetErrorCode());
    frag.SetCode(mPacketize->GetOutgoingCode(&frag, true, true));
    unsigned int fragmentSize = ServiceHubImpl::Instance()->GetTitleParameters()->GetFrameworkParameters()->GetPacketFragmentationSize();
    char *fragBuf = (char *)AllocatorImpl::InternalInstance()->Alloc(fragmentSize, ALLOCATION_TYPE_DEFAULT);
    frag.SetBuffer(fragBuf);
    frag.SetSize(fragmentSize);

    // The data of a fragment leaves room for its fields.
    unsigned int pos = 0;
    unsigned int slopSafeSize = fragmentSize - kFragmentHeaderRoom;
    FESL_VERIFY(slopSafeSize < ServiceHubImpl::Instance()->GetTitleParameters()->GetFrameworkParameters()->GetPacketFragmentationSize());
    while (pos < base64Size)
    {
        unsigned int remaining = base64Size - pos;
        char *curChunk = base64Buf + pos;
        unsigned int chunkSize = (remaining > slopSafeSize) ? slopSafeSize : remaining;
        char chunkEnd = curChunk[chunkSize];
        curChunk[chunkSize] = '\0';

        fragBuf[0] = '\0';
        frag.AddInt("size", base64Size);
        frag.AddString("data", curChunk);
        QueuePacket(&frag);

        curChunk[chunkSize] = chunkEnd;
        pos += chunkSize;
    }


    AllocatorImpl::InternalInstance()->Free(base64Buf, ALLOCATION_TYPE_DEFAULT);
    AllocatorImpl::InternalInstance()->Free(fragBuf, ALLOCATION_TYPE_DEFAULT);
    return ERR_OK;
}



/// Queues a copy of req (the Transaction followed by its record) in the send queue; Idle sends it.
// 0x8324A1E8
int TransactorImpl::QueuePacket(Transaction *req)
{
    unsigned int dataSize = strlen(req->GetBuffer()) + 1;
    unsigned int size = dataSize + sizeof(Transaction);
    char *buf = (char *)mSendQueue.Append(size);
    Transaction *t = (Transaction *)buf;
    *t = *req;

    char *data = buf + sizeof(Transaction);
    t->SetBuffer(data);
    strncpy(data, req->GetBuffer(), dataSize);

    return ERR_OK;
}


/// Fills fap from req; true when the record had to be copied into a temporary buffer (the caller frees fap.mBody).
// 0x8324A2B8
bool TransactorImpl::GetAriesPacketFromTransaction(AriesPacket &fap, Transaction *req)
{
    bool allocatedCopyOfTxnBuffer = false;

    fap.mKind = req->GetKind();
    fap.mCode = req->GetCode();

    if (!req->IsInternallyContiguous())
    {
        // Several internal buffers: copied into one.


        FESL_VERIFY(false && "Warning: Inefficeint use of dynamic transaction, consider increasing the size to at least the packet fragmentation size.");
        unsigned int txnBytesUsed = req->GetUsed();
        fap.mBody = (char *)AllocatorImpl::InternalInstance()->Alloc(txnBytesUsed + 1, ALLOCATION_TYPE_TEMPORARY_USE);
        req->GetCopyOfBuffer(fap.mBody, txnBytesUsed);
        fap.mBody[txnBytesUsed] = '\0';
        fap.mSize = txnBytesUsed + 1;
        allocatedCopyOfTxnBuffer = true;
    }
    else
    {
        fap.mBody = req->GetBuffer();
        fap.mSize = req->GetUsed() + 1;
    }

    fap.mMode = req->GetMode();

    fap.mAddress.SetAddress(req->GetAddress()->GetAddress());
    fap.mAddress.SetPort(req->GetAddress()->GetPort());

    return allocatedCopyOfTxnBuffer;
}



/// Sends req over the transport at; returns the transport's result (negative: it cannot take it now).
// 0x8324A480
int TransactorImpl::SendTransaction(Transaction *req, const char *logPrefix, AriesTransport *at)
{
    AllocNamePusher tempMemPusher("TransactorImpl::SendTransaction");

    AriesPacket fap;
    bool bAriesBufferAllocated = GetAriesPacketFromTransaction(fap, req);
    LogPacket(fap, logPrefix);
    int sendResult = at->SendPacket(&fap);

    if (bAriesBufferAllocated)
    {

        AllocatorImpl::InternalInstance()->Free(fap.mBody, ALLOCATION_TYPE_TEMPORARY_USE);
    }

    return sendResult;
}

// 0x8324A588
void TransactorImpl::SetAsyncCallback(const TransactionKind &ftk, void (*cb)(Transaction *, void *), void *userData)
{
    Functor2<Transaction *,void *> func(cb);
    SetAsyncCallback(ftk, func, userData);
}
// 0x8324A610
void TransactorImpl::SetAsyncCallback(const TransactionKind &ftk, Functor2<Transaction *,void *> &cb, void *userData)
{


    AsyncCallback *fac = FindAsyncCallback(&ftk);
    if (fac == NULL)
    {
        fac = ReserveAsyncCallback();
    }
    fac->mTxnKind = ftk;
    fac->mFunctor = cb;
    fac->mUserData = userData;
}

/// Cancels the transaction tid: its callback gets ERR_CANCELLED.
// 0x8324A700
void TransactorImpl::Cancel(int tid)
{
    TransactionState *fts = FindTxnState(tid);
    ErrorOut(fts, ERR_CANCELLED);
}






/// Cancels the transactions whose callbacks are members of obj (it is being deleted).
// 0x8324A750
void TransactorImpl::CancelByTransactorObject(void *obj)
{
    TransactionState *txnState;
    unsigned int numTxns = mTransactions.size();
    for (unsigned int i = 0; i < numTxns; i++)
    {
        txnState = &mTransactions[i];
        if (txnState->mFunctor.GetObject() == obj)
        {

            Debug::Instance()->Logf(256, "canceling transaction %i due to object deletion.\n", txnState->mId);
            ErrorOut(txnState, ERR_CANCELLED);
        }
    }
}
// 0x8324A838
void TransactorImpl::ErrorOut(TransactionState *fts, int code)
{
    if (fts == NULL)
    {
        return;
    }

    if (fts->mResponse != NULL)
    {

        // (The messages say timeout, whatever the code.)
        Debug::Instance()->Logf(0, "TID %i --- timeout of Block request\n", fts->mId);
        fts->mResponse->SetErrorCode(code);
        fts->mState = kTxnStateComplete;
        return;
    }

    // A Nonblock.

    if (fts->HasCallback())
    {
        char buf[256];
        Transaction ft(buf, sizeof(buf));
        Debug::Instance()->Logf(0, "TID %i --- timeout of Nonblock request\n", fts->mId);
        mPacketize->SetTransactionId(&ft, fts->mId);
        ft.SetErrorCode(code);
        fts->DoCallback(&ft);
    }
    else
    {
        Debug::Instance()->Logf(0, "TID %i --- ignored timeout\n", fts->mId);
    }

    ReleaseTxnState(fts);
}

// 0x8324A9E8
int TransactorImpl::NextTid()
{
    return ++mCurrentTid;
}






/// A free TransactionState with a new id (the array grows when all are in use, with a warning).
// 0x8324AA30
TransactionState *TransactorImpl::ReserveTxnState()
{
    TransactionState *emptyState = FindTxnState(0);
    if (emptyState != NULL)
    {
        emptyState->Clear();
    }
    else
    {
        // All in use (a free slot has id 0).

        FESL_VERIFY(mTransactions.capacity() == mTransactions.size() && "Warning: unable to reserve a transactionState, growing array to allow for more simultaneous transactions.");


        mTransactions.push_back();
        emptyState = &*mTransactions.rbegin();
        Debug::Instance()->Logf(256, "Warning: You currently have %d simultaneous outbound transactions, but TitleParameters::GetDefaultMaxSimultaneousTransactionCount() is only %d.  You should bump up the count in TitleParameters.\n\n", mTransactions.size(), mServiceHub->GetTitleParameters()->GetFrameworkParameters()->GetDefaultMaxSimultaneousTransactionCount());
    }


    emptyState->mId = NextTid();
    emptyState->mState = kTxnStateIdle;
    return emptyState;
}





/// The TransactionState of transaction tid (0: a free one), or NULL.
// 0x8324ABF0
TransactionState *TransactorImpl::FindTxnState(int tid)
{
    TransactionState *txnState;
    unsigned int numTxns = mTransactions.size();
    for (unsigned int i = 0; i < numTxns; i++)
    {
        txnState = &mTransactions[i];
        if (txnState->mId == tid)
            return txnState;
    }

    return NULL;
}

// 0x8324ACA0
void TransactorImpl::ReleaseTxnState(TransactionState *fts)
{
    if (fts->mId == mCurrentAsyncTid)
        mCurrentAsyncTid = 0;
    delete fts->mFragmentData;
    fts->Clear();
}




/// The number of free TransactionStates.
// 0x8324AD40
unsigned int TransactorImpl::CountAvailableTransactions() const
{
    unsigned int count = 0;
    unsigned int numTxns = mTransactions.size();
    for (unsigned int i = 0; i < numTxns; i++)
    {
        if (mTransactions[i].mId == 0)
            count++;
    }

    return count;
}
// 0x8324ADF0
AsyncCallback *TransactorImpl::ReserveAsyncCallback()
{
    for (int i = 0; i < kMaxAsyncCallbacks; i++)
    {
        if (!mAsyncCallbacks[i].mUsed)
        {
            mAsyncCallbacks[i].mUsed = true;
            if (i + 1 > mNumAsyncCallbacks)

                mNumAsyncCallbacks = i + 1;

            return &mAsyncCallbacks[i];
        }
    }
    FESL_VERIFY(false && "No free space.");
    return NULL;
}


// 0x8324AF18
AsyncCallback *TransactorImpl::FindAsyncCallback(const TransactionKind *ftk)
{
    for (int i = 0; (ftk != NULL) && (i < mNumAsyncCallbacks); i++)
    {
        AsyncCallback *cur = &mAsyncCallbacks[i];
        if (cur->mUsed && ftk->equals(cur->mTxnKind))

            return cur;

    }
    return NULL;
}

// 0x8324AFE0
void TransactorImpl::ReleaseAsyncCallback(AsyncCallback *fac)
{
    fac->mUsed = false;
}

// 0x8324B010
void TransactorImpl::SetTransport(AriesTransport *fat)
{
    mTransport = fat;
}
/// Per frame: debug error overrides, queued Nonblock errors, the transport, timeouts and the send queue.
// 0x8324B040
void TransactorImpl::Idle(unsigned long curMillis)
{

    if (mPendingDebugErrors > 0)
        CheckDebugErrors();

    // The errors of Nonblocks that were not sent.

    ErrorCase error;
    while (mNonBlockError.GetNextErrorCase(&error))
    {
        Transaction ft;
        ft.SetErrorCode(error.GetErrorCode());
        error.GetFunctor()(&ft, error.GetUserData());
    }

    mTransport->Idle(curMillis);
    if ((mSoonestTimeout != 0) && (curMillis >= mSoonestTimeout))

        CheckTimeouts(curMillis);

    if (mSendQueue.NumElements() != 0)
    {
        // One queued packet per frame.
        Transaction *t = (Transaction *)mSendQueue.GetFirst();
        int senderr = SendTransaction(t, "->Q", mTransport);

        if (senderr == 0)
        {
            mSendQueue.RemoveFirst();
        }
        else
        {


            Debug::Instance()->Log("Queued packet missed from congestion, will try next idle.\n");
        }
    }
}

// 0x8324B228
void TransactorImpl::SetTimeout(TransactionState *fts, unsigned long timeout)
{
    unsigned long now = Threads::Instance()->GetCurMillis();

    fts->mTimeoutTime = now + timeout;
    if ((mSoonestTimeout == 0) || (fts->mTimeoutTime < mSoonestTimeout))

        mSoonestTimeout = fts->mTimeoutTime;

}




/// Errors out the pending transactions whose time is up (ERR_TIMEOUT), and finds the next timeout. When one timed
/// out, mSoonestTimeout is kept (binary: the next Idle checks again).
// 0x8324B2D0
void TransactorImpl::CheckTimeouts(unsigned long now)
{
    unsigned long soonestTimeout = 0;
    bool safeToChangeSoonest = true;
    TransactionState *cur;

    unsigned int numTxns = mTransactions.size();
    for (unsigned int i = 0; i < numTxns; i++)
    {
        cur = &mTransactions[i];
        if (cur->mState == kTxnStateIdle)

            continue;

        if (now >= cur->mTimeoutTime)
        {
            ErrorOut(cur, ERR_TIMEOUT);

            // The callback may have sent new transactions (with their own timeouts), so the soonest timeout is
            // not known.



            safeToChangeSoonest = false;
        }
        else if ((soonestTimeout == 0) || (soonestTimeout > cur->mTimeoutTime))
        {
            soonestTimeout = cur->mTimeoutTime;
        }
    }
    if (safeToChangeSoonest)

        mSoonestTimeout = soonestTimeout;

}

// 0x8324B3F8
Transactor::~Transactor()
{
}
/// Returns the debug error overrides (cPlasmaBase::GetDebugError) of the pending transactions, as ErrorOut does
/// (ERR_TIMEOUT overrides are left to the timeout).
// 0x8324B428
void TransactorImpl::CheckDebugErrors()
{
    TransactionState *cur;
    unsigned int numTxns = mTransactions.size();
    for (unsigned int i = 0; (i < numTxns) && (mPendingDebugErrors > 0); i++)
    {
        cur = &mTransactions[i];
        if (cur->mState == kTxnStateIdle)

            continue;


        if ((cur->mDebugOverrideError != 0) && (cur->mDebugOverrideError != ERR_TIMEOUT))
        {
            mPendingDebugErrors--;

            if (cur->mResponse != NULL)
            {
                // A Block (it releases the state).

                Debug::Instance()->Logf(0, "TID %i --- returning debug error override, err=%i\n", cur->mId, cur->mDebugOverrideError);
                cur->mResponse->SetErrorCode(cur->mDebugOverrideError);
                cur->mState = kTxnStateComplete;
                return;
            }

            // A Nonblock.

            if (cur->HasCallback())
            {
                char buf[256];
                Transaction ft(buf, sizeof(buf));
                Debug::Instance()->Logf(0, "TID %i --- returning debug error override, err=%i\n", cur->mId, cur->mDebugOverrideError);
                mPacketize->SetTransactionId(&ft, cur->mId);
                ft.SetErrorCode(cur->mDebugOverrideError);
                cur->DoCallback(&ft);
            }
            else
            {
                Debug::Instance()->Logf(0, "TID %i --- ignoring debug error override, err=%i\n", cur->mId, cur->mDebugOverrideError);
            }

            ReleaseTxnState(cur);
        }
    }
}

} // namespace Fesl
