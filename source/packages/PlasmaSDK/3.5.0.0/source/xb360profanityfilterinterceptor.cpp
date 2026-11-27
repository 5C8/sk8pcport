// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Xb360ProfanityFilterInterceptor: verifies the strings of the profanity filter service's transactions with
/// Xbox Live (XStringVerify) and merges the verdicts into the responses before the Transactor sees them.

#include "fesl/debug.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/internal/transactorpacketize.h"
#include "fesl/internal/xb360profanityfilterinterceptor.h"


#include "fesl/internal/xb360util.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include <new>
#include <stdio.h>
#include <string.h>

namespace Fesl {


/// Wraps an outgoing CheckProfanity request.
// 0x8324FBF8
CheckProfanityRequest::CheckProfanityRequest(Transaction *ft) : mTransaction(ft)
{
    // The strings stay in the transaction; the accessors read them from it.
}
// 0x8324FC50
bool CheckProfanityRequest::IsRealTimeChat()
{
    const char *name = "realtime";
    return mTransaction->GetBool(name, false);
}
// 0x8324FCA8
int CheckProfanityRequest::GetCount()
{
    const char *name = "strings.[]";
    return mTransaction->GetInt(name, 0);
}
// 0x8324FD00
int CheckProfanityRequest::GetStringLength(int index) const
{
    char name[32] = "";
    sprintf(name, "strings.%d", index);
    return mTransaction->GetStringLength(name);
}
// 0x8324FDB0
bool CheckProfanityRequest::GetString(int index, char *buf, unsigned int bufSize) const
{
    char name[32] = "";
    sprintf(name, "strings.%d", index);
    return mTransaction->GetString(name, buf, bufSize);
}




/// Wraps the response of a FilterProfanity transaction to fill in Xbox Live's verdicts.
// 0x8324FE70
InternalFilterProfanityResult::InternalFilterProfanityResult(Transaction *ft) : ProfanityFilterFilterProfanityResult(ft)
{
    // Nothing of its own: the response is edited in place.
}
// 0x8324FEC0
void InternalFilterProfanityResult::SetFiltered(int index)
{
    char name[64];
    sprintf(name, "strings.%d.status", index);
    mTransaction->AddInt(name, 1);
}
// 0x8324FF38
void InternalFilterProfanityResult::SetFilteredString(int index)
{
    // The response's substitution character is read, but the text is masked with '*' all the same.
    char subCharString[32];

    GetSubChar(subCharString, sizeof(subCharString));

    char name[64];


    sprintf(name, "strings.%d.filtered", index);
    int stringLen = mTransaction->GetStringLength(name);
    unsigned int stringSize = stringLen + 1;

    // Read the text into a temporary buffer, mask it and write it back.
    char *tmpString = (char *)AllocatorImpl::InternalInstance()->Alloc(stringSize, ALLOCATION_TYPE_TEMPORARY_USE);
    mTransaction->GetString(name, tmpString, stringSize);

    memset(tmpString, 0, stringSize);
    memset(tmpString, '*', stringLen);


    mTransaction->AddString(name, tmpString);




    AllocatorImpl::InternalInstance()->Free(tmpString, ALLOCATION_TYPE_TEMPORARY_USE); tmpString = NULL;

    // Lines 101 to 161 of the original file produced no code (the PDB has no line records there): source the
    // build left out, which cannot be recovered from the binary. The blank lines keep the __LINE__ values of the
    // FESL_VERIFY calls below.

























































}

/// Wraps the response of a CheckProfanity transaction to fill in Xbox Live's verdicts.
// 0x83250078
InternalCheckProfanityResult::InternalCheckProfanityResult(Transaction *ft) : ProfanityFilterCheckProfanityResult(ft)
{
}
// 0x832500B8
void InternalCheckProfanityResult::SetFiltered(int index)
{
    char name[64];
    sprintf(name, "strings.%d.status", index);
    mTransaction->AddInt(name, 1);
}










/// An idle translator: no strings, no response, nothing complete.
// 0x83250130
ProfanityTranslatorData::ProfanityTranslatorData() : mStringsArena(), mStrings(NULL), mStringResults(NULL), mTxnResponse(NULL), mTxnBuf(NULL), mIsAsync(false), mIsVerifyStringComplete(false), mIsFeslTransactionComplete(false)
{
    memset(&mOverlapped, 0, sizeof(mOverlapped));
}
// 0x832501E0
ProfanityTranslatorData::~ProfanityTranslatorData()
{
    if (mStrings != NULL) AllocatorImpl::InternalInstance()->Free(mStrings, ALLOCATION_TYPE_DEFAULT);
    if (mStringResults != NULL) AllocatorImpl::InternalInstance()->Free(mStringResults, ALLOCATION_TYPE_DEFAULT);
    if (mTxnResponse != NULL)
    {
        mTxnResponse->~Transaction();
        AllocatorImpl::InternalInstance()->Free(mTxnResponse, ALLOCATION_TYPE_DEFAULT);
    }
    if (mTxnBuf != NULL) AllocatorImpl::InternalInstance()->Free(mTxnBuf, ALLOCATION_TYPE_DEFAULT);
}
// 0x83250338
void ProfanityTranslatorData::VerifyStrings(GenericProfanityFilterTrasactionInterface &txn)
{
    AllocNamePusher tempMemPusher("ProfanityTranslatorData::VerifyStrings");

    int numStrings = txn.GetCount();

    // A request without a string list: fail the verification at once.
    if (numStrings < 0)
    {
        UpdateState((unsigned int)-1);
        return;
    }

    // The longest string (with its terminator) sizes the conversion buffer.







    int maxStringSize = 0;
    for (int it = 0; it < numStrings; ++it)
    {
        int itLen = txn.GetStringLength(it);
        int itSize = itLen + 1;
        if (itSize > maxStringSize)
        {
            maxStringSize = itSize;
        }
    }

    // Reserve the arena for all UTF-16 strings and find the largest one (in bytes).



    char *tmpString = (char *)AllocatorImpl::InternalInstance()->Alloc(maxStringSize, ALLOCATION_TYPE_TEMPORARY_USE);

    int maxWStringSize = 0;
    for (int it = 0; it < numStrings; ++it)
    {
        txn.GetString(it, tmpString, maxStringSize);

        // Length of the UTF-16 conversion, terminator included.
        int wstringLen = MultiByteToWideChar(CP_UTF8, 0, tmpString, -1, NULL, 0);
        int wstringSize = wstringLen * 2;
        mStringsArena.ReserveSpace(wstringSize);
        if (wstringSize > maxWStringSize)
        {
            maxWStringSize = wstringSize;
        }
    }





    mStringsArena.Preallocate();

    // The STRING_DATA array XStringVerify reads, then the UTF-16 copies of the strings in the arena. The
    // conversion is given the buffer's size in bytes as its character count (twice the room it has).

    const unsigned int STRING_DATA_ARRAY_SIZE = sizeof(STRING_DATA) * numStrings;
    mStrings = (STRING_DATA *)AllocatorImpl::InternalInstance()->Alloc(STRING_DATA_ARRAY_SIZE, ALLOCATION_TYPE_DEFAULT);








    wchar_t *tmpWString = (wchar_t *)AllocatorImpl::InternalInstance()->Alloc(maxWStringSize, ALLOCATION_TYPE_TEMPORARY_USE);

    for (int it = 0; it < numStrings; ++it)
    {
        txn.GetString(it, tmpString, maxStringSize);

        int wstringLen = MultiByteToWideChar(CP_UTF8, 0, tmpString, -1, tmpWString, maxWStringSize);

        mStrings[it].pszString = mStringsArena.CopyWString(tmpWString);
        mStrings[it].wStringSize = (WORD)(wstringLen * 2);
    }



    AllocatorImpl::InternalInstance()->Free(tmpString, ALLOCATION_TYPE_TEMPORARY_USE); tmpString = NULL;
    AllocatorImpl::InternalInstance()->Free(tmpWString, ALLOCATION_TYPE_TEMPORARY_USE); tmpWString = NULL;

    // The verdicts: one HRESULT per string after the response header.
    const unsigned int cbResultSize = sizeof(STRING_VERIFY_RESPONSE) + numStrings * sizeof(HRESULT);
    mStringResults = (STRING_VERIFY_RESPONSE *)AllocatorImpl::InternalInstance()->Alloc(cbResultSize, ALLOCATION_TYPE_DEFAULT);

    memset(mStringResults, 0, cbResultSize);

    DWORD language = XTLGetLanguage();

    XbLocale xbl;
    const char *xbLocale = xbl.GetLocale(language);

    memset(&mOverlapped, 0, sizeof(mOverlapped));

    // Asynchronous: HasFinished polls mOverlapped.

    DWORD result = XStringVerify(0, xbLocale, numStrings, mStrings, cbResultSize, mStringResults, &mOverlapped);

    UpdateState(result);
}

// 0x83250788
void ProfanityTranslatorData::UpdateState(unsigned int result)
{
    mResultCode = result;

    if (result == ERROR_SUCCESS)
    {
        mIsVerifyStringComplete = true;
        mIsAsync = false;
    }
    else if (result == ERROR_IO_PENDING || result == ERROR_IO_INCOMPLETE)
    {
        mIsAsync = true;
    }

    else
    {
        mIsVerifyStringComplete = true;
        mIsAsync = false;
    }
}
// 0x83250820
void ProfanityTranslatorData::SetResponse(Transaction *txn)
{

    FESL_VERIFY(mTxnBuf == NULL);
    FESL_VERIFY(mTxnResponse == NULL);

    mTxnResponse = (Transaction *)AllocatorImpl::InternalInstance()->Alloc(sizeof(Transaction), ALLOCATION_TYPE_DEFAULT);
    new (mTxnResponse) Transaction;

    // A copy of the response buffer with a terminator.



    unsigned int bufSize = txn->GetSize() + 1;
    mTxnBuf = (char *)AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_DEFAULT);

    memset(mTxnBuf, 0, bufSize);
    memcpy(mTxnBuf, txn->GetBuffer(), txn->GetSize());

    mTxnResponse->SetBuffer(mTxnBuf);
    mTxnResponse->SetSize(bufSize);
    mTxnResponse->SetCode(txn->GetCode());
    mTxnResponse->SetKind(txn->GetKind());

    mIsFeslTransactionComplete = true;
}
// 0x83250A58
void ProfanityTranslatorData::MergeResponse()
{
    if (mTxnResponse != NULL && mStringResults != NULL && mResultCode == ERROR_SUCCESS)
    {
        InternalFilterProfanityResult filterResult(mTxnResponse);
        int numStrings = filterResult.GetCount();
        for (int i = 0; i < numStrings; ++i)
        {
            if (mStringResults->pStringResult[i] != S_OK)
            {
                // Rejected by Xbox Live.
                filterResult.SetFiltered(i);
                filterResult.SetFilteredString(i);
            }
        }
    }
    else if (mTxnResponse != NULL)
    {
        InternalFilterProfanityResult filterResult(mTxnResponse);
        int numStrings = filterResult.GetCount();
        for (int i = 0; i < numStrings; ++i)
        {
            // No verdicts: treat every string as profane.
            filterResult.SetFiltered(i);
            filterResult.SetFilteredString(i);
        }
    }
}
// 0x83250BD8
bool ProfanityTranslatorData::HasFinished()
{
    if (mIsAsync)
    {
        if (XHasOverlappedIoCompleted(&mOverlapped))
        {
            // Done: fetch its result code.
            DWORD result = XGetOverlappedExtendedError(&mOverlapped);
            UpdateState(result);
        }
    }

    return mIsVerifyStringComplete && mIsFeslTransactionComplete;
}

/// A translator for a check profanity request, matched to its response by transaction id.
// 0x83250C88
CheckProfanityTranslatorData::CheckProfanityTranslatorData() : mTid(0)
{
}
// 0x83250CD8
CheckProfanityTranslatorData::~CheckProfanityTranslatorData()
{
}
// 0x83250D10
void CheckProfanityTranslatorData::MergeResponse()
{
    if (mTxnResponse != NULL && mStringResults != NULL && mResultCode == ERROR_SUCCESS)
    {
        InternalCheckProfanityResult checkResult(mTxnResponse);
        int numStrings = checkResult.GetCount();
        for (int i = 0; i < numStrings; ++i)
        {
            if (mStringResults->pStringResult[i] != S_OK)
            {
                // Rejected by Xbox Live.
                checkResult.SetFiltered(i);
            }
        }
    }
    else if (mTxnResponse != NULL)
    {
        InternalCheckProfanityResult checkResult(mTxnResponse);
        int numStrings = checkResult.GetCount();
        for (int i = 0; i < numStrings; ++i)
        {
            // No verdicts: treat every string as profane.
            checkResult.SetFiltered(i);
        }
    }
}




/**
  \brief Creates the interceptor and taps it into the profanity filter service's Transactor.
  \param profanityFilterService  The service whose transactions are intercepted.
*/
// 0x83250E68
Xb360ProfanityFilterInterceptor::Xb360ProfanityFilterInterceptor(ProfanityFilterService *profanityFilterService)
{
    Clear();
    mTapped = false;
    mProfanityFilterService = profanityFilterService;
    Tap(mProfanityFilterService->GetTransactor());
}
/// Untaps and frees every pending translator.
// 0x83250F68
Xb360ProfanityFilterInterceptor::~Xb360ProfanityFilterInterceptor()
{
    Untap();

    Clear();

    ClearCheckProfanityTranslators();
    ClearFilterProfanityTranslators();
}

// 0x83251020
void Xb360ProfanityFilterInterceptor::Clear()
{
    mProfanityFilterService = NULL;
    mTransactor = NULL;
    mInternetTransport = NULL;
}
// 0x83251068
void Xb360ProfanityFilterInterceptor::ClearCheckProfanityTranslators()
{
    CheckProfanityTranslators::iterator itBegin = mCheckProfanityTranslators.begin();
    CheckProfanityTranslators::iterator itEnd = mCheckProfanityTranslators.end();
    for (; itBegin != itEnd; ++itBegin)
    {
        delete *itBegin;
    }
    mCheckProfanityTranslators.clear();
}
// 0x83251158
void Xb360ProfanityFilterInterceptor::ClearFilterProfanityTranslators()
{
    ProfanityTranslators::iterator itBegin = mFilterProfanityTranslators.begin();
    ProfanityTranslators::iterator itEnd = mFilterProfanityTranslators.end();
    for (; itBegin != itEnd; ++itBegin)
    {
        delete *itBegin;
    }
    mFilterProfanityTranslators.clear();
}
// 0x83251248
void Xb360ProfanityFilterInterceptor::RemoveCheckProfanityTranslator(CheckProfanityTranslatorData *trData)
{
    if (trData != NULL)
    {
        delete trData;

        mCheckProfanityTranslators.remove(trData);
    }
}
// 0x832512E8
void Xb360ProfanityFilterInterceptor::RemoveFilterProfanityTranslator(ProfanityTranslatorData *trData)
{
    if (trData != NULL)
    {
        delete trData;

        mFilterProfanityTranslators.remove(trData);
    }
}
// 0x83251388
void Xb360ProfanityFilterInterceptor::Tap(Transactor *t)
{
    mTapped = true;
    mTransactor = static_cast<TransactorImpl *>(t);
    mInternetTransport = mTransactor->GetTransport();

    // Swap: the Transactor sends through us, the transport reports to us.
    mTransactor->SetTransport(this);
    mInternetTransport->SetListener(this);
}
/// Gives the Transactor its transport back.
// 0x83251440
void Xb360ProfanityFilterInterceptor::Untap()
{
    if (!mTapped)
        return;

    mTransactor->SetTransport(mInternetTransport);
    mInternetTransport->SetListener(mTransactor);

    mTapped = false;
}
/// The listener is always the tapped Transactor; nothing to set.
// 0x832514F0
void Xb360ProfanityFilterInterceptor::SetListener(AriesTransportListener *acl)
{
    // Tap made the Transactor the transport's listener.
}
// 0x83251518
int Xb360ProfanityFilterInterceptor::Idle(unsigned long curMillis)
{
    // The transport first: it may deliver responses the translators wait for.
    mInternetTransport->Idle(curMillis);


    IdleCheckProfanityTranslators();


    IdleFilterProfanityTranslators();

    return 0;
}
// 0x83251580
void Xb360ProfanityFilterInterceptor::IdleCheckProfanityTranslators()
{
    CheckProfanityTranslators::iterator itBegin = mCheckProfanityTranslators.begin();
    CheckProfanityTranslators::iterator itEnd = mCheckProfanityTranslators.end();
    while (itBegin != itEnd)
    {
        CheckProfanityTranslators::iterator itCur = itBegin;
        ++itBegin; // step on first: the current translator may be removed

        CheckProfanityTranslatorData *trData = *itCur;
        if (trData->HasFinished())
        {
            trData->MergeResponse();

            TransactionArrived(trData->mTxnResponse);

            RemoveCheckProfanityTranslator(trData);
        }
    }
}
// 0x83251678
void Xb360ProfanityFilterInterceptor::IdleFilterProfanityTranslators()
{
    ProfanityTranslators::iterator itBegin = mFilterProfanityTranslators.begin();
    ProfanityTranslators::iterator itEnd = mFilterProfanityTranslators.end();
    while (itBegin != itEnd)
    {
        ProfanityTranslators::iterator itCur = itBegin;
        ++itBegin; // step on first: the current translator may be removed

        ProfanityTranslatorData *trData = *itCur;
        if (trData->HasFinished())
        {
            trData->MergeResponse();

            TransactionArrived(trData->mTxnResponse);

            RemoveFilterProfanityTranslator(trData);
        }
    }
}

// 0x83251770
int Xb360ProfanityFilterInterceptor::SendPacket(AriesPacket *ap)
{
    Transaction txn;

    txn.SetBuffer(ap->mBody);
    txn.SetSize(ap->mSize);
    txn.SetCode(ap->mCode);
    txn.SetKind(ap->mKind);

    FESL_VERIFY(txn.GetErrorCode() == 0);

    if (txn.GetKind() == 'fltr')
    {
        char txnType[32];
        txn.GetString("TXN", txnType, sizeof(txnType));

        if (stricmp(txnType, PROFANITY_FILTER_TXN_CHECK_PROFANITY.GetTransactionName()) == 0)
        {
            InterceptSendCheckProfanity(&txn);
        }
    }

    return mInternetTransport->SendPacket(ap);
}
// 0x83251900
void Xb360ProfanityFilterInterceptor::InterceptSendCheckProfanity(Transaction *ft)
{
    CheckProfanityRequest profRequest(ft);
    if (profRequest.IsRealTimeChat())
    {
        // Real-time chat goes unverified.
        return;
    }

    CheckProfanityTranslatorData *trData = new CheckProfanityTranslatorData;

    trData->VerifyStrings(profRequest);

    trData->mTid = ft->GetId() & TRANSPORT_TID_MASK;

    mCheckProfanityTranslators.push_back(trData);
}
// 0x832519F0
void Xb360ProfanityFilterInterceptor::ConnMade()
{
    mTransactor->ConnMade();
}

// 0x83251A38
void Xb360ProfanityFilterInterceptor::ConnBroken()
{
    mTransactor->ConnBroken();
}

// 0x83251A80
void Xb360ProfanityFilterInterceptor::ConnError(int err)
{
    mTransactor->ConnError(err);
}
// 0x83251AD0
void Xb360ProfanityFilterInterceptor::PacketArrived(AriesPacket &ap)
{
    Transaction txn;

    txn.SetBuffer(ap.mBody);
    txn.SetSize(ap.mSize);
    txn.SetCode(ap.mCode);
    txn.SetKind(ap.mKind);

    if (txn.GetErrorCode() == 0)
    {
        if (txn.GetKind() == 'fltr')
        {
            char txnType[32];
            txn.GetString("TXN", txnType, sizeof(txnType));

            if (stricmp(txnType, PROFANITY_FILTER_TXN_FILTER_PROFANITY.GetTransactionName()) == 0)
            {
                if (MustInterceptFilterProfanity(&txn))
                {
                    return;
                }
            }
            else if (stricmp(txnType, PROFANITY_FILTER_TXN_CHECK_PROFANITY.GetTransactionName()) == 0)
            {
                if (MustInterceptCheckProfanity(&txn))
                {
                    return;
                }
            }
        }
    }

    mTransactor->PacketArrived(ap);
}

// 0x83251C70
bool Xb360ProfanityFilterInterceptor::MustInterceptFilterProfanity(Transaction *ft)
{
    if (ft->GetErrorCode() != 0)
    {
        // Errors pass through.
        return false;
    }

    ProfanityFilterFilterProfanityResult profResult(ft);
    if (profResult.IsRealTimeChat())
    {
        // Real-time chat goes unverified.
        return false;
    }

    ProfanityTranslatorData *trData = new ProfanityTranslatorData;

    trData->VerifyStrings(profResult);

    trData->SetResponse(ft);

    mFilterProfanityTranslators.push_back(trData);

    return true;
}
// 0x83251D98
bool Xb360ProfanityFilterInterceptor::MustInterceptCheckProfanity(Transaction *ft)
{
    if (ft->GetErrorCode() != 0)
    {
        int tid = ft->GetId() & TRANSPORT_TID_MASK;
        CheckProfanityTranslatorData *trData = FindProfanityCheckTranslator(tid);
        RemoveCheckProfanityTranslator(trData);

        // Errors pass through.
        return false;
    }

    ProfanityFilterCheckProfanityResult profResult(ft);
    if (profResult.IsRealTimeChat())
    {
        // Real-time chat was not verified (InterceptSendCheckProfanity).
        return false;
    }

    int tid = ft->GetId() & TRANSPORT_TID_MASK;
    CheckProfanityTranslatorData *trData = FindProfanityCheckTranslator(tid);

    FESL_VERIFY(trData != NULL);
    if (trData != NULL)
    {
        trData->SetResponse(ft);
    }

    return true;
}
// 0x83251EF0
CheckProfanityTranslatorData *Xb360ProfanityFilterInterceptor::FindProfanityCheckTranslator(int tid)
{
    // Linear search: there are only a few requests in flight.


    CheckProfanityTranslators::iterator itBegin = mCheckProfanityTranslators.begin();
    CheckProfanityTranslators::iterator itEnd = mCheckProfanityTranslators.end();
    for (; itBegin != itEnd; ++itBegin)
    {
        if ((*itBegin)->mTid == tid)
        {
            return *itBegin;
        }
    }

    return NULL;
}
// 0x83251FD0
void Xb360ProfanityFilterInterceptor::TransactionArrived(Transaction *res)
{
    AriesPacket ap;
    ap.mKind = res->GetKind();
    ap.mCode = res->GetCode();
    ap.mBody = res->GetBuffer();
    ap.mSize = res->GetSize();

    mTransactor->PacketArrived(ap);
}

} // namespace Fesl
