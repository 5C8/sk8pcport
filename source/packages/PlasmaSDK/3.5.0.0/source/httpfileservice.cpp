// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::HTTPFileServiceImpl: the Fesl HTTP file service ("httpget"), which downloads a file over HTTP (DirtySock
/// ProtoHttp) into a caller buffer, whole or streamed in chunks, through its own transactor of HTTP actions.

#include "protohttp.h"
#include "eastl/fixed_string.h"
#include "fesl/debug.h"
#include "fesl/error.h"
#include "fesl/feslgeneral.h"
#include "fesl/httpfileservice.h"
#include "fesl/hubsingle.h"
#include "fesl/threads.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/idler.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/theaterservice.h"
#include "fesl/internal/transactorimpl.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {

/// HTTP actions the transactor runs at once at most.
enum { HTTP_MAX_ACTIONS = 10 };

// The service's name in its transaction kinds.
const char *HTTP_FILE_SERVICE_NAME = "httpget";

// The service's transactions (HTTPFileServiceImpl::Init names them): the whole-file and the streamed get, then the two
// the transactor sends back while a stream runs.





TransactionKind HTTP_FILE_TXN_GET_FILE;
TransactionKind HTTP_FILE_TXN_GET_FILE_STREAM;

TransactionKind HTTP_FILE_TXN_GET_FILE_STREAM_CHUNK;
TransactionKind HTTP_FILE_TXN_GET_FILE_STREAM_FINISHED;
const TransactionKind *gFeslHTTPFileServiceTxnKinds[5] = { &HTTP_FILE_TXN_GET_FILE, &HTTP_FILE_TXN_GET_FILE_STREAM,
    &HTTP_FILE_TXN_GET_FILE_STREAM_CHUNK, &HTTP_FILE_TXN_GET_FILE_STREAM_FINISHED };  // NULL-terminated

/// One HTTP request in flight (56 bytes): service hub, timeout, request Transaction, ProtoHttp reference, last receive
/// time, status, completion functor and user data. DoBlock runs the request to completion; SetUpNonBlock, IdleNonBlock
/// and CancelNonBlock run it from the transactor's Idle.
class HTTPAction : public HeapStore
{
protected:
    ServiceHubImpl *mServiceHub;
    unsigned long mTimeoutMillis;
    Transaction *mRequest;
    ProtoHttpRefT *mRef;
    unsigned long mLastDataReceiveTime;
    HTTPActionStatus mStatus;
    Functor2<Transaction *,void *> mFunctor;
    void *mUserData;

public:








    // 0x83264720
    HTTPAction(ServiceHubImpl *serviceHub, HTTPActionStatus status)
    {
        mServiceHub = serviceHub;
        mStatus = status;
        mTimeoutMillis = 0;
        mRequest = NULL;
        mRef = NULL;
        mLastDataReceiveTime = 0;
        mUserData = NULL;
    }


    virtual ~HTTPAction() {}  // 0x83264820
    // 0x83265ED0
    HTTPActionStatus GetStatus() const
    {
        return mStatus;
    }

    int GetId() { return (mRequest != NULL) ? mRequest->GetId() : -1; }  // 0x83264D58

    virtual void DoBlock(Transaction *, Transaction *, unsigned long) = 0;

    virtual void SetUpNonBlock(Transaction *, unsigned long, Functor2<Transaction *,void *> &, void *) = 0;

    virtual void IdleNonBlock(unsigned long) = 0;

    virtual void CancelNonBlock() = 0;
};

/// HTTP GET of a file into a caller buffer (76 bytes): the whole body, only the headers, or the body as a stream (each
/// read reported to the service as a GetFileStreamChunk transaction, ReportChunk).
class HTTPActionGet : public HTTPAction
{
    int mSize;
    int mBodySize;
    HTTPFileGetType mType;
    void *mBuffer;
    int mCurrSize;

public:











    // 0x83264698
    HTTPActionGet(ServiceHubImpl *serviceHub, HTTPActionStatus status) : HTTPAction(serviceHub, status)
    {
        mRef = NULL;
        mSize = 0;
        mBodySize = 0;
        mBuffer = NULL;
    }


    // 0x832654E0
    virtual ~HTTPActionGet()
    {
        if (mRef != NULL)
        {
            ProtoHttpDestroy(mRef);
        }
    }


    // 0x83264850
    virtual void CancelNonBlock()
    {
        mStatus = HTTP_ACTION_DELETE;
    }
    /// Runs the request to completion: idles the service hub and the request every 10 ms until it is done.
    // 0x83264880
    virtual void DoBlock(Transaction *request, Transaction *response, unsigned long timeoutMillis)
    {
        // The action's own functor is not set for a blocking request, so the result goes only into response.

        SetUpNonBlock(request, timeoutMillis, mFunctor, NULL);

        // (Until IdleInternal says it is done.)
        while (true)
        {



            mServiceHub->Idle();
            Threads::Instance()->Sleep(10);
            bool done = false;
            IdleInternal(Threads::Instance()->GetCurMillis(), false, done, response);

            if (done)
            {
                mStatus = HTTP_ACTION_DELETE;
                break;
            }
        }
    }



    /// Starts the GET: keeps the request, timeout, functor and user data, reads the buffer size, type and buffer pointer
    /// from the request and opens the URL. If ProtoHttp cannot start it, the functor gets HTTP_ERR_FAILED_REQUEST at
    /// once and the action is marked for deletion.
    // 0x832649B0
    virtual void SetUpNonBlock(Transaction *request, unsigned long timeoutMillis, Functor2<Transaction *,void *> &functor, void *userData)
    {
        mRequest = request;
        mTimeoutMillis = timeoutMillis;
        mFunctor = functor;
        mUserData = userData;
        mSize = request->GetInt("size", 0);
        mBodySize = 0;
        mCurrSize = 0;

        // The caller's buffer travels as text ("%p").
        char pointer[32];

        request->GetString("bufferPtr", pointer, sizeof(pointer));
        sscanf(pointer, "%p", &mBuffer);

        mRef = ProtoHttpCreate(mSize);

        char url[256];
        mRequest->GetString("file", url, sizeof(url));

        mType = (HTTPFileGetType)request->GetInt("header", 0);
        int success = 0;
        switch (mType)
        {
            // Only the headers: a HEAD request.
            case HTTP_FILE_HEADER_ONLY:
                success = ProtoHttpGet(mRef, url, 1);
                break;

            case HTTP_FILE_BODY:
            case HTTP_FILE_BODY_STREAM:

                success = ProtoHttpGet(mRef, url, 0);
                break;
        }

        // (ProtoHttpGet returns 0 when the request went out.)

        if (success != 0)
        {
            ProtoHttpDestroy(mRef);
            mRef = NULL;
            Transaction response;
            response.SetErrorCode(HTTP_ERR_FAILED_REQUEST);
            if (mFunctor.IsValid())
            {
                mFunctor(&response, mUserData);
            }
            mStatus = HTTP_ACTION_DELETE;
            return;
        }

        ProtoHttpUpdate(mRef);

        mLastDataReceiveTime = Threads::Instance()->GetCurMillis();
    }
    /// One idle step of a nonblocking request; the result goes to the functor (IdleInternal, response with the action's
    /// id).
    // 0x83264CC0
    virtual void IdleNonBlock(unsigned long curMillis)
    {
        bool done = false;
        Transaction response(1024);
        response.SetId(GetId());
        IdleInternal(curMillis, true, done, &response);
    }

private:



    /// Ends the request with errorCode: the functor gets response, the action is marked for deletion when
    /// deleteWhenDone, and done is set.
    // 0x832651A0
    void ExitIdle(Transaction *response, int errorCode, bool deleteWhenDone, bool &done)
    {
        response->SetErrorCode(errorCode);
        if (mFunctor.IsValid())
        {
            mFunctor(response, mUserData);
        }
        if (deleteWhenDone)
        {
            mStatus = HTTP_ACTION_DELETE;
        }
        done = true;
    }
    // 0x83265230
    bool TimedOut(unsigned long curMillis)
    {
        // (No data for longer than the timeout; a timeout of 0 never ends.)
        FESL_VERIFY(curMillis >= mLastDataReceiveTime);
        unsigned long elapsed = curMillis - mLastDataReceiveTime;

        return elapsed > mTimeoutMillis && mTimeoutMillis > 0;
    }
    // 0x83264DC0
    void IdleInternal(unsigned long curMillis, bool deleteWhenDone, bool &done, Transaction *response)
    {
        // Waits for the body size, then receives until the body (or a HEAD request's headers) is in; the request then
        // ends with ERR_OK and the result fields, or with an error (body too large, failed, no data in time).
        if (mBodySize <= 0)
        {
            ProtoHttpUpdate(mRef);
            mBodySize = ProtoHttpStatus(mRef, 'body', NULL, 0);

            if (mBodySize > 0)
            {
                // Data came.
                mLastDataReceiveTime = curMillis;
            }

            // (Still waiting.)
            if (TimedOut(curMillis))
            {
                ExitIdle(response, ERR_TIMEOUT, deleteWhenDone, done);
                return;
            }
        }
        else
        {
            // A whole-file body must fit into the buffer.

            if (mBodySize > mSize && mType == HTTP_FILE_BODY)
            {
                ExitIdle(response, HTTP_ERR_REQUEST_BUFFER_TOO_SMALL, deleteWhenDone, done);
                return;
            }

            // 'done' is > 0 once the transfer is complete, -1 when it failed.

            ProtoHttpUpdate(mRef);
            int result = ProtoHttpStatus(mRef, 'done', NULL, 0);
            char *buffer = NULL;
            int bytesRead = 0;

            if (mType == HTTP_FILE_BODY_STREAM)
            {
                buffer = (char *)mBuffer;
                bytesRead = ProtoHttpRecv(mRef, buffer, 0, mSize);
            }
            else
            {
                buffer = (char *)mBuffer + mCurrSize;
                bytesRead = ProtoHttpRecv(mRef, buffer, 0, mBodySize - mCurrSize);
            }

            if (bytesRead > 0)
            {
                mCurrSize += bytesRead;

                // Data came.
                mLastDataReceiveTime = curMillis;
            }

            // Done: the whole body is in, or the headers of a HEAD request.
            if ((mCurrSize >= mBodySize && result > 0) || (result > 0 && mType == HTTP_FILE_HEADER_ONLY))
            {
                if (mType == HTTP_FILE_BODY_STREAM)
                {
                    ReportChunk(response, bytesRead);
                }
                response->AddInt("size", mBodySize);
                response->AddInt("hSize", ProtoHttpStatus(mRef, 'head', NULL, 0));
                response->AddInt("resultCode", ProtoHttpStatus(mRef, 'code', NULL, 0));

                char pointer[32];

                sprintf(pointer, "%p", mBuffer);
                response->AddString("bufferPtr", pointer);

                // Kept until the transactor's Idle deletes it (a blocking action's status).
                mStatus = HTTP_ACTION_BLOCK;

                ExitIdle(response, ERR_OK, deleteWhenDone, done); return;
            } else
            {
                if (mCurrSize > 0 && mType == HTTP_FILE_BODY_STREAM)
                {
                    // Report what came of the stream.
                    ReportChunk(response, bytesRead);
                }
                else if (result == -1)
                {
                    ExitIdle(response, HTTP_ERR_FAILED_REQUEST, deleteWhenDone, done);
                    return;
                }

                // (Still receiving.)
                if (TimedOut(curMillis))
                {
                    ExitIdle(response, ERR_TIMEOUT, deleteWhenDone, done);
                }
            }
        }
    }
    // 0x83265320
    void ReportChunk(Transaction *response, int bytesRead)
    {
        char buf[256] = {0};
        Transaction chunkTxn(buf, sizeof(buf));
        chunkTxn.SetKind('http');
        chunkTxn.AddString("TXN", HTTP_FILE_TXN_GET_FILE_STREAM_CHUNK.GetTransactionName());
        chunkTxn.SetId(response->GetId());

        // The bytes of this read; they are at the start of the buffer (a stream receives there).
        chunkTxn.AddInt("size", bytesRead);

        char pointer[32];

        sprintf(pointer, "%p", mBuffer);
        chunkTxn.AddString("bufferPtr", pointer);

        // The service's transactor hands it to the async callback (Respond -> Nonblock -> AsyncEventCallback).
        Transactor *tr = HubSingle::Instance()->GetHTTPFileService()->GetTransactor();
        tr->Respond(&chunkTxn);
    }
};

/// Transactor of the HTTP file service (428 bytes): runs up to HTTP_MAX_ACTIONS HTTPActions (FindFreeHTTPActionSlot)
/// and is an Idler of the service hub while any of them is active.
class HTTPFileServiceTransactor : public Transactor, private Idler, public HeapStore
{
    HTTPAction *mHTTPActionArray[HTTP_MAX_ACTIONS];
    AsyncCallback mAsyncCallback;
    int mNumActions;
    ServiceHubImpl *mServiceHub;
    ErrorQueue mNonBlockError;
    int mTxnCount;

public:




    // 0x83264228
    HTTPFileServiceTransactor(ServiceHubImpl *serviceHub) : mNumActions(0), mServiceHub(serviceHub), mTxnCount(0)
    {
        for (int i = 0; i < HTTP_MAX_ACTIONS; i++)
        {
            mHTTPActionArray[i] = NULL;
        }
    }


    // 0x83266A20
    virtual ~HTTPFileServiceTransactor()
    {
        for (int i = 0; i < HTTP_MAX_ACTIONS; i++)
        {
            if (mHTTPActionArray[i] != NULL)
            {
                delete mHTTPActionArray[i];
                mNumActions--;
                if (mNumActions == 0)
                {
                    mServiceHub->RemoveIdler(this);
                }
            }
        }
    }



    /// Runs a GetFile request to completion (a new HTTPActionGet's DoBlock) and logs it; anything else fails with
    /// ERR_INVALID_TRANSACTOR.
    // 0x832643C8
    virtual void Block(Transaction *request, Transaction *response, unsigned long timeoutMillis)
    {
        response->Clear();


        if (request->GetKind() != 'http')
        {
            response->SetErrorCode(ERR_INVALID_TRANSACTOR);
            return;
        }

        if (request->IsInError())
        {
            response->SetErrorCode(ERR_REQUEST_IN_ERROR);
            return;
        }

        // Only a whole file can be got blocking.
        char transactionName[256];


        request->GetString("TXN", transactionName, sizeof(transactionName));
        if (strcmp(transactionName, HTTP_FILE_TXN_GET_FILE.GetTransactionName()) == 0)
        {
            response->SetId(++mTxnCount);
            request->SetId(mTxnCount);

            int index = FindFreeHTTPActionSlot();
            if (index == -1)
            {
                response->SetErrorCode(HTTP_ERR_TOO_MANY_TRANSACTIONS);
                return;
            }

            mHTTPActionArray[index] = new HTTPActionGet(mServiceHub, HTTP_ACTION_BLOCK);
            LogPacket(request, "->B");
            mHTTPActionArray[index]->DoBlock(request, response, timeoutMillis);
            LogPacket(response, "<-B");
        }
        else
        {
            response->SetId(++mTxnCount);
            request->SetId(mTxnCount);
            LogPacket(request, "->B");
            response->SetErrorCode(ERR_INVALID_TRANSACTOR);
            LogPacket(response, "<-B");
        }

    }

    // 0x83265538
    virtual void Nonblock(Transaction *request, void (*cb)(Transaction *, void *), void *userData, unsigned long timeoutMillis)
    {
        Functor2<Transaction *,void *> func(cb);
        Nonblock(request, func, userData, timeoutMillis);
    }
    /// Nonblock(request).
    // 0x832655C8
    virtual void Nonblock(Transaction *request, Functor2<Transaction *,void *> &functor, void *userData, unsigned long timeoutMillis)
    {
        FESL_VERIFY(functor.IsValid());
        // (Errors are queued for the functor: the next Idle calls it.)
        if (!functor.IsValid())
        {
            // Nobody to tell: handled as a request without a callback.

            Nonblock(request);
            return;
        }

        if (request->IsInError())
        {
            mNonBlockError.AddNewErrorCase(ERR_REQUEST_IN_ERROR, functor, userData);
            return;
        }

        if (request->GetKind() != 'http')
        {
            mNonBlockError.AddNewErrorCase(ERR_INVALID_TRANSACTOR, functor, userData);
            return;
        }

        char transactionName[256];


        request->GetString("TXN", transactionName, sizeof(transactionName));

        if (strcmp(transactionName, HTTP_FILE_TXN_GET_FILE.GetTransactionName()) == 0 || strcmp(transactionName, HTTP_FILE_TXN_GET_FILE_STREAM.GetTransactionName()) == 0)
        {
            request->SetId(++mTxnCount);

            int index = FindFreeHTTPActionSlot();
            if (index == -1)
            {
                mNonBlockError.AddNewErrorCase(HTTP_ERR_TOO_MANY_TRANSACTIONS, functor, userData);
                return;
            }

            mHTTPActionArray[index] = new HTTPActionGet(mServiceHub, HTTP_ACTION_NON_BLOCK);
            mHTTPActionArray[index]->SetUpNonBlock(request, timeoutMillis, functor, userData);
            LogPacket(request, "->N");
        }
        else
        {
            request->SetId(++mTxnCount);
            LogPacket(request, "->N");
            mNonBlockError.AddNewErrorCase(ERR_INVALID_TRANSACTOR, functor, userData);
        }

    }
    // 0x832658F8
    virtual int Nonblock(Transaction *request)
    {
        if (request->IsInError())
            return ERR_REQUEST_IN_ERROR;

        if (request->GetKind() != 'http')
            // Not an HTTP file transaction.
            return ERR_INVALID_TRANSACTOR;

        char transactionName[256];

        request->GetString("TXN", transactionName, sizeof(transactionName));
        if (strcmp(transactionName, HTTP_FILE_TXN_GET_FILE.GetTransactionName()) == 0)
        {
            request->SetId(++mTxnCount);

            int index = FindFreeHTTPActionSlot();
            if (index == -1)
                // All actions are busy.
                return HTTP_ERR_TOO_MANY_TRANSACTIONS;


            mHTTPActionArray[index] = new HTTPActionGet(mServiceHub, HTTP_ACTION_NON_BLOCK);

            // A functor that calls nothing: nobody gets the result.




            Functor2<Transaction *,void *> functor;

            mHTTPActionArray[index]->SetUpNonBlock(request, 0, functor, NULL);
            LogPacket(request, "->N");
            return ERR_OK;
        }
        else
        {
            if (AsyncEventCallback(request) == true)
            {
                LogPacket(request, "<-N");
                return ERR_OK;
            }
        }
        return ERR_INVALID_TRANSACTOR;

    }
    // 0x83265B10
    virtual int Respond(Transaction *request)
    {
        LogPacket(request, "<-A");
        return Nonblock(request);
    }
    // 0x83265B70
    virtual void Cancel(int tid)
    {
        // (The action is deleted by the next Idle.)
        for (int i = 0; i < HTTP_MAX_ACTIONS; i++)
        {
            if (mHTTPActionArray[i] != NULL && mHTTPActionArray[i]->GetId() == tid)
            {
                mHTTPActionArray[i]->CancelNonBlock();
            }
        }
    }

    /// Calls the functors of the queued nonblocking errors, deletes the finished actions (the last one ends the
    /// idling) and idles the nonblocking ones.
    // 0x83265C40
    virtual void Idle(unsigned long secs)
    {

        ErrorCase error;
        while (mNonBlockError.GetNextErrorCase(&error))
        {
            Transaction ft;
            ft.SetErrorCode(error.GetErrorCode());
            error.GetFunctor()(&ft, error.GetUserData());
        }

        for (int i = 0; i < HTTP_MAX_ACTIONS; i++)
        {

            if (mHTTPActionArray[i] != NULL)
            {

                if (mHTTPActionArray[i]->GetStatus() == HTTP_ACTION_DELETE)
                {
                    delete mHTTPActionArray[i];
                    mHTTPActionArray[i] = NULL;
                    mNumActions--;
                    if (mNumActions == 0)
                    {
                        mServiceHub->RemoveIdler(this);
                    }
                }
                else if (mHTTPActionArray[i]->GetStatus() == HTTP_ACTION_NON_BLOCK)
                {
                    // (A blocking action is idled by its own DoBlock.)

                    mHTTPActionArray[i]->IdleNonBlock(secs);
                }
            }
        }
    }
    // 0x83265F00
    virtual void SetAsyncCallback(const TransactionKind &ftk, void (*cb)(Transaction *, void *), void *userData)
    {
        Functor2<Transaction *,void *> func(cb);
        SetAsyncCallback(ftk, func, userData);
    }
    // 0x83265F88
    virtual void SetAsyncCallback(const TransactionKind &ftk, Functor2<Transaction *,void *> &cb, void *userData)
    {
        FESL_VERIFY(mAsyncCallback.mUsed == false && "Warning: HTTPFileServiceTransactor Overwriting mAsyncCallback.");
        mAsyncCallback.mTxnKind = ftk;
        mAsyncCallback.mFunctor = cb;
        mAsyncCallback.mUserData = userData;
        mAsyncCallback.mUsed = true;
    }

private:






    /// The index of a free action slot (the first used one makes the transactor an Idler of the service hub), -1 if all
    /// are in use.
    // 0x832660C0
    int FindFreeHTTPActionSlot()
    {
        for (int i = 0; i < HTTP_MAX_ACTIONS; i++)
        {

            if (mHTTPActionArray[i] == NULL)
            {

                mNumActions++;
                if (mNumActions == 1)
                {
                    mServiceHub->AddIdler(this);
                }
                return i;
            }
        }

        return -1;
    }
    /// Hands a stream chunk transaction to the async callback; false for any other transaction.
    // 0x832661A0
    bool AsyncEventCallback(Transaction *ft)
    {
        HTTPFileService *fs = HubSingle::Instance()->GetHTTPFileService();
        if (fs == NULL)
        {
            FESL_VERIFY(false && "No HTTP Service Available.");
            return false;
        }

        const TransactionKind *ftk = fs->GetTransactionKind(ft);
        if (ftk == NULL)
        {
            // (Not a transaction of the service.)
            FESL_VERIFY(false && "Unknown transaction");
            return false;
        }

        if (*ftk == HTTP_FILE_TXN_GET_FILE_STREAM_CHUNK)
        {
            const int MAX_TXN_NAME_LEN = 32;
            char buffer[MAX_TXN_NAME_LEN] = "";
            ft->GetString("chunkTxn", buffer, MAX_TXN_NAME_LEN);
            mAsyncCallback.mFunctor(ft, mAsyncCallback.mUserData);
            return true;
        }

        // (Only stream chunks come this way.)
        return false;
    }
    /// bufferPtr, hSize and resultCode fields that are set, one log line each.
    // 0x83266388
    void LogPacket(Transaction *txn, const char *note)
    {
        if (!Debug::Instance()->HasLogger())
            return;
        // Every set field is logged, each as soon as it is appended.
        char strBuf[256];
        plasma_eastl::fixed_string<char,256,1> str;

        if (note != NULL)
        {
            sprintf(strBuf, "%s ", note);
            str.append(strBuf);
        }

        if (txn->GetCode() & 0x80000000)
        {
            if (txn->GetCode() & 0x40000000u)
            {
                str.append("req ");
            }
            else
            {
                str.append("res ");
            }
        }

        // The service's prefix.
        str.append("http");

        // The binary passes the text as the Logf format.
        str.append("{");

        // (Text fields read into msg, numbers into value.)
        char msg[256] = {0};
        int value = -1;

        txn->GetString("TXN", msg, sizeof(msg));
        if (msg[0] != 0)
        {
            str.append("TXN=");
            str.append(msg);
            Debug::Instance()->Logf(0, str.c_str());
            str.clear();
            msg[0] = 0;
        }

        value = txn->GetId();
        if (value != -1)
        {
            str.append(", TID=");
            sprintf(msg, "%d", value);
            str.append(msg);
            Debug::Instance()->Logf(0, str.c_str());
            str.clear();
            value = -1;
            msg[0] = 0;
        }

        txn->GetString("file", msg, sizeof(msg));
        if (msg[0] != 0)
        {
            str.append(", file=");
            str.append(msg);
            Debug::Instance()->Logf(0, str.c_str());
            str.clear();
            msg[0] = 0;
        }

        value = txn->GetInt("size", -1);
        if (value != -1)
        {
            str.append(", size=");
            sprintf(msg, "%d", value);
            str.append(msg);
            Debug::Instance()->Logf(0, str.c_str());
            str.clear();
            value = -1;
            msg[0] = 0;
        }

        value = txn->GetInt("header", -1);
        if (value != -1)
        {
            str.append(", header=");
            sprintf(msg, "%d", value);
            str.append(msg);
            Debug::Instance()->Logf(0, str.c_str());
            str.clear();
            value = -1;
            msg[0] = 0;
        }

        txn->GetString("bufferPtr", msg, sizeof(msg));
        if (msg[0] != 0)
        {
            str.append(", bufferPtr=");
            str.append(msg);
            Debug::Instance()->Logf(0, str.c_str());
            str.clear();
            msg[0] = 0;
        }

        value = txn->GetInt("hSize", -1);
        if (value != -1)
        {
            str.append(", hSize=");
            sprintf(msg, "%d", value);
            str.append(msg);
            Debug::Instance()->Logf(0, str.c_str());
            str.clear();
            value = -1;
            msg[0] = 0;
        }

        value = txn->GetInt("resultCode", -1);
        if (value != -1)
        {
            str.append(", resultCode=");
            sprintf(msg, "%d", value);
            str.append(msg);
            Debug::Instance()->Logf(0, str.c_str());
            str.clear();
            value = -1;
            msg[0] = 0;
        }

        // (End of the record.)
        str.append("}\n");
        Debug::Instance()->Logf(0, str.c_str());
    }
};

/// Implementation of HTTPFileService (440 bytes; every member is private, it is used through the interface): GetFile and
/// GetFileStream fill a Transaction (file name, buffer size, body type and buffer pointer as text) for the transactor.
class HTTPFileServiceImpl : private HTTPFileService, private ServiceImpl
{
    friend Service *CreateHTTPFileService(ServiceHubImpl *shi);
    HTTPFileServiceTransactor mTransactor;
    static bool mInitialized;
    // 0x832641A8
    HTTPFileServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi), mTransactor(shi)
    {
        Init();
    }
    // 0x83266D30
    void Init()
    {
        if (!mInitialized)
        {
            HTTP_FILE_TXN_GET_FILE.Init(HTTP_FILE_SERVICE_NAME, "GetFile");
            HTTP_FILE_TXN_GET_FILE_STREAM.Init(HTTP_FILE_SERVICE_NAME, "GetFileStream");
            HTTP_FILE_TXN_GET_FILE_STREAM_CHUNK.Init(HTTP_FILE_SERVICE_NAME, "GetFileStreamChunk");
            HTTP_FILE_TXN_GET_FILE_STREAM_FINISHED.Init(HTTP_FILE_SERVICE_NAME, "GetFileStreamFinished");
            mInitialized = true;
        }
    }
    // 0x83266E68
    void InitTxn(Transaction *ft, const char *txnType) const
    {
        ft->Clear();
        ft->SetKind('http');
        ft->AddString("TXN", txnType);
    }

    // 0x83266DF8
    virtual void GetFile(Transaction *ft, const char *file, HTTPFileGetType type, void *buffer, unsigned int bufferSize)
    {
        InitTxn(ft, HTTP_FILE_TXN_GET_FILE.GetTransactionName());
        SetupCommonGetFile(ft, file, type, buffer, bufferSize);
    }
    // 0x83266EC0
    virtual void GetFileStream(Transaction *ft, const char *file, void *buffer, unsigned int bufferSize)
    {
        InitTxn(ft, HTTP_FILE_TXN_GET_FILE_STREAM.GetTransactionName());
        SetupCommonGetFile(ft, file, HTTP_FILE_BODY_STREAM, buffer, bufferSize);
    }
    // 0x83266F28
    virtual Transactor *GetTransactor()
    {
        return &mTransactor;
    }
    // 0x83266F58
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)
    {
        char txnName[256];

        if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        {
            return NULL;
        }
        for (const TransactionKind **ftkpp = gFeslHTTPFileServiceTxnKinds; *ftkpp != NULL; ftkpp++)
        {
            const char *curName = (*ftkpp)->GetTransactionName();
            if (strcmp(curName, txnName) == 0)
            {
                return *ftkpp;
            }
        }
        return NULL;
    }




    /// Writes the common fields of a get: file (URL), size (of the buffer), header (the HTTPFileGetType) and the
    /// buffer pointer as text ("%p"; HTTPActionGet and HTTPFileGetFileResult read it back with sscanf).
    // 0x83267048
    void SetupCommonGetFile(Transaction *ft, const char *file, HTTPFileGetType type, void *buffer, unsigned int bufferSize)
    {
        ft->AddString("file", file);
        ft->AddInt("size", bufferSize);
        ft->AddInt("header", type);

        // The buffer travels as its address in text, so the transaction stays plain name/value text. The transactor
        // (HTTPActionGet::SetUpNonBlock) and the result reader (HTTPFileGetFileResult) turn it back into a pointer;
        // both run in this process, so the address stays valid.






        char pointer[32];
        sprintf(pointer, "%p", buffer);
        ft->AddString("bufferPtr", pointer);
    }
};

bool HTTPFileServiceImpl::mInitialized;  // whether the transaction kinds are initialized (Init, once for all instances)

// HTTPFileService

/// Makes the HTTP file service.
// 0x83230968
Service *CreateHTTPFileService(ServiceHubImpl *shi)
{
    return static_cast<HTTPFileService *>(new HTTPFileServiceImpl(shi));
}

// 0x832309D8
HTTPFileService::~HTTPFileService()
{
}
// 0x83230A10
HTTPFileGetFileResult::~HTTPFileGetFileResult()
{
}
// 0x83230A30
HTTPFileGetFileResult::HTTPFileGetFileResult(const Transaction *ft)
{
    mFileSize = ft->GetInt("size", 0);
    mHTTPResultCode = ft->GetInt("resultCode", 0);
    mHeaderSize = ft->GetInt("hSize", 0);

    char pointer[32];
    ft->GetString("bufferPtr", pointer, sizeof(pointer));
    sscanf(pointer, "%p", &mContent);
}

} // namespace Fesl
