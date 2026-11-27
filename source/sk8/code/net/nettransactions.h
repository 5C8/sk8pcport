// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The online layer's transactions: TransactionBase and the account, terms of service, play history,
/// recent skaters, HTTP file and announcement requests made through Fesl (Plasma).

#ifndef NET_NETTRANSACTIONS_H
#define NET_NETTRANSACTIONS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netinterfaces.h"
#include "EASTL/array.h"
#include "fesl/feslgeneral.h"
#include "fesl/namevaluepair.h"
#include "rw/core/xml/xml.h"
#include "xcore/containers/xcontainer_common.h"

#include <string.h>

namespace rw {
namespace core {
namespace xml {

struct Attribute;

} // namespace xml
} // namespace core
} // namespace rw

namespace Fesl { class Transactor; }

namespace Sk8 {
namespace Net {

/// Base of the online transactions: the transaction ids, the error code of the finished request and
/// the Fesl plumbing (OnStart fills a Fesl::Transaction through FillTransaction and starts it on the
/// derived class's transactor; OnCompleted records the error and reads the results with GetResults).
class TransactionBase : public ITransaction
{
    int mId;
    int mPlasmaTransactionId;
    int mError;

public:
    // 0x82C4BEC8
    TransactionBase()
        : mId(-1),
          mPlasmaTransactionId(-1),
          mError(0)
    {
    }

    // 0x82C3DE90
    virtual int GetTransactionId() const
    {
        return mId;
    }

    // 0x82C3DEA0
    virtual int GetPlasmaTransactionId() const
    {
        return mPlasmaTransactionId;
    }

    // 0x82C3DEB0
    virtual bool HasError() const
    {
        return mError != 0;
    }

    // 0x82C3DED0
    virtual int GetErrorCode() const
    {
        return mError;
    }

protected:
    virtual int OnStart(Fesl::Transaction *ft, void (*cb)(Fesl::Transaction *, void *), void *userData);

    virtual void OnCompleted(Fesl::Transaction *ftIn);

    virtual void Cancel();

    virtual Fesl::Transactor *GetTransactor() = 0;

    virtual void FillTransaction(Fesl::Transaction *) = 0;

    virtual void GetResults(Fesl::Transaction *) = 0;

    // 0x82C3DEE0
    virtual bool IsEndOfTransactionChain()
    {
        return true;
    }
};

/// Reads the account's e-mail preferences (mails from EA, from third parties).
class Transaction_GetAccountInfo : public TransactionBase
{
    typedef Ptr<Transaction_GetAccountInfo> Ptr;
    typedef CastPtr<Transaction_GetAccountInfo> CastPtr;
public:
    /// The e-mail preferences read (both allowed until the reply says otherwise).
    struct AccountInfo
    {
        bool allowEAEmail;
        bool allowThirdPartyEmail;

        // 0x82CD10A0
        AccountInfo()
        : allowEAEmail(true),
              allowThirdPartyEmail(true)
        {
        }
    };

    Transaction_GetAccountInfo::AccountInfo mAccountInfo;

    // 0x82CD1038
    static Transaction_GetAccountInfo *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 32)
            return NULL;
        return static_cast<Transaction_GetAccountInfo *>(trans);
    }

    // 0x82CE0C00
    virtual unsigned int GetType() const
    {
        return 32;
    }

    // 0x82CE0B90
    Transaction_GetAccountInfo()
    {
    }

private:
    virtual Fesl::Transactor *GetTransactor();

    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *result);
};

/// Downloads the game's announcements file (Announcements.xml on the EA download server) and parses
/// it as an XML document: one Announcement (date, short and long text) per announcement element.
class Transaction_GetAnnouncements : public TransactionBase, private rw::core::xml::ICallback
{
    typedef Ptr<Transaction_GetAnnouncements> Ptr;
    typedef CastPtr<Transaction_GetAnnouncements> CastPtr;
public:
    /// One announcement, allocated from the online heap.
    struct Announcement
    {
        eastl::basic_string<char,xcore::eastl_allocator<32,0> > date;
        eastl::basic_string<char,xcore::eastl_allocator<32,0> > shortText;
        eastl::basic_string<char,xcore::eastl_allocator<32,0> > longText;

        // 0x82CBC4F8
        static void *operator new(unsigned int size, const char *debugName)
        {
            return OnlineAlloc(size, debugName);
        }

        // 0x82CBC500
        static void operator delete(void *ptr)
        {
            OnlineFree(ptr);
        }

        static void operator delete(void *, const char *);
    };

    typedef eastl::fixed_vector<Transaction_GetAnnouncements::Announcement *,32,1,eastl::allocator> Announcements;
private:
    char *mBuffer;
    unsigned int mBufferSize;
    eastl::fixed_vector<Transaction_GetAnnouncements::Announcement *,32,1,eastl::allocator> mAnnouncements;
    eastl::basic_string<char,xcore::eastl_allocator<32,0> > mElement;

public:
    // 0x82C1BE10
    static Transaction_GetAnnouncements *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 35)
            return NULL;
        return static_cast<Transaction_GetAnnouncements *>(trans);
    }

    // 0x82CE65C0
    virtual unsigned int GetType() const
    {
        return 35;
    }

    Transaction_GetAnnouncements();

    virtual ~Transaction_GetAnnouncements();

    // 0x82C32E30
    unsigned int GetCount() const
    {
        return mAnnouncements.size();
    }

    // 0x82C32E50
    const Transaction_GetAnnouncements::Announcement &GetAnnouncement(unsigned int i) const
    {
        return *mAnnouncements[i];
    }

protected:
    virtual Fesl::Transactor *GetTransactor();

    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *ft);

private:
    // 0x82CE65D0
    virtual void StartDocument()
    {
    }

    // 0x82CE65D8
    virtual void EndDocument()
    {
    }

    // 0x82CE65E0
    virtual unsigned int GetErrorCount() const
    {
        return 0;
    }

    // 0x82CE65F0
    virtual void EndElement(const char *name, unsigned int namelen)
    {
    }

    // 0x82CE65F8
    virtual void Cdata(const char *data, unsigned int datalen)
    {
    }

    virtual void StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

    virtual void Characters(const char *characters, unsigned int charLen);
};

/// Downloads a file over HTTP into a buffer the caller provides (mFileSize: the buffer size, then
/// the size received).
class Transaction_GetHTTPFile : public TransactionBase
{
    typedef Ptr<Transaction_GetHTTPFile> Ptr;
    typedef CastPtr<Transaction_GetHTTPFile> CastPtr;
    eastl::basic_string<char,eastl::allocator> mUrl;
    void *mBuffer;
    unsigned int mFileSize;
    int mHTTPResult;

public:
    // 0x82C1BD78
    static Transaction_GetHTTPFile *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 34)
            return NULL;
        return static_cast<Transaction_GetHTTPFile *>(trans);
    }

    // 0x82C5E460
    virtual unsigned int GetType() const
    {
        return 34;
    }

    // 0x82C5E3A0
    Transaction_GetHTTPFile(const char *url, void *buffer, unsigned int bufferSize)
        : mUrl(url),
          mBuffer(buffer),
          mFileSize(bufferSize),
          mHTTPResult(0)
    {
    }

    // 0x82C1BDE0
    void *GetFile() const
    {
        return mBuffer;
    }

    // 0x82C1BDF0
    unsigned int GetFileSize() const
    {
        return mFileSize;
    }

    // 0x82C1BE00
    int GetHTTPResult() const
    {
        return mHTTPResult;
    }

protected:
    virtual Fesl::Transactor *GetTransactor();

    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *ft);
};

/// Requests only the header of an HTTP file, for its size and the HTTP result code.
class Transaction_GetHTTPFileHeader : public TransactionBase
{
    typedef Ptr<Transaction_GetHTTPFileHeader> Ptr;
    typedef CastPtr<Transaction_GetHTTPFileHeader> CastPtr;
    eastl::basic_string<char,eastl::allocator> mUrl;
    eastl::array<char,4096> mBuffer;
    unsigned int mFileSize;
    int mHTTPResult;

public:
    // 0x82C1BCF0
    static Transaction_GetHTTPFileHeader *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 33)
            return NULL;
        return static_cast<Transaction_GetHTTPFileHeader *>(trans);
    }

    // 0x82C5E290
    virtual unsigned int GetType() const
    {
        return 33;
    }

    // 0x82C5E1C0
    Transaction_GetHTTPFileHeader(const char *url)
        : mUrl(url),
          mFileSize(0),
          mHTTPResult(0)
    {
    }

    // 0x82C1BD58
    unsigned int GetFileSize() const
    {
        return mFileSize;
    }

    // 0x82C1BD68
    int GetHTTPResult() const
    {
        return mHTTPResult;
    }

    // 0x82C32E20
    const char *GetUrl() const
    {
        return mUrl.c_str();
    }

protected:
    virtual Fesl::Transactor *GetTransactor();

    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *ft);
};

/// Gets the player's recent games (up to 20): first the game ids (TS_GET_GUIDS), then each game's
/// challenge, position and score (TS_GET_PLAYER_INFO); a chain of transactions until all are read.
class Transaction_GetPlayHistory : public TransactionBase
{
    typedef Ptr<Transaction_GetPlayHistory> Ptr;
    typedef CastPtr<Transaction_GetPlayHistory> CastPtr;
public:
    /// Which games to list.
    enum PlayHistoryFilter
    {
        PHF_Ranked = 1,
        PHF_Unranked = 0,
        PHF_Any = 2,
    };

    /// The step of the transaction chain.
    enum TransState
    {
        TS_GET_GUIDS = 0,
        TS_GET_PLAYER_INFO = 1,
    };

    /// One game of the history: the challenge played, the player's position and score (-1: unknown).
    struct PlayHistoryGame
    {
        int position;
        char challengeKey[64];
        int score;

        // 0x82C1BB20
        PlayHistoryGame()
        : position(-1),
              score(-1)
        {
            challengeKey[0] = 0;
        }
    };

private:
    Transaction_GetPlayHistory::PlayHistoryGame mPlayHistory[20];
    int mNumberOfGames;
    int mCounter;
    Fesl::Guid mGameIds[20];
    Transaction_GetPlayHistory::TransState mTransState;
    Transaction_GetPlayHistory::PlayHistoryFilter mFilter;

public:
    // 0x82C1BAB8
    static Transaction_GetPlayHistory *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 16)
            return NULL;
        return static_cast<Transaction_GetPlayHistory *>(trans);
    }

    // 0x82C4C080
    virtual unsigned int GetType() const
    {
        return 16;
    }

    // 0x82C4BF90
    Transaction_GetPlayHistory(Transaction_GetPlayHistory::PlayHistoryFilter filter)
        : mNumberOfGames(0),
          mCounter(0),
          mTransState(TS_GET_GUIDS),
          mFilter(filter)
    {
    }

    // 0x82C1BB40
    const Transaction_GetPlayHistory::PlayHistoryGame GetHistoryGameByIndex(int index) const
    {
        return mPlayHistory[index];
    }

    // 0x82C1BBA0
    const int GetNumberOfGames() const
    {
        return mNumberOfGames;
    }

private:
    virtual Fesl::Transactor *GetTransactor();

    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *result);

    virtual bool IsEndOfTransactionChain();
};

/// Base of the transactions on the player's "recent_player_user_ids" Plasma record (the skaters met
/// online lately).
class Transaction_RecentSkatersTransactionBase : public TransactionBase
{
public:
    enum
    {
        MAX_KEY_SIZE = 32,
    };


    // 0x82C4C228
    Transaction_RecentSkatersTransactionBase()
    {
    }

    // 0x82C3DE78
    virtual ~Transaction_RecentSkatersTransactionBase()
    {
    }

protected:
    virtual Fesl::Transactor *GetTransactor();

    virtual void FillTransaction(Fesl::Transaction *) = 0;

    virtual void GetResults(Fesl::Transaction *) = 0;
};

/// Reads the user ids of the recently met skaters (up to 50).
class Transaction_GetRecentSkaterUserIds : public Transaction_RecentSkatersTransactionBase
{
    typedef Ptr<Transaction_GetRecentSkaterUserIds> Ptr;
    typedef CastPtr<Transaction_GetRecentSkaterUserIds> CastPtr;
    __int64 mRecentPlayerUserIds[50];
    int mNumberOfRecentPlayers;

    /// The error code of a read that found no record (the player has met nobody yet).
    enum
    {
        kNoRecordError = 5000
    };

public:
    // 0x82C1BC18
    static Transaction_GetRecentSkaterUserIds *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 17)
            return NULL;
        return static_cast<Transaction_GetRecentSkaterUserIds *>(trans);
    }

    // 0x82C4C2F0
    virtual unsigned int GetType() const
    {
        return 17;
    }

    // 0x82C4C288
    Transaction_GetRecentSkaterUserIds()
        : mNumberOfRecentPlayers(0)
    {
    }

    // 0x82C1BC80
    int GetRecentSkatersCount()
    {
        return mNumberOfRecentPlayers;
    }

    // 0x82C1BC90
    __int64 GetSkaterIdByIndex(int index)
    {
        return mRecentPlayerUserIds[index];
    }

    // 0x82C1BCA8
    bool HasNoRecord()
    {
        return GetErrorCode() == kNoRecordError;
    }

protected:
    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *result);
};

/// Gets the terms of service text.
class Transaction_GetTermsOfService : public TransactionBase
{
    typedef Ptr<Transaction_GetTermsOfService> Ptr;
    typedef CastPtr<Transaction_GetTermsOfService> CastPtr;
    eastl::basic_string<char,eastl::allocator> mTos;

public:
    // 0x82C1BBB0
    static Transaction_GetTermsOfService *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 30)
            return NULL;
        return static_cast<Transaction_GetTermsOfService *>(trans);
    }

    // 0x82C4C1B0
    virtual unsigned int GetType() const
    {
        return 30;
    }

    // 0x82C4C100
    Transaction_GetTermsOfService()
    {
    }

    // 0x82C32E10
    const char *GetTermsOfService() const
    {
        return mTos.c_str();
    }

private:
    virtual Fesl::Transactor *GetTransactor();

    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *ft);
};

/// Sets the account's e-mail preferences (mails from EA, from third parties).
class Transaction_UpdateAccountInfo : public TransactionBase
{
    typedef Ptr<Transaction_UpdateAccountInfo> Ptr;
    typedef CastPtr<Transaction_UpdateAccountInfo> CastPtr;
    bool mAllowEAEmail;
    bool mAllowThirdPartyEmail;

public:
    // 0x82CD0E38
    static Transaction_UpdateAccountInfo *Cast(ITransaction *trans)
    {
        if (trans == NULL || trans->GetType() != 31)
            return NULL;
        return static_cast<Transaction_UpdateAccountInfo *>(trans);
    }

    // 0x82CE0B10
    virtual unsigned int GetType() const
    {
        return 31;
    }

    // 0x82CE0AA0
    Transaction_UpdateAccountInfo(bool allowEAEmail, bool allowThirdPartyEmail)
        : mAllowEAEmail(allowEAEmail),
          mAllowThirdPartyEmail(allowThirdPartyEmail)
    {
    }

private:
    virtual Fesl::Transactor *GetTransactor();

    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *result);
};

/// Adds or updates entries of the recent skaters record: one key/value pair per player (mKeys and
/// mValues hold the strings mRecentPlayerRecords points at).
class Transaction_UpdateRecentSkaterUserIds : public Transaction_RecentSkatersTransactionBase
{
    typedef Ptr<Transaction_UpdateRecentSkaterUserIds> Ptr;
    typedef CastPtr<Transaction_UpdateRecentSkaterUserIds> CastPtr;
public:
    /// Whether the records are added or updated.
    enum RecentSkaterRecordEditType
    {
        RSRET_Add = 0,
        RSRET_Update = 1,
    };

    enum
    {
        KEEP_RECORD_INDEFINITELY = 0,
    };

private:
    Fesl::NameValuePair<char const *> mRecentPlayerRecords[50];
    char mKeys[50][255];
    char mValues[50][255];
    Transaction_UpdateRecentSkaterUserIds::RecentSkaterRecordEditType mEditType;
    int mNumberOfPlayers;

public:
    static Transaction_UpdateRecentSkaterUserIds *Cast(ITransaction *);

    // 0x82CE1F08
    virtual unsigned int GetType() const
    {
        return 18;
    }

    Transaction_UpdateRecentSkaterUserIds(__int64 userIds[], int numberOfPlayers, Transaction_UpdateRecentSkaterUserIds::RecentSkaterRecordEditType editType);

    Transaction_UpdateRecentSkaterUserIds::RecentSkaterRecordEditType GetEditType();

protected:
    virtual void FillTransaction(Fesl::Transaction *ft);

    virtual void GetResults(Fesl::Transaction *result);
};

} // namespace Net
} // namespace Sk8

#endif // NET_NETTRANSACTIONS_H
