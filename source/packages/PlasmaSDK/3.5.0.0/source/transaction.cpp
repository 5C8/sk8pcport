// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Transaction: a Plasma message as a TagField record, in a caller's buffer or in a chain of internally
/// allocated buffers, with typed accessors; and this file's copies of the lobby TagField and Base64 helpers.

#include "lobbybase64.h"
#include "lobbytagfield.h"
#include "fesl/date.h"
#include "fesl/debug.h"
#include "fesl/feslgeneral.h"
#include "fesl/transaction.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/titleparametersimpl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace Fesl {

// This file's lobby TagField and Base64 helpers (defined further down).
static int TagFieldSetDataBlock(char *record, int reclen, const char *name, const char *_value, int dataSize);
static void LobbyBase64Append(int iInputLen, const char *pInput, char *pOutput);

// The size of a new internal buffer: the framework's packet fragmentation size.
#define DEFAULT_BUFFER_SIZE() (ServiceHubImpl::Instance()->GetTitleParameters()->GetFrameworkParameters()->GetPacketFragmentationSize())





/// An empty Transaction without a buffer (the first Add allocates one).
// 0x83243750
Transaction::Transaction()
{
    mBuffer = NULL;
    mSize = mUsed = 0;
    mKind = mCode = mErrorCode = mId = 0;
    mAllowedServiceState = kFeslConnReady;
    mMode = false;
    mHead = mTail = NULL;
    mNumBuffers = 0;
    mOwnBuffers = false;
}
/// A Transaction in the caller's buffer (never grown or freed).
// 0x83243820
Transaction::Transaction(char *buf, unsigned int size)
{
    mBuffer = buf;
    mSize = size;
    mUsed = 0;
    mKind = mCode = mErrorCode = mId = 0;
    if (mBuffer != NULL)
    {
        mBuffer[0] = '\0';
    }
    mAllowedServiceState = kFeslConnReady;
    mMode = false;
    mHead = mTail = NULL;
    mNumBuffers = 1;
    mOwnBuffers = false;
}

// 0x83243918
Transaction::Transaction(unsigned int size)
{
    mKind = mCode = mErrorCode = mId = 0;
    mAllowedServiceState = kFeslConnReady;
    mMode = false;

    BeginInternallyAllocating(size);
}

// 0x832439A8
Transaction::~Transaction()
{
    DestroyInternalAllocation();
}
/// Copies the fields; the copy shares the source's buffers without owning them.
// 0x832439D8
Transaction::Transaction(const Transaction &txn)
{
    mAddress = txn.mAddress;
    mSize = txn.mSize;
    mUsed = txn.mUsed;
    mKind = txn.mKind;
    mCode = txn.mCode;
    mErrorCode = txn.mErrorCode;
    mId = txn.mId;

    if (txn.mHead != NULL)
    {

        mBuffer = txn.mBuffer;
        mHead = txn.mHead;
        mTail = txn.mTail;
        mNumBuffers = txn.mNumBuffers;
    }
    else
    {

        mBuffer = txn.mBuffer;
        mHead = mTail = NULL;
        mNumBuffers = 1;
    }
    // Binary: overrides the 1 set above.
    mNumBuffers = txn.mNumBuffers;
    mOwnBuffers = false;

    mAllowedServiceState = txn.mAllowedServiceState;
    mMode = txn.mMode;
}
/// Copies the fields as the copy constructor does.
// 0x83243B40
Transaction &Transaction::operator=(const Transaction &txn)
{
    if (this == &txn)
        return *this;

    mAddress = txn.mAddress;
    mSize = txn.mSize;
    mUsed = txn.mUsed;
    mKind = txn.mKind;
    mCode = txn.mCode;
    mErrorCode = txn.mErrorCode;
    mId = txn.mId;

    if (txn.mHead != NULL)
    {

        mBuffer = txn.mBuffer;
        mHead = txn.mHead;
        mTail = txn.mTail;
        mNumBuffers = txn.mNumBuffers;
    }
    else
    {

        mBuffer = txn.mBuffer;
        mHead = mTail = NULL;
        mNumBuffers = 1;
    }

    mNumBuffers = txn.mNumBuffers;
    mOwnBuffers = false;

    mAllowedServiceState = txn.mAllowedServiceState;
    mMode = txn.mMode;

    return *this;
}
// 0x83243CB8
void Transaction::DestroyInternalAllocation()
{
    if (mHead != NULL)
    {
        if (mOwnBuffers == true)
        {
            Transaction::Buffer *buf = mHead;
            Transaction::Buffer *bufNext = NULL;
            while (buf != NULL)
            {
                bufNext = buf->mNext;
                AllocatorImpl::InternalInstance()->Free(buf, ALLOCATION_TYPE_TRANSACTION);
                buf = bufNext;
            }
        }
        mNumBuffers = 0;
        mBuffer = NULL;
        mHead = mTail = NULL;
        mOwnBuffers = false;
    }
}
// 0x83243DA8
unsigned int Transaction::CalculateNewSize(unsigned int size, unsigned int dataSize)
{

    if (size == 0)
    {

        size = DEFAULT_BUFFER_SIZE();
        if (dataSize > size)
            size = (dataSize / size + 1) * size;
    }
    else
    {

        size += DEFAULT_BUFFER_SIZE();
        FESL_VERIFY(false && "Transaction Warning: Lazy alloc was too small");
    }

    return size;
}
// 0x83243F18
unsigned int Transaction::InitAddingData(unsigned int dataSize, const char *tagName)
{
    unsigned int size = 0;

    if (mNumBuffers == 0)
    {
        // No buffer yet.


        unsigned int size = DEFAULT_BUFFER_SIZE();
        if (dataSize > size)
            size = (dataSize / size + 1) * size;

        BeginInternallyAllocating(size);
    }
    else
    {
        // Fields are not repeated.
        FindAndEraseTag(tagName);
    }

    return size;
}
// 0x83244010
void Transaction::CreateNewBuffer(unsigned int size)
{
    AllocNamePusher tempMemPusher("Transaction::CreateNewBuffer");


    FESL_VERIFY(mHead != NULL);
    if (mHead != NULL)
    {

        Transaction::Buffer *newBuf = (Transaction::Buffer *)AllocatorImpl::InternalInstance()->Alloc(size + sizeof(Transaction::Buffer), ALLOCATION_TYPE_TRANSACTION);
        newBuf->mNext = NULL;
        newBuf->mSize = size;
        newBuf->mUsed = 0;

        // Link it in; its data follows the header.
        mTail->mNext = newBuf;
        mTail = newBuf;
        mBuffer = (char *)(newBuf + 1);


        memset(mBuffer, 0, size);

        mSize += size;
        mNumBuffers++;
    }
}
// 0x832441A8
void Transaction::BeginInternallyAllocating(unsigned int size)
{
    if (size == 0)
        mSize = DEFAULT_BUFFER_SIZE();
    else
        mSize = size;

    mUsed = 0;
    mHead = mTail = (Transaction::Buffer *)AllocatorImpl::InternalInstance()->Alloc(size + sizeof(Transaction::Buffer), ALLOCATION_TYPE_TRANSACTION);
    mHead->mNext = NULL;
    mHead->mSize = size;
    mHead->mUsed = 0;
    mBuffer = (char *)(mHead + 1);
    mNumBuffers = 1;
    mOwnBuffers = true;
    if (mBuffer != NULL)
    {
        mBuffer[0] = '\0';
    }
}
// 0x83244318
void Transaction::DestroyLastBuffer()
{

    FESL_VERIFY(mHead != NULL);


    if ((mHead != NULL) && (mHead != mTail))
    {
        Transaction::Buffer *buf = mHead;
        Transaction::Buffer *bufNext = NULL;
        while (buf != NULL)
        {
            bufNext = buf->mNext;

            if (bufNext == mTail)
            {

                if (mOwnBuffers)
                {
                    AllocatorImpl::InternalInstance()->Free(bufNext, ALLOCATION_TYPE_TRANSACTION);
                    bufNext = NULL;
                }
                mTail = buf;
                mTail->mNext = NULL;
                mBuffer = (char *)(mTail + 1);
                mNumBuffers--;
                break;
            }

            buf = bufNext;
        }
    }
    else
    {

        FESL_VERIFY(false && "Transaction::DestroyLastBuffer() has no effect on Head buffer.");
    }
}
// 0x832444F8
char *Transaction::CopyTransactionToContiguousBuffer(char *buffer, unsigned int size)
{
    Transaction::Buffer *buf = mHead;
    Transaction::Buffer *bufNext = NULL;
    unsigned int index = 0;
    while (buf != NULL)
    {
        bufNext = buf->mNext;
        memcpy(buffer + index, buf + 1, buf->mUsed);
        index += buf->mUsed;
        buf = bufNext;
    }

    return buffer;
}
// 0x832445B8
char *Transaction::Encode64TransactionToContiguousBuffer(char *buffer, unsigned int size)
{
    FESL_VERIFY(mHead != NULL);
    if (mHead != NULL)
    {
        if ((buffer == NULL) || (size < mUsed))
        {
            return NULL;
        }
        Transaction::Buffer *buf = mHead;
        Transaction::Buffer *bufNext = NULL;
        while (buf != NULL)
        {
            bufNext = buf->mNext;
            LobbyBase64Append(buf->mUsed, (const char *)(buf + 1), buffer);
            buf = bufNext;
        }

        return buffer;
    }
    return NULL;
}
// 0x832446E8
char *Transaction::GetCopyOfBuffer(char *buffer, unsigned int size)
{
    unsigned int sizeToCopy = (mUsed == 0) ? mSize : mUsed;
    if ((buffer == NULL) || (size < sizeToCopy))
    {

        FESL_VERIFY(false && "Transaction Warning: Problem copying buffer.");
        return NULL;
    }

    if (IsInternallyContiguous())
        return (char *)memcpy(buffer, mBuffer, sizeToCopy);
    return CopyTransactionToContiguousBuffer(buffer, size);
}
// 0x83244810
const char *Transaction::FindTag(const char *name) const
{
    if (mHead == NULL)
    {
        // The caller's buffer.
        const char *data = TagFieldFind(mBuffer, name);
        if (data != NULL)
            return data;
    }
    else
    {

        Transaction::Buffer *buf = mHead;
        Transaction::Buffer *bufNext = NULL;
        while (buf != NULL)
        {
            bufNext = buf->mNext;

            const char *data = TagFieldFind((const char *)(buf + 1), name);
            if (data != NULL)
                return data;

            buf = bufNext;
        }
    }
    return NULL;
}
// 0x832448F8
bool Transaction::FindAndEraseTag(const char *name)
{

    FESL_VERIFY(mHead != NULL);
    if (mHead != NULL)
    {
        char *pData = NULL;
        Transaction::Buffer *pBuf = mHead;
        while (pBuf != NULL)
        {
            pData = (char *)(mHead + 1);  // binary bug, kept: always the head buffer (pBuf only counts)
            const char *data = TagFieldFind(pData, name);
            if (data == NULL)
            {

                pBuf = pBuf->mNext;
                pData = NULL;
            }
            else
            {

                TagFieldDelete(pData, name);
                return true;
            }
        }
    }
    return false;
}
// 0x83244A28
bool Transaction::IsInError() const
{
    return mErrorCode != 0;
}

// 0x83244A68
int Transaction::GetErrorCode() const
{
    return mErrorCode;
}

// 0x83244A98
void Transaction::SetErrorCode(int e)
{
    mErrorCode = e;
}

// 0x83244AC8
void Transaction::AddInt(const char *name, int value)
{
    if ((mHead == NULL) && (mNumBuffers != 0))
    {
        // The caller's buffer: it does not grow.
        int len = TagFieldSetNumber(mBuffer, mSize, name, value);
        if (len < 0)
            mErrorCode = ERR_BUFFER_TOO_SMALL;
        else
            mUsed = len;
    }
    else
    {
        // The internal buffers: a full one gets a new one after it.

        InitAddingData(sizeof(int), name);


        int len = TagFieldSetNumber(mBuffer, mTail->mSize, name, value);
        if (len < 0)
        {

            CreateNewBuffer(DEFAULT_BUFFER_SIZE());


            len = TagFieldSetNumber(mBuffer, mTail->mSize, name, value);
        }
        mUsed += len - mTail->mUsed;
        mTail->mUsed = len;
    }
}
// 0x83244C60
void Transaction::AddUInt(const char *name, unsigned int value)
{
    AddInt(name, value);
}
// 0x83244C98
void Transaction::AddDate(const char *name, const FeslDate *value)
{
    char date[12];
    date[0] = '\0';

    sprintf(date, "%02d/%02d/%4d", value->GetMonth(), value->GetDay(), value->GetYear());
    AddString(name, date);
}
// 0x83244D58
void Transaction::AddDate(const char *name, const FeslDateTime *value)
{
    char date[12];
    date[0] = '\0';

    sprintf(date, "%02d/%02d/%4d", value->GetMonth(), value->GetDay(), value->GetYear());
    AddString(name, date);
}
// 0x83244E18
void Transaction::AddDateTime(const char *name, const FeslDateTime *value)
{


    char date[32];
    date[0] = '\0';

    sprintf(date, "%02d/%02d/%4d %02d:%02d:%02d +0000", value->GetMonth(), value->GetDay(), value->GetYear(), value->GetHour(), value->GetMin(), value->GetSecond());
    AddString(name, date);
}
// 0x83244EE8
void Transaction::AddChunkSize(int chunkSize)
{
    AddInt("chunkSize", chunkSize);
}
// 0x83244F20
int Transaction::GetInt(const char *name, int defaultValue) const
{
    const char *data = FindTag(name);
    if (data != NULL)
        return TagFieldGetNumber(data, defaultValue);

    return defaultValue;
}
// 0x83244F90
unsigned int Transaction::GetUInt(const char *name, unsigned int defaultValue) const
{
    return GetInt(name, defaultValue);
}
// 0x83244FD0
void Transaction::AddFloat(const char *name, float value)
{
    char buffer[64];
    sprintf(buffer, "%.4f", value);
    AddString(name, buffer);

    // (Other platforms' code.)































}
// 0x83245050
float Transaction::GetFloat(const char *name, float defaultValue) const
{
    const char *data = FindTag(name);
    if (data != NULL)
    {
        // (Other platforms' code.)




        return (float)atof(data);
    }

    return defaultValue;
}
/// Adds a 64-bit integer as decimal text.
// 0x832450C0
void Transaction::AddInt64(const char *name, __int64 value)
{
    char buf[32];

    sprintf(buf, "%I64d", value);
    AddString(name, buf);
}

// 0x83245138
__int64 Transaction::GetInt64(const char *name, __int64 defaultValue) const
{
    __int64 result = defaultValue;

    char data[64];
    if (GetString(name, data, sizeof(data)))
    {
        sscanf(data, "%I64d", &result);
    }

    return result;
}

// 0x832451E0
void Transaction::AddUInt64(const char *name, unsigned __int64 value)
{
    AddInt64(name, value);
}

// 0x83245218
unsigned __int64 Transaction::GetUInt64(const char *name, unsigned __int64 defaultValue) const
{
    return GetInt64(name, defaultValue);
}

// 0x83245258
void Transaction::AddBool(const char *name, bool value)
{
    AddInt(name, value != false); }


// 0x832452A0
bool Transaction::GetBool(const char *name, bool defaultValue) const
{
    int ival = GetInt(name, defaultValue != false);
    return ival != 0;
}
/// enough for it.
// 0x83245310
void Transaction::AddString(const char *name, const char *value)
{
    if ((mHead == NULL) && (mNumBuffers != 0))
    {

        int len = TagFieldSetString(mBuffer, mSize, name, value);
        if (len < 0)
            mErrorCode = ERR_BUFFER_TOO_SMALL;
        else
            mUsed = len;
    }
    else
    {
        if (name == NULL)
        {
            mErrorCode = ERR_INVALID_PARAMS;
            FESL_ASSERT(0 && "Transaction::AddString() Null value passed for name parameter.");
            return;
        }

        unsigned int length = (value != NULL) ? strlen(value) : strlen(name) + 32;
        unsigned int size = InitAddingData(length, name);


        int len = TagFieldSetString(mBuffer, mTail->mSize, name, value);
        if (len < 0)
        {

            size = CalculateNewSize(size, length);

            bool loopForever = true;
            while (loopForever == true)
            {

                CreateNewBuffer(size);


                len = TagFieldSetString(mBuffer, mTail->mSize, name, value);

                if (len < 0)
                {

                    FESL_VERIFY(false && "Transaction Warning: Adding large string and need to destroy last buffer");
                    DestroyLastBuffer();
                    size += DEFAULT_BUFFER_SIZE();
                }
                else
                    // It fits.
                    break;
            }
        }
        mUsed += len - mTail->mUsed;
        mTail->mUsed = len;
    }
}
// 0x832455E0
void Transaction::AddBinary(const char *name, const void *value, int length)
{
    if ((mHead == NULL) && (mNumBuffers != 0))
    {

        int len = TagFieldSetBinary(mBuffer, mSize, name, value, length);
        if (len < 0)
            mErrorCode = ERR_BUFFER_TOO_SMALL;
        else
            mUsed = len;
    }
    else
    {
        // The name, the data and room for the encoding.

        unsigned int sloppyLen = length + strlen(name) + 32;
        unsigned int size = InitAddingData(sloppyLen, name);


        int len = TagFieldSetBinary(mBuffer, mSize, name, value, length);
        if (len < 0)
        {

            size = CalculateNewSize(size, sloppyLen);

            bool loopForever = true;
            while (loopForever == true)
            {

                CreateNewBuffer(size);


                len = TagFieldSetBinary(mBuffer, mSize, name, value, length);

                if (len < 0)
                {

                    FESL_VERIFY(false && "Transaction Warning: Adding large binary and need to destroy last buffer");
                    DestroyLastBuffer();
                    size += DEFAULT_BUFFER_SIZE();
                }
                else

                    break;
            }
        }
        mUsed += len - mTail->mUsed;
        mTail->mUsed = len;
    }
}

// 0x83245838
bool Transaction::GetBinary(const char *name, void *buffer, int bufsize)
{
    const char *data = FindTag(name);
    if (data != NULL)
    {
        TagFieldGetBinary(data, buffer, bufsize);
        return true;
    }
    return false;
}
/// Adds a data block (text kept as is, special characters escaped), as AddBinary does.
// 0x832458B0
void Transaction::AddDataBlock(const char *name, const char *dataBlock, int dataSize)
{
    if ((mHead == NULL) && (mNumBuffers != 0))
    {

        int len = TagFieldSetDataBlock(mBuffer, mSize, name, dataBlock, dataSize);
        if (len < 0)
            mErrorCode = ERR_BUFFER_TOO_SMALL;
        else
            mUsed = len;
    }
    else
    {


        unsigned int sloppyLen = dataSize + strlen(name) + 32;
        unsigned int size = InitAddingData(sloppyLen, name);


        int len = TagFieldSetDataBlock(mBuffer, mSize, name, dataBlock, dataSize);
        if (len < 0)
        {

            size = CalculateNewSize(size, sloppyLen);

            bool loopForever = true;
            while (loopForever == true)
            {

                CreateNewBuffer(size);


                len = TagFieldSetDataBlock(mBuffer, mSize, name, dataBlock, dataSize);

                if (len < 0)
                {

                    FESL_VERIFY(false && "Transaction Warning: Adding large data block and need to destroy last buffer");
                    DestroyLastBuffer();
                    size += DEFAULT_BUFFER_SIZE();
                }
                else

                    break;
            }
        }
        mUsed += len - mTail->mUsed;
        mTail->mUsed = len;
    }
}
// 0x83245B08
void Transaction::AddRawData(const char *dataBlock, unsigned int dataSize)
{
    if ((mHead == NULL) && (mNumBuffers != 0))
    {

        if ((mSize - mUsed) < dataSize)
            mErrorCode = ERR_BUFFER_TOO_SMALL;
        else
        {
            memcpy(mBuffer + mUsed, dataBlock, dataSize);
            mUsed = strlen(mBuffer);
        }
    }
    else
    {


        unsigned int size = 0;

        if (mNumBuffers == 0)
        {

            size = DEFAULT_BUFFER_SIZE();
            if (dataSize > size)
                size = (dataSize / size + 1) * DEFAULT_BUFFER_SIZE();

            BeginInternallyAllocating(size);
        }

        if ((mTail->mSize - mTail->mUsed) < dataSize)
        {

            size = CalculateNewSize(size, dataSize);
            CreateNewBuffer(size);
        }


        memcpy(mBuffer, dataBlock, dataSize);
        mUsed += dataSize - mTail->mUsed;
        mTail->mUsed = dataSize;
    }
}
/// Copies the string field into buffer (size bytes); false (and an empty buffer) if there is none.
// 0x83245D40
bool Transaction::GetString(const char *name, char *buffer, unsigned int size) const
{
    const char *data = FindTag(name);
    if (data != NULL)
    {
        TagFieldGetString(data, buffer, size, "");
        return true;
    }
    buffer[0] = '\0';
    return false;
}
// 0x83245DD0
int Transaction::GetStringLength(const char *name) const
{
    const char *data = FindTag(name);
    if (data != NULL)
        return TagFieldGetString(data, NULL, 0, "");
    return -1;
}
/// Empties the record: internal buffers are cut back to the head.
// 0x83245E48
void Transaction::Clear()
{
    if (mHead != NULL)
    {

        Transaction::Buffer *buf = mHead->mNext;
        Transaction::Buffer *bufNext = NULL;
        while (buf != NULL)
        {
            bufNext = buf->mNext;
            AllocatorImpl::InternalInstance()->Free(buf, ALLOCATION_TYPE_TRANSACTION);
            buf = bufNext;
        }

        mSize = mHead->mSize;
        mHead->mNext = NULL;
        mHead->mUsed = 0;
        mTail = mHead;
        mNumBuffers = 1;
        mBuffer = (char *)(mHead + 1);
    }

    if (mBuffer != NULL)
        mBuffer[0] = '\0';

    mUsed = 0;
    mErrorCode = 0;
    mAllowedServiceState = kFeslConnReady;
}

} // namespace Fesl

// The lobby TagField helpers of this file (an older form of DirtySock's lobbytagfield.c).

static char g_divider = 10;  // the field divider ("\n")

// "%xx" escapes: the high and low hex digit of each byte.
static const unsigned char top_encode[260] =
    "0000000000000000111111111111111122222222222222223333333333333333"
    "4444444444444444555555555555555566666666666666667777777777777777"
    "88888888888888889999999999999999aaaaaaaaaaaaaaaabbbbbbbbbbbbbbbb"
    "ccccccccccccccccddddddddddddddddeeeeeeeeeeeeeeeeffffffffffffffff";
static const unsigned char btm_encode[260] =
    "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
    "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
    "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
    "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

// Field name comparison: letters upper case, digits and '_' themselves, ':' and '=' end a name (1), others 0.
static const unsigned char cmp_name[256] =
{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 1, 0, 0, 1, 0, 0,
    0, 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O',
    'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', 0, 0, 0, 0, '_',
    0, 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O',
    'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z'
};

// Base64 -> 6-bit value, indexed by the character minus '+' (-1: not a Base64 character).
static const char _LobbyBase64_strDecode[80] =
{
    62, -1, -1, -1, 63, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, -1, -1, -1, -1, -1, -1, -1, 0, 1, 2, 3, 4,
    5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, -1, -1, -1, -1, -1, -1,
    26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51
};

namespace Fesl {

























/// Writes "name=" at item; with no name the record is emptied. Returns the position after it.
// 0x832462E8
static unsigned char *_TagFieldNametag(char *record, unsigned char *item, const char *name)
{

    if (name == NULL)
    {

        *record = 0;
    }
    else
    {

        while (*name != 0)
        {
            *item++ = *name++;
        }

        *item++ = '=';
    }

    return item;
}
// 0x83246390
static int _TagFieldInsert(char *_record, int reclen, const unsigned char *data)
{
    int len;
    int adj;
    unsigned char *equ;
    unsigned char *s1, *s2;
    unsigned char c1, c2, *record = (unsigned char *)_record;

    // Validate the record and the data.
    if (record == NULL)
        return -1;


    if ((data == NULL) || ((unsigned int)*data <= ' '))
        return -1;

    // "~": append at the end of the record.
    if (*data == '~') {

        // Find the end; a field before it gets a divider.
        for (equ = record; *equ != 0; ++equ)
            ;

        if ((equ != record) && (equ[-1] >= ' ') && (equ[-1] != g_divider) && (equ < record + reclen - 1)) {
            *equ++ = g_divider;
            *equ = 0;
        }
        s1 = s2 = equ;

    } else {

        // Look for the field of the same name.
        equ = record;
        for (;;) {
            if (*equ == 0) {
                // Not found: insert at the end (a field before it gets a divider).
                if ((equ != record) && (equ[-1] >= ' ') && (equ[-1] != g_divider) && (equ < record + reclen - 1)) {
                    *equ++ = g_divider;
                    *equ = 0;
                }

                s1 = s2 = equ;
                break;
            }

            // Skip white space.
            if (*equ <= ' ') {
                ++equ;
                continue;
            }

            // A field without a name.
            if (cmp_name[*equ] == 1) {
                s1 = s2 = equ;
                break;
            }

            // Compare the names.
            for (len = 0; ; ++len) {
                c1 = cmp_name[equ[len]];
                c2 = cmp_name[data[len]];
                if ((c1 != c2) || (c1 < 2))
                    break;
            }

            // Same name: the field ends at the next divider.
            if (c1 + c2 == 2) {

                for (s1 = s2 = equ; *s2 >= ' '; ++s2)
                    ;
                if (*s2 > 0)
                    ++s2;
                break;
            }

            // Skip to the next field.
            do {
                ++equ;
            } while (*equ >= ' ');
        }
    }

    // The data's length with its divider.
    for (len = 0; (unsigned int)data[len] >= ' '; ++len)
        ;

    ++len;

    // The size change.
    adj = len - (s2 - s1);

    // The end of the record.
    for (equ = s2; *equ != 0; ++equ)
        ;

    ++equ;

    // Room for it?
    if ((adj > 0) && ((record + reclen) - equ < adj))
        return -1;

    // Unchanged.
    if ((adj == 0) && (memcmp(s1, data, len) == 0))
        return 0;

    // Make room or close the gap.
    if (adj > 0)
        memmove(s2 + adj, s2, equ - s2);


    if (adj < 0)
        memmove(s1, s1 - adj, equ - (s1 - adj));

    // Copy the field in.
    memcpy(s1, data, len);

    // Terminate it: the last field ends the record unless the divider is a line feed.
    if ((s1[len] == 0) && (g_divider != '\n'))
        s1[len - 1] = 0;
    else
        s1[len - 1] = g_divider;


    return len - 1;
}
// 0x83245F98
static int TagFieldSetDataBlock(char *record, int reclen, const char *name, const char *_value, int dataSize)
{
    unsigned char *data;
    const unsigned char *space;
    const unsigned char *value = (const unsigned char *)_value;

    // The field is built in a temporary buffer (the data plus room for the name and escapes).
    unsigned char *item = (unsigned char *)AllocatorImpl::InternalInstance()->Alloc(dataSize + 512, ALLOCATION_TYPE_TEMPORARY_USE);
    unsigned int left = 4;  // binary: unsigned and small, so "left" wraps and never limits the copy


    if (value == NULL) {
        // No value: delete the field (binary bug, kept: item leaks).
        TagFieldDelete(record, name);
        return 0;
    }

    // "name=".
    data = _TagFieldNametag(record, item, name);
    left -= data - item;

    // Quoted when there is a space.
    for (space = value; (*space != 0) && (*space != ' '); ++space)
        ;


    if (*space == ' ') {

        *data++ = '"';
        left--;
    }


    for (; (*value != 0) && (left > 0); ++value) {

        if ((*value < ' ') || (*value == 127) || (*value == '=') || (*value == '"') || (*value == ':') || (*value == '%') || (*value == '^')) {
            if (left >= 3) {

                *data++ = '%';
                *data++ = top_encode[*value];
                *data++ = btm_encode[*value];
            }
            left -= 3;
        } else {
            *data++ = *value;
            left--;
        }
    }
    if (left <= 0)
        return -1;


    if (*space == ' ') {

        if (left <= 0)
            return -1;
        *data++ = '"';
    }

    if (left <= 0)
        return -1;


    *data = 0;


    int ret = _TagFieldInsert(record, reclen, item);


    AllocatorImpl::InternalInstance()->Free(item, ALLOCATION_TYPE_TEMPORARY_USE);

    return ret;
}



/// Adds binary content as a Base64 data block.
// 0x832468C0
void Transaction::AddBase64Content(const char *name, const void *content, unsigned int contentSize)
{
    // Encode into a temporary buffer (4 characters per 3 bytes, rounded up, and a terminator), then add it.




    char *tempBuffer = NULL;
    unsigned int base64Size = ((contentSize + 2) / 3) * 4;
    tempBuffer = (char *)AllocatorImpl::InternalInstance()->Alloc(base64Size + 1, ALLOCATION_TYPE_TEMPORARY_USE);
    if (tempBuffer == NULL)
    {
        Debug::Instance()->Logf(0, "--- out of memory\n");
        FESL_VERIFY(false && "Transaction Warning: AddBase64Content out of memory");
        return;
    }

    LobbyBase64Encode(contentSize, (const char *)content, tempBuffer);

    AddDataBlock(name, tempBuffer, base64Size + 1);

    AllocatorImpl::InternalInstance()->Free(tempBuffer, ALLOCATION_TYPE_TEMPORARY_USE);
}
/// Reads Base64 content into buffer (bufSize bytes); false if the field is missing.
// 0x83246A38
bool Transaction::GetBase64Content(const char *name, void *buffer, unsigned int bufSize)
{
    char *tempBuffer = NULL;

    tempBuffer = (char *)AllocatorImpl::InternalInstance()->Alloc(((bufSize + 2) / 3) * 4 + 1, ALLOCATION_TYPE_TEMPORARY_USE);
    if (tempBuffer == NULL)
    {
        Debug::Instance()->Logf(0, "--- out of memory\n");
        FESL_VERIFY(false && "Transaction Warning: GddBase64Content out of memory");
        return false;
    }

    bool exists = GetString(name, tempBuffer, ((bufSize + 2) / 3) * 4 + 1);
    if (!exists)
    {
        AllocatorImpl::InternalInstance()->Free(tempBuffer, ALLOCATION_TYPE_TEMPORARY_USE);
        return false;
    }

    LobbyBase64Decode(((int)(bufSize + 2) / 3) * 4, tempBuffer, (char *)buffer);

    AllocatorImpl::InternalInstance()->Free(tempBuffer, ALLOCATION_TYPE_TEMPORARY_USE);

    return true;
}
























/// Decodes the last four characters of a Base64 text into pOutput (two bytes): 1 if that group is incomplete
/// (padded: more data can be merged into it), else 0.
// 0x83247188
static int LobbyBase64DecodeEnd(int iInputLen, const char *pInput, char *pOutput)
{
    char ci0, ci1, ci2, ci3;
    char co0, co1, co2, co3;
    const char *decode = _LobbyBase64_strDecode;
    if (((iInputLen % 4) != 0) || (iInputLen < 4))
        // (whole groups only, at least one)
        return 0;
    if (iInputLen != 0)
    {
        ci0 = pInput[iInputLen - 4];
        ci1 = pInput[iInputLen - 3];
        ci2 = pInput[iInputLen - 2];
        ci3 = pInput[iInputLen - 1];

        if ((ci0 < '+') || (ci1 < '+') || (ci2 < '+') || (ci3 < '+') || (ci0 > 'z') || (ci1 > 'z') || (ci2 > 'z') || (ci3 > 'z'))
            return 0;
        co0 = decode[ci0 - '+'];
        co1 = decode[ci1 - '+'];
        co2 = decode[ci2 - '+'];
        co3 = decode[ci3 - '+'];


        if ((co0 >= 0) && (co1 >= 0))
        {

            if ((co2 >= 0) && (co3 >= 0))
            {
                // A complete group: nothing to merge.
                pOutput[0] = 0;
                pOutput[1] = 0;
                return 0;
            }
            else if ((ci2 == '=') && (ci3 == '='))
            {
                // One byte in the group.
                pOutput[0] = (co0 << 2) | ((co1 >> 4) & 0x3);
                pOutput[1] = 0;
                return 1;
            }
            else if ((co2 >= 0) && (ci3 == '='))
            {
                // Two bytes in the group.
                pOutput[0] = (co0 << 2) | ((co1 >> 4) & 0x3);
                pOutput[1] = ((co1 & 0x3f) << 4) | ((co2 >> 2) & 0x3f);
                return 1;
            }
        }
        else
        {
            // Illegal input character.
            return 0;
        }
    }

    return 0;
}
/// Appends input to the Base64 text in pOutput, first completing its padded last group.
// 0x83246C10
static void LobbyBase64Append(int iInputLen, const char *pInput, char *pOutput)
{
    int o = strlen(pOutput);
    int i = 0;
    const char *encode = _LobbyBase64_strEncode;
    char extra[2] = { 0 };

    // A padded last group gets the first input bytes.
    if (LobbyBase64DecodeEnd(o, pOutput, extra) != 0)
    {
        // One byte in it: two more complete it.

        if (extra[1] == 0)
        {

            pOutput[o - 4] = encode[(extra[0] >> 2) & 0x3f];
            pOutput[o - 3] = encode[((extra[0] & 0x3) << 4) | ((pInput[i] >> 4) & 0x0f)];
            pOutput[o - 2] = encode[((pInput[i] & 0xf) << 2) | ((pInput[i + 1] >> 6) & 0x03)];
            pOutput[o - 1] = encode[(pInput[i + 1] & 0x3f)];
            i += 2;
            iInputLen -= 2;
        }
        else
        {
            // Two bytes in it: one more completes it.
            pOutput[o - 4] = encode[(extra[0] >> 2) & 0x3f];
            pOutput[o - 3] = encode[((extra[0] & 0x3) << 4) | ((extra[1] >> 4) & 0x0f)];
            pOutput[o - 2] = encode[((extra[1] & 0xf) << 2) | ((pInput[i] >> 6) & 0x03)];
            pOutput[o - 1] = encode[(pInput[i] & 0x3f)];
            i += 1;
            iInputLen -= 1;
        }
    }

    // The rest as in LobbyBase64Encode.
    while (iInputLen >= 3)
    {
        pOutput[o + 0] = encode[(pInput[i] >> 2) & 0x3f];
        pOutput[o + 1] = encode[((pInput[i] & 0x3) << 4) | ((pInput[i + 1] >> 4) & 0x0f)];
        pOutput[o + 2] = encode[((pInput[i + 1] & 0xf) << 2) | ((pInput[i + 2] >> 6) & 0x03)];
        pOutput[o + 3] = encode[(pInput[i + 2] & 0x3f)];
        o += 4;
        i += 3;
        iInputLen -= 3;
    }
    switch (iInputLen)
    {
        case 1:
            pOutput[o + 0] = encode[(pInput[i] >> 2) & 0x3f];
            pOutput[o + 1] = encode[((pInput[i] & 0x3) << 4)];
            pOutput[o + 2] = '=';
            pOutput[o + 3] = '=';
            o += 4;
            break;
        case 2:
            pOutput[o + 0] = encode[(pInput[i] >> 2) & 0x3f];
            pOutput[o + 1] = encode[((pInput[i] & 0x3) << 4) | ((pInput[i + 1] >> 4) & 0x0f)];
            pOutput[o + 2] = encode[((pInput[i + 1] & 0xf) << 2)];
            pOutput[o + 3] = '=';
            o += 4;
            break;
    }
    pOutput[o] = '\0';
}

} // namespace Fesl
