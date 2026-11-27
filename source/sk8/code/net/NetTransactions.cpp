// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The online transactions: the TransactionBase plumbing (start, completion, cancel) and the play
/// history, terms of service, account e-mail settings, recent skaters record, HTTP file and
/// announcements transactions.

#include "nettransactions.h"

#include "NetUtil.h"
#include "fesl/accountservice.h"
#include "fesl/domainpartition.h"
#include "fesl/gamesummaryservice.h"
#include "fesl/httpfileservice.h"
#include "fesl/recordservice.h"
#include "fesl/transactor.h"
#include "rw/core/xml/parser.h"

#include <string.h>

/// Name of the record of the recent skaters' user ids.
static const char *RECENT_SKATER_USERID_RECORD_NAME = "recent_player_user_ids";
/// Key prefix of the record's entries ("userId-0", "userId-1", ...).
static const char *RECENT_SKATER_RECORD_KEY_PREFIX = "userId-";

namespace Sk8 {
namespace Net {

/// Timeout of every Fesl transaction, in milliseconds.
enum { kTransactionTimeout = 10000 };
/// Games of a play history request.
enum { kMaxPlayHistoryGames = 20 };
/// Size of the announcements download buffer.
enum { kAnnouncementBufferSize = 0x8000 };

// (Each function body starts on its line of the original file (#line), so the asserts and prints
// report the binary's lines.)

/**
  \brief Fills the Fesl transaction and starts it on the transaction's transactor.
  \param ft        The Fesl transaction.
  \param cb        Called when it completes.
  \param userData  Passed to cb.
  \return          The transaction's id (the id of its first Fesl transaction).
*/
// 0x82CC3278
int TransactionBase::OnStart(Fesl::Transaction *ft, void (*cb)(Fesl::Transaction *, void *), void *userData)
#line 21
{
    FillTransaction(ft);
    GetTransactor()->Nonblock(ft, cb, userData, kTransactionTimeout);

    if (mId == -1)
        mId = ft->GetId();

    mPlasmaTransactionId = ft->GetId();
    return mId;
}

/**
  \brief Keeps the error of a failed Fesl transaction, else reads its results.
  \param ftIn  The completed Fesl transaction.
*/
// 0x82CC3328
void TransactionBase::OnCompleted(Fesl::Transaction *ftIn)
#line 35
{
    if (ftIn->IsInError())
        mError = ftIn->GetErrorCode();
    else
        GetResults(ftIn);
}

/**
  \brief Cancels the running Fesl transaction.
*/
// 0x82CC33B8
void TransactionBase::Cancel()
#line 49
{
    GetTransactor()->Cancel(mPlasmaTransactionId);
}

// 0x82CC3418
Fesl::Transactor *Transaction_GetPlayHistory::GetTransactor()
#line 58
{
    return GetGameSummaryService()->GetTransactor();
}

/**
  \brief Whether the player info of every game has been read.
*/
// 0x82CC3498
bool Transaction_GetPlayHistory::IsEndOfTransactionChain()
#line 65
{
    return mCounter == mNumberOfGames && mTransState == TS_GET_PLAYER_INFO;
}

/**
  \brief Requests the local user's last games (first), then the local user's info of each game.
*/
// 0x82CC34D0
void Transaction_GetPlayHistory::FillTransaction(Fesl::Transaction *ft)
#line 73
{
    if (mTransState == TS_GET_GUIDS)
        GetGameSummaryService()->GetGameHistory(ft, kMaxPlayHistoryGames, static_cast<Fesl::GameSummaryHistoryFilter>(mFilter), Fesl::GAME_SUMMARY_HISTORY_FILTER_ANY, NULL, NULL, NULL, 0, NULL, 0, NULL, 0);
    else
        GetGameSummaryService()->GetPlayerInfo(ft, &mGameIds[mCounter], GetLocalUser()->GetUserId(), false);
}

/**
  \brief Reads the ids of the games, then the position, score and challenge key of the local user
         in each game.
*/
// 0x82CC35D0
void Transaction_GetPlayHistory::GetResults(Fesl::Transaction *result)
#line 87
{
    if (mTransState == TS_GET_GUIDS)
    {
        Fesl::GameSummaryGetGameHistoryResult myResult(result);
        int count = myResult.GetCount();
        mNumberOfGames = 0;

        if (count > 0)
        {
            Fesl::GameSummaryGameHistoryItem gameInfo;
            for (; myResult.GetNextItem(&gameInfo); ++mNumberOfGames)
                mGameIds[mNumberOfGames] = gameInfo.GetId();
#line 100
            XCORE_PRINT("Plasma", "INFO: Transaction_GetPlayHistory::gameIds received, mNumberOfGames: %d \n", mNumberOfGames);
            mTransState = TS_GET_PLAYER_INFO;
        }
        else
        {
#line 104
            XCORE_PRINT("Plasma", "INFO: Transaction_GetPlayHistory no game found. count=%d\n", count);
            mTransState = TS_GET_PLAYER_INFO;
        }
    }
    else
    {
        Fesl::GameSummaryGetPlayerInfoResult myResult(result);
        Fesl::GameSummaryPlayerInfoItem playerInfo;
        if (myResult.GetNextItem(&playerInfo))
        {
            mPlayHistory[mCounter].position = playerInfo.GetGameSummaryPlayerHeader()->GetPlayerPosition();
            mPlayHistory[mCounter].score = playerInfo.GetGameSummaryPlayerHeader()->GetPlayerScore();
            if (!playerInfo.GetAttributeByName(GetAttributeName(Attribute_ChallengeKey), mPlayHistory[mCounter].challengeKey, sizeof(mPlayHistory[mCounter].challengeKey)))
                mPlayHistory[mCounter].challengeKey[0] = '\0';
        }

        ++mCounter;
    }
}

// 0x82CC3848
Fesl::Transactor *Transaction_GetTermsOfService::GetTransactor()
#line 130
{
    return GetAccountService()->GetTransactor();
}

/**
  \brief Requests the terms of service.
*/
// 0x82CC38C8
void Transaction_GetTermsOfService::FillTransaction(Fesl::Transaction *ft)
#line 137
{
    GetAccountService()->GetTermsOfService(ft, NULL);
}

/**
  \brief Reads the terms of service into mTos.
*/
// 0x82CE1D00
void Transaction_GetTermsOfService::GetResults(Fesl::Transaction *ft)
#line 144
{
    // The whole response is a bound on the text's length.
    unsigned int length = strlen(ft->GetBuffer());
    mTos.resize(length + 1);
    ft->GetString("tos", mTos.begin(), length);
}

// 0x82CC3960
Fesl::Transactor *Transaction_UpdateAccountInfo::GetTransactor()
#line 159
{
    return GetAccountService()->GetTransactor();
}

/**
  \brief Sends the e-mail settings (nothing else of the account changes).
*/
// 0x82CC39E0
void Transaction_UpdateAccountInfo::FillTransaction(Fesl::Transaction *ft)
#line 166
{
    GetAccountService()->UpdateAccount(ft, NULL, NULL, NULL, mAllowEAEmail, mAllowThirdPartyEmail);
}

// 0x82CC3AA0
void Transaction_UpdateAccountInfo::GetResults(Fesl::Transaction *result)
#line 173
{
}

// 0x82CC3AA8
Fesl::Transactor *Transaction_GetAccountInfo::GetTransactor()
#line 178
{
    return GetAccountService()->GetTransactor();
}

/**
  \brief Requests the account.
*/
// 0x82CC3B28
void Transaction_GetAccountInfo::FillTransaction(Fesl::Transaction *ft)
#line 185
{
    GetAccountService()->GetAccount(ft);
}

/**
  \brief Reads the e-mail settings of the account.
*/
// 0x82CC3BC0
void Transaction_GetAccountInfo::GetResults(Fesl::Transaction *result)
#line 192
{
    Fesl::AccountGetAccountResult accountInfo(result);
    mAccountInfo.allowEAEmail = accountInfo.AllowEAEmail();
    mAccountInfo.allowThirdPartyEmail = accountInfo.AllowThirdPartyEmail();
}

// 0x82CC3C10
Fesl::Transactor *Transaction_RecentSkatersTransactionBase::GetTransactor()
#line 205
{
    return GetRecordService()->GetTransactor();
}

/**
  \brief Requests the local user's recent skaters record.
*/
// 0x82CC3C90
void Transaction_GetRecentSkaterUserIds::FillTransaction(Fesl::Transaction *ft)
#line 217
{
    Fesl::Owner me(GetUserManager()->GetLocalUser()->GetUserId(), Fesl::kOwnerTypeUser);
    GetRecordService()->GetRecord(ft, &me, RECENT_SKATER_USERID_RECORD_NAME);
}

/**
  \brief Reads the user ids of the record ("userId-<n>" entries from 0, up to the first missing
         or invalid one).
*/
// 0x82CC3DB0
void Transaction_GetRecentSkaterUserIds::GetResults(Fesl::Transaction *result)
#line 225
{
    for (int i = 0; i < MAX_NUM_RECENT_SKATERS; ++i)
        mRecentPlayerUserIds[i] = -1;

    Fesl::RecordGetRecordResult recordResults(result);
    int numberOfPlayers = 0;

    for (int i = 0; i < MAX_NUM_RECENT_SKATERS; ++i)
    {
        char key[MAX_KEY_SIZE] = { 0 };
        rw::core::stdc::Snprintf(key, sizeof(key), "%s%d", RECENT_SKATER_RECORD_KEY_PREFIX, i);

        char value[255] = { 0 };
        if (!recordResults.GetValueByKeyName(key, value, sizeof(value)))
            break;

#line 243
        XCORE_PRINT("Plasma", "INFO: record %d value= %s!\n", i, value);
        __int64 userId = rw::core::stdc::ConvertAToI64(value);
        if (userId < 0)
            break;

        mRecentPlayerUserIds[i] = userId;
        ++numberOfPlayers;
    }

    mNumberOfRecentPlayers = numberOfPlayers;
}

/**
  \brief Makes the record entries of the user ids ("userId-<n>" = id).
  \param userIds          The user ids.
  \param numberOfPlayers  How many (at most MAX_NUM_RECENT_SKATERS are kept).
  \param editType         Whether the record is added or updated.
*/
// 0x82CE1DC0
Transaction_UpdateRecentSkaterUserIds::Transaction_UpdateRecentSkaterUserIds(__int64 userIds[], int numberOfPlayers, Transaction_UpdateRecentSkaterUserIds::RecentSkaterRecordEditType editType)
    : mEditType(editType),
      mNumberOfPlayers(eastl::min_alt(numberOfPlayers, static_cast<int>(MAX_NUM_RECENT_SKATERS)))
#line 272
{
    for (int i = 0; i < mNumberOfPlayers; ++i)
    {
        rw::core::stdc::Snprintf(mKeys[i], MAX_KEY_SIZE, "%s%d", RECENT_SKATER_RECORD_KEY_PREFIX, i);
        rw::core::stdc::Snprintf(mValues[i], sizeof(mValues[i]), "%I64d", userIds[i]);
        mRecentPlayerRecords[i].SetName(mKeys[i]);
        mRecentPlayerRecords[i].SetValue(mValues[i]);
    }
}

/**
  \brief Adds or updates the local user's recent skaters record (kept indefinitely).
*/
// 0x82CC3F60
void Transaction_UpdateRecentSkaterUserIds::FillTransaction(Fesl::Transaction *ft)
#line 282
{
    Fesl::Owner me(GetUserManager()->GetLocalUser()->GetUserId(), Fesl::kOwnerTypeUser);

    if (mEditType == RSRET_Update)
        GetRecordService()->UpdateRecord(ft, &me, RECENT_SKATER_USERID_RECORD_NAME, mRecentPlayerRecords, mNumberOfPlayers, KEEP_RECORD_INDEFINITELY, NULL, 0);
    else
        GetRecordService()->AddRecord(ft, &me, RECENT_SKATER_USERID_RECORD_NAME, mRecentPlayerRecords, mNumberOfPlayers, KEEP_RECORD_INDEFINITELY);
}

// 0x82CC40C0
void Transaction_UpdateRecentSkaterUserIds::GetResults(Fesl::Transaction *result)
#line 297
{
    XCORE_PRINT("Plasma", "INFO: Transaction_UpdateRecentSkaterUserIds::OnCompleted successfully.\n");
}

// 0x82CC4118
Fesl::Transactor *Transaction_GetHTTPFileHeader::GetTransactor()
#line 304
{
    return GetHTTPFileService()->GetTransactor();
}

/**
  \brief Requests the file's header (its size) into mBuffer.
*/
// 0x82CE1FA8
void Transaction_GetHTTPFileHeader::FillTransaction(Fesl::Transaction *ft)
#line 311
{
    char realUrl[256];
    FixupUrl(mUrl.c_str(), realUrl, sizeof(realUrl));
    GetHTTPFileService()->GetFile(ft, realUrl, Fesl::HTTP_FILE_HEADER_ONLY, &mBuffer, sizeof(mBuffer));
}

/**
  \brief Reads the file size and the HTTP result.
*/
// 0x82CC4198
void Transaction_GetHTTPFileHeader::GetResults(Fesl::Transaction *ft)
#line 321
{
    Fesl::HTTPFileGetFileResult result(ft);
    mFileSize = result.GetFileSize();
    mHTTPResult = result.GetResultCode();
}

// 0x82CC41F8
Fesl::Transactor *Transaction_GetHTTPFile::GetTransactor()
#line 330
{
    return GetHTTPFileService()->GetTransactor();
}

/**
  \brief Requests the file into the caller's buffer.
*/
// 0x82CE2070
void Transaction_GetHTTPFile::FillTransaction(Fesl::Transaction *ft)
#line 337
{
    char realUrl[256];
    FixupUrl(mUrl.c_str(), realUrl, sizeof(realUrl));
    GetHTTPFileService()->GetFile(ft, realUrl, Fesl::HTTP_FILE_BODY, mBuffer, mFileSize);
}

/**
  \brief Reads the file (its content and size) and the HTTP result.
*/
// 0x82CC4278
void Transaction_GetHTTPFile::GetResults(Fesl::Transaction *ft)
#line 347
{
    Fesl::HTTPFileGetFileResult result(ft);
    mBuffer = result.GetFileContent();
    mFileSize = result.GetFileSize();
    mHTTPResult = result.GetResultCode();
}

/**
  \brief Makes the transaction with its download buffer (online heap).
*/
// 0x82CE64A0
Transaction_GetAnnouncements::Transaction_GetAnnouncements()
#line 357
{
    mBufferSize = kAnnouncementBufferSize;
    mBuffer = static_cast<char *>(OnlineAlloc(kAnnouncementBufferSize, "AnnoucementBuffer"));
}

/**
  \brief Frees the buffer and the announcements.
*/
// 0x82CF5970
Transaction_GetAnnouncements::~Transaction_GetAnnouncements()
#line 365
{
    OnlineFree(mBuffer);
    mBuffer = NULL;
    eastl::for_each(mAnnouncements.begin(), mAnnouncements.end(), xcore::DeleteItem());
}

// 0x82CC42E0
Fesl::Transactor *Transaction_GetAnnouncements::GetTransactor()
#line 375
{
    return GetHTTPFileService()->GetTransactor();
}

/**
  \brief Requests the announcements file of the domain partition and the locale.
*/
// 0x82CE2168
void Transaction_GetAnnouncements::FillTransaction(Fesl::Transaction *ft)
#line 382
{
    char url[256];
    char fixedUpUrl[256];
    _snprintf(url, sizeof(url), "http://downloads.skate.online.ea.com/Config/%s/%s/Announcements.xml", Fesl::HubSingle::Instance()->GetDefaultDomainPartition()->GetDomain(), Fesl::HubSingle::ConnInstance()->GetLocale());
    FixupUrl(url, fixedUpUrl, sizeof(fixedUpUrl));
    GetHTTPFileService()->GetFile(ft, fixedUpUrl, Fesl::HTTP_FILE_BODY, mBuffer, mBufferSize);
}

/**
  \brief Parses the downloaded announcements (StartElement, Characters).
*/
// 0x82CC4360
void Transaction_GetAnnouncements::GetResults(Fesl::Transaction *ft)
#line 394
{
    Fesl::HTTPFileGetFileResult result(ft);
    if (result.GetResultCode() == 200)
    {
        rw::core::xml::Parser parser(this);
        if (!parser.Parse(mBuffer))
#line 401
            XCORE_SPAM("Failed to parse annoucments!\n");
    }
}

/**
  \brief Keeps the element name; an "announcement" element starts a new announcement.
*/
// 0x82CF7B20
void Transaction_GetAnnouncements::StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
#line 409
{
    mElement = eastl::basic_string<char, xcore::eastl_allocator<32,0> >(name, namelen);
    if (xcore::stricmp("announcement", mElement.c_str()) == 0)
        mAnnouncements.push_back(new ("Annoucement") Announcement);
}

/**
  \brief Stores the text of a date, short or text element in the current announcement.
*/
// 0x82CECE28
void Transaction_GetAnnouncements::Characters(const char *characters, unsigned int charLen)
#line 421
{
    if (xcore::stricmp(mElement.c_str(), "date") == 0)
    {
        XCORE_ASSERT(!mAnnouncements.empty());
        mAnnouncements.back()->date = eastl::basic_string<char, xcore::eastl_allocator<32,0> >(characters, charLen);
    }
    else if (xcore::stricmp(mElement.c_str(), "short") == 0)
    {
        XCORE_ASSERT(!mAnnouncements.empty());
        mAnnouncements.back()->shortText = eastl::basic_string<char, xcore::eastl_allocator<32,0> >(characters, charLen);
    }
    else if (xcore::stricmp(mElement.c_str(), "text") == 0)
    {
        XCORE_ASSERT(!mAnnouncements.empty());
        mAnnouncements.back()->longText = eastl::basic_string<char, xcore::eastl_allocator<32,0> >(characters, charLen);
    }
}

} // namespace Net
} // namespace Sk8
