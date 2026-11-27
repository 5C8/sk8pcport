// (c) Electronic Arts. All Rights Reserved.





/// \file
/// Fesl::Transaction: one Plasma (FESL) message, a set of named text fields with its kind,
/// code and id, kept in a caller-supplied buffer or in a chain of internally allocated buffers.
/// The inline members sit on the lines the binary's line records give them, hence the blank stretches.





#ifndef FESL_TRANSACTION_H
#define FESL_TRANSACTION_H





#if defined _MSC_VER
    #pragma once
#endif





#include "address.h"





namespace Fesl {





class FeslDate;
class FeslDateTime;





/// Error code (Transaction::GetErrorCode) of a transaction its transactor cancelled before it completed
/// (TransactorImpl::Cancel, TransactorImpl::CancelByTransactorObject).
enum { kTransactionErrorCancelled = -104 };





// A transaction that got no answer in time fails with ERR_TIMEOUT (-102, feslgeneral.h; TransactorImpl's timeout,
// and the communicator reports its own waits for notices with it).





/// A Plasma message: the kind (the service, a four-character code such as 'pnow'), the code, the
/// id and error code, and the named fields added with the Add* functions and read back with the
/// Get* ones. The fields live in the buffer set with SetBuffer or, once data is added without
/// one, in a chain of Buffer blocks the transaction allocates and frees itself.
class Transaction
{
public:
    /// Header of one internally allocated block; the block's data follows it.
    struct Buffer
    {
        unsigned int mSize;
        unsigned int mUsed;
        Transaction::Buffer *mNext;





        Buffer(unsigned int size, Transaction::Buffer *next);
    };





private:
    InternetAddress mAddress;
    char *mBuffer;
    unsigned int mSize;
    unsigned int mUsed;
    int mKind;
    int mCode;
    int mErrorCode;
    int mId;
    int mAllowedServiceState;
    bool mMode;
    Transaction::Buffer *mHead;
    Transaction::Buffer *mTail;
    unsigned int mNumBuffers;
    bool mOwnBuffers;





public:
    Transaction(const Transaction &txn);





    Transaction(unsigned int size);





    Transaction(char *buf, unsigned int size);





    Transaction();





    ~Transaction();





    Transaction &operator=(const Transaction &txn);





    void SetKind(int k)  // 0x83254008
    {
        mKind = k;
    }









    int GetKind() const  // 0x83264638
    {
        return mKind;
    }











    void SetCode(int c)  // 0x832778A0
    {
        mCode = c;
    }









    int GetCode() const  // 0x83266998
    {
        return mCode;
    }









    char *GetBuffer() const  // 0x82CBD568
    {
        return mBuffer;
    }











    void SetBuffer(char *buf)  // 0x83258A60
    {
        DestroyInternalAllocation();
        mBuffer = buf;
        mNumBuffers = 1;
    }











    unsigned int GetSize() const  // 0x832737F8
    {
        return mSize;
    }











    void SetSize(unsigned int size)  // 0x83269118
    {
        mSize = size;
    }














    unsigned int GetUsed() const  // 0x83277B38
    {
        return mUsed;
    }











    void SetUsed(unsigned int used)  // 0x832778D0
    {
        mUsed = used;
    }













    int GetId() const  // 0x82CBD578
    {
        return mId;
    }











    void SetId(int id)  // 0x83264668
    {
        mId = id;
    }

















    int GetAllowedServiceState() const  // 0x83277AD8
    {
        return mAllowedServiceState;
    }

















    void SetAllowedServiceState(int state)  // 0x8325DDA8
    {
        mAllowedServiceState = state;
    }










    bool GetMode() const  // 0x83277B68
    {
        return mMode;
    }












    void SetMode(bool mode)  // 0x83277B98
    {
        mMode = mode;
    }












    void SetAddress(const InternetAddress *address)  // 0x83277900
    {
        mAddress = *address;
    }











    const InternetAddress *GetAddress()  // 0x83277A28
    {
        return &mAddress;
    }













    void AddInt(const char *name, int value);













    void AddUInt(const char *name, unsigned int value);













    void AddDate(const char *name, const FeslDateTime *value);












    void AddDate(const char *name, const FeslDate *value);













    void AddDateTime(const char *name, const FeslDateTime *value);













    void AddChunkSize(int chunkSize);












    int GetInt(const char *name, int defaultValue) const;













    unsigned int GetUInt(const char *name, unsigned int defaultValue) const;













    void AddInt64(const char *name, __int64 value);












    __int64 GetInt64(const char *name, __int64 defaultValue) const;













    void AddUInt64(const char *name, unsigned __int64 value);













    unsigned __int64 GetUInt64(const char *name, unsigned __int64 defaultValue) const;













    void AddFloat(const char *name, float value);












    float GetFloat(const char *name, float defaultValue) const;













    void AddBool(const char *name, bool value);













    bool GetBool(const char *name, bool defaultValue) const;












    void AddString(const char *name, const char *value);













    void AddBinary(const char *name, const void *value, int length);













    bool GetBinary(const char *name, void *buffer, int bufsize);












    void AddDataBlock(const char *name, const char *dataBlock, int dataSize);













    void AddRawData(const char *dataBlock, unsigned int dataSize);













    bool GetString(const char *name, char *buffer, unsigned int size) const;













    int GetStringLength(const char *name) const;












    void AddBase64Content(const char *name, const void *content, unsigned int contentSize);













    bool GetBase64Content(const char *name, void *buffer, unsigned int bufSize);













    bool IsInError() const;












    int GetErrorCode() const;













    void SetErrorCode(int e);













    void Clear();












    bool IsInternallyAllocating()  // 0x83277930
    {
        return mHead != 0;
    }










    bool IsInternallyContiguous()  // 0x832776E8
    {
        return mHead == NULL || mHead == mTail;
    }














    bool IsBufferReady()  // 0x83277970
    {
        return mNumBuffers != 0;
    }

    char *Encode64TransactionToContiguousBuffer(char *buffer, unsigned int size);

    char *GetCopyOfBuffer(char *buffer, unsigned int size);

private:
    void DestroyInternalAllocation();

    unsigned int CalculateNewSize(unsigned int size, unsigned int dataSize);

    unsigned int InitAddingData(unsigned int dataSize, const char *tagName);

    void CreateNewBuffer(unsigned int size);

    void BeginInternallyAllocating(unsigned int size);

    const char *FindTag(const char *name) const;

    bool FindAndEraseTag(const char *name);

    void DestroyLastBuffer();

    char *CopyTransactionToContiguousBuffer(char *buffer, unsigned int size);
};

} // namespace Fesl

#endif // FESL_TRANSACTION_H
