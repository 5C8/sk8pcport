// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The online tests of the debug front end (IOnlineTest): file upload and download, Adidas offers,
/// stats, game browsing, friends, play history, account info, achievements, progression,
/// telemetry, announcements, challenge data checks and exports; RegisterTests lists them.

#include "nettest.h"

#include "net.h"
#include "netachievements.h"
#include "NetBlobs.h"
#include "netmessages.h"
#include "netprogression.h"
#include "netranking.h"
#include "NetUtil.h"
#include "fe/systemhud.hpp"
#include "fesl/communicator/commlist.h"
#include "fesl/communicator/communicator.h"
#include "fesl/communicator/commuser.h"
#include "generated/attribsys/classes/challenges.h"
#include "main/flow/flowmessages.h"
#include "main/modules/gamemodule.h"
#include "rw/core/filesys/directory.h"
#include "EASTL/string.h"
#include "scaffold/attrib/attribsysutils.h"
#include "scaffold/util/fixfilepath.h"
#include "xcore/impl/fileloader.h"

#include <stdio.h>
#include <string.h>
#include <xtl.h>

namespace Sk8 {
namespace Net {

typedef SingletonHolder<Network, DynamicMemorySingletonTypeTraits<Network> > TheNetwork;

/// User ids of three test accounts the stats and progression tests ask for.
enum { kTestUserId1 = 20539115, kTestUserId2 = 20531338, kTestUserId3 = 20758686 };

// kProgressionLevelIds is defined in NetProgression.cpp (its .data sits between kProgressionIds and kProgressionStats).

} // namespace Net

/// HTTP status of a successful download.
enum { kHttpResultOK = 200 };

// The test classes are this file's own and define their members in the class: the linker map flags
// every member as inline (f i, a net_lib COMDAT), they address their literals one by one (pooled),
// and the PDB puts their lines in NetTest.cpp. Each body starts on its line of the original file
// (#line), so the asserts and prints report the binary's lines.

/// Test upload source: uploads a file through the filesystem handle mHandle (open, read, close) with its thumbnail
/// and content type.
class TestUploadable : public Net::IUploadable
{
    rw::core::filesys::Handle *mHandle;
    unsigned int mFileSize;

public:
    // 0x82CD9D78
    TestUploadable()
#line 28
        : mHandle(NULL), mFileSize(0)
    {
    }

    // 0x82CD9DD0
    virtual int GetContentSlot() const
#line 33
    {
        return 0;
    }

    // 0x82CD9DE0
    virtual Net::ContentType GetContentType() const
#line 38
    {
        return Net::CT_Video;
    }

    // 0x82CD9DF0
    virtual unsigned int GetContentSize() const
#line 43
    {
        return mFileSize;
    }

    // 0x82CD9E00
    virtual const char *GetContentExtension() const
#line 48
    {
        return "avi";
    }

    /**
      \brief Loads the thumbnail of the test upload, data/upload/test.jpg.
      \param data       Receives the loaded file.
      \param dataSize   Receives its size.
      \param allocator  Allocator of the file data.
      \return           Whether the file was loaded.
    */
    // 0x82CDA0A8
    virtual bool GetThumbnailData(void **data, unsigned int *dataSize, xcore::Allocator &allocator)
#line 53
    {
        char filename[256];
        rw::core::stdc::Snprintf(filename, sizeof(filename), "%supload\\test.jpg", "data\\");
        *data = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().SyncLoad(filename, dataSize, 0, 16, &allocator);
        return *data != NULL;
    }

    /**
      \brief Opens the test upload, data/upload/test.avi, and reads its size.
      \return Whether the file was opened.
    */
    // 0x82CD9E10
    virtual bool Open()
#line 62
    {
        char filename[256];
        rw::core::stdc::Snprintf(filename, sizeof(filename), "%supload\\test.avi", "data\\");

        rw::core::filesys::AsyncOp asyncop;
        asyncop.Open(filename, rw::core::filesys::AsyncOp::FOPEN_READONLY, NULL, NULL, 0);
        mHandle = asyncop.GetResultHandle();
        if (mHandle == NULL)
            return false;

        mFileSize = static_cast<unsigned int>(rw::core::filesys::GetSize(mHandle));
        return true;
    }

    /**
      \brief Reads a part of the test upload (waits for the read).
      \param offset  Offset in the file.
      \param size    Bytes to read.
      \param dest    Receives the bytes.
      \return        Whether all the bytes were read.
    */
    // 0x82CD9EF8
    virtual bool Read(unsigned int offset, unsigned int size, void *dest)
#line 82
    {
        XCORE_ASSERT(mHandle != NULL);

        rw::core::filesys::AsyncOp asyncop;
        asyncop.Read(mHandle, dest, offset, size, NULL, NULL, 0);
        asyncop.Wait();
        return asyncop.GetStatus() == rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE
            && static_cast<unsigned int>(asyncop.GetResultSize()) == size;
    }

    /**
      \brief Closes the test upload (waits for the close).
    */
    // 0x82CD9FF8
    virtual void Close(Net::UploadResult resultCode)
#line 92
    {
        if (mHandle != NULL)
        {
            rw::core::filesys::AsyncOp asyncop;
            asyncop.Close(mHandle, NULL, NULL, 0);
            asyncop.Wait();
            mHandle = NULL;
        }
    }

    // 0x82CDA090
    virtual void UploadComplete(__int64 blobId)
#line 103
    {
    }

    // 0x82CDA098
    virtual void UploadStateChanged(Net::UploadState us, int param)
#line 108
    {
    }
};

/// Test download target: makes a buffer, reports the progress and writes the file data/upload/download.jpg when the
/// http result is 200.
class TestDownloadable : public Net::IDownloadable
{
    void *mBuffer;
    unsigned int mSize;

public:
    // 0x82CDA1D0
    TestDownloadable()
#line 122
        : mBuffer(NULL), mSize(0) { }

    // 0x82CDA3A0
    virtual ~TestDownloadable()
#line 123
    { Net::OnlineFree(mBuffer); }

    /// Allocates the download buffer.
    // 0x82CDA228
    virtual void *CreateBuffer(unsigned int size)
#line 126
    {
        mSize = size;
        mBuffer = Net::OnlineAlloc(size, "TestDownload");
        return mBuffer;
    }

    // 0x82CDA278
    virtual void DownloadProgress(int percentComplete)
#line 133
    {
        XCORE_SPAM("TestDownloadable: %d percent complete\n", percentComplete);
    }

    /**
      \brief Writes a completed download to data/upload/download.jpg.
      \param httpResult  HTTP status of the download.
      \param data        The downloaded data.
      \param size        Its size.
    */
    // 0x82CDA2D8
    virtual void DownloadComplete(int httpResult, void *data, unsigned int size)
#line 138
    {
        XCORE_SPAM("Test Download - download complete [%d]!\n", httpResult);
        if (httpResult == kHttpResultOK)
        {
            char szFileName[256];
            FixFopenPath("data\\upload\\download.jpg", szFileName);
            FILE *file = fopen(szFileName, "wb");
            if (file != NULL)
            {
                fwrite(data, size, 1, file);
                fclose(file);
            }
        }
    }
};

namespace Net {

/// Online tests (IOnlineTest): each has a name (GetName), starts its request through the event listener (Execute)
/// and handles the answers (OnEvent) while it is active (IsActive).
/// Online test: file upload.
class Test_FileUpload : public IOnlineTest
{
public:
    // 0x82CD1960
    virtual const char *GetName()
#line 166
    {
        return "File Upload";
    }

    // 0x82CD1970
    virtual bool IsActive()
#line 171
    {
        return SK8App->GetFlowMan().IsActive(Flow::STATE_OnlineUpload);
    }

    // 0x82CD19B0
    virtual void OnEvent(const OutputEvent &event)
#line 177
    {
    }

    /// Starts the upload flow with a TestUploadable.
    // 0x82CF0928
    virtual void Execute(IEventListener *listener)
#line 182
    {
        Flow::Manager &flowMan = SK8App->GetFlowMan();
        Flow::StateMessage_UploadFile *msg = new (kMemCategory_System, "FlowMessage", 1) Flow::StateMessage_UploadFile;
        msg->mUploadable = new ("TestFileUpload") TestUploadable;
        flowMan.SendMessage(msg);
    }
};

/// Online test: file download.
class Test_FileDownload : public IOnlineTest
{
public:
    // 0x82CD1A10
    virtual const char *GetName()
#line 197
    {
        return "File Download";
    }

    // 0x82CD1A20
    virtual bool IsActive()
#line 202
    {
        return SK8App->GetFlowMan().IsActive(Flow::STATE_OnlineDownload);
    }

    // 0x82CD1A60
    virtual void OnEvent(const OutputEvent &event)
#line 208
    {
    }

    /// Starts the download flow of video slot 0 with a TestDownloadable.
    // 0x82CF0B68
    virtual void Execute(IEventListener *listener)
#line 213
    {
        Flow::Manager &flowMan = SK8App->GetFlowMan();
        Flow::StateMessage_DownloadContent *msg = new (kMemCategory_System, "FlowMessage", 1) Flow::StateMessage_DownloadContent;
        msg->mContentSlot = 0;
        msg->mContentType = CT_Video;
        msg->mDownloadable = new ("TestFileDownload") TestDownloadable;
        flowMan.SendMessage(msg);
    }
};

/// Online test: adidas offer.
class Test_AdidasOffer : public IOnlineTest
{
    int mSlot;

public:
    // 0x82CDA480
    Test_AdidasOffer(int slot)
#line 229
        : mSlot(slot)
    {
    }

    // 0x82CDA4D0
    virtual const char *GetName()
#line 232
    {
        if (mSlot == 0)
            return "Adidas Offer 1";
        else
            return "Adidas Offer 2";
    }

    // 0x82CDA500
    virtual bool IsActive()
#line 237
    {
        return SK8App->GetFlowMan().IsActive(Flow::STATE_OnlineAdidas);
    }

    // 0x82CDA540
    virtual void OnEvent(const OutputEvent &event)
#line 243
    {
    }

    /// Starts the Adidas offer flow of the test's slot.
    // 0x82CF0DA8
    virtual void Execute(IEventListener *listener)
#line 248
    {
        Flow::Manager &flowMan = SK8App->GetFlowMan();
        flowMan.SendMessage(new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_AdidasOffer(mSlot));
    }
};

/// Online test: adidas clear.
class Test_AdidasClear : public IOnlineTest
{
    int mSlot;

public:
    // 0x82CD0698
    Test_AdidasClear(int slot)
#line 262
        : mSlot(slot)
    {
    }

    // 0x82CD06E8
    virtual const char *GetName()
#line 265
    {
        if (mSlot == 0)
            return "Clear Adidas Offer 1";
        else
            return "Clear Adidas Offer 2";
    }

    // 0x82CD0718
    virtual bool IsActive()
#line 270
    {
        return SK8App->GetFlowMan().IsActive(Flow::STATE_OnlineAdidas);
    }

    // 0x82CD0758
    virtual void OnEvent(const OutputEvent &event)
#line 276
    {
    }

    /// Deletes the used Adidas key blob of the test's slot.
    // 0x82CFCFD8
    virtual void Execute(IEventListener *listener)
#line 281
    {
        TheNetwork::Get().StartTransaction(new ("Transaction") Transaction_DeleteContentBlob(CT_AdidasKeyUsed, mSlot), NULL);
    }
};

/// Online test: get stats.
class Test_GetStats : public IOnlineTest
{
public:
    /// Which stats request Test_GetStats sends.
    enum StatsTestCase
    {
        STC_GetUserProfile = 0,
        STC_GetUserRankingSummary = 1,
        STC_GetOverallStatsForUsers = 2,
        STC_GetOverallStatsForTOPNUsers = 3,
        STC_GetSkillOverallStatsForUsers = 4,
        STC_GetSkillOverallStatsForTopNUsers = 5,
        STC_GetChallengeStatsForUsers = 6,
        STC_GetChallengeStatsForTopNUsers = 7,
        STC_Count = 8,
    };

private:
    bool mIsActive;
    Test_GetStats::StatsTestCase mCurrentTestCase;

    /// Moves on to the next stats request (after the last one, back to the first).
    // 0x82CD07C0
    void OnTransactionCompleted()
#line 308
    {
        mIsActive = false;
        mCurrentTestCase = static_cast<StatsTestCase>(mCurrentTestCase + 1);
        if (mCurrentTestCase >= STC_Count)
            mCurrentTestCase = STC_GetUserProfile;
    }

public:
    // 0x82CD0768
    Test_GetStats()
#line 318
        : mIsActive(false), mCurrentTestCase(STC_GetUserProfile) { }

    // 0x82CD07F0
    virtual const char *GetName()
#line 321
    {
        return "Get Stats";
    }

    // 0x82CD0800
    virtual bool IsActive()
#line 326
    {
        return mIsActive;
    }

    /**
      \brief Prints the results of the stats request when it completes and moves on to the next one.
    */
    // 0x82CDA620
    virtual void OnEvent(const OutputEvent &event)
#line 331
    {
        if (event.mType == OE_OnTransactionCompleted)
        {
            Ptr<ITransaction> ptr = static_cast<const OutputEvent_OnTransactionComplete &>(event).mTransaction;
            switch (ptr->GetType())
            {
                case TT_GetUserProfile:
                {
#line 341
                    XCORE_PRINT("Plasma", "INFO: user profile received\n");
                    CastPtr<Transaction_GetUserProfile> userData(ptr);
                    userData->PrintResults();
                    OnTransactionCompleted();
                    break;
                }
                case TT_GetUserRankingSummary:
                {
#line 349
                    XCORE_PRINT("Plasma", "INFO: user ranking summary received\n");
                    CastPtr<Transaction_GetUserRankingSummary> userData(ptr);
                    userData->PrintResults();
                    OnTransactionCompleted();
                    break;
                }
                case TT_GetOverallStatsForUsers:
                {
#line 357
                    XCORE_PRINT("Plasma", "INFO: user overall stats received\n");
                    CastPtr<Transaction_GetOverallStatsForUsers> userData(ptr);
                    userData->PrintResults();
                    OnTransactionCompleted();
                    break;
                }
                case TT_GetOverallStatsForTopNUsers:
                {
#line 365
                    XCORE_PRINT("Plasma", "INFO: user overall topn user stats received\n");
                    CastPtr<Transaction_GetOverallStatsForTopNUsers> userData(ptr);
                    userData->PrintResults();
                    OnTransactionCompleted();
                    break;
                }
                case TT_GetSkillOverallStatsForUsers:
                {
#line 373
                    XCORE_PRINT("Plasma", "INFO: user skill overall stats received\n");
                    CastPtr<Transaction_GetSkillOverallStatsForUsers> userData(ptr);
                    userData->PrintResults();
                    OnTransactionCompleted();
                    break;
                }
                case TT_GetSkillOverallStatsForTopNUsers:
                {
#line 381
                    XCORE_PRINT("Plasma", "INFO: user skill overall topn user stats received\n");
                    CastPtr<Transaction_GetSkillOverallStatsForTopNUsers> userData(ptr);
                    userData->PrintResults();
                    OnTransactionCompleted();
                    break;
                }
                case TT_GetChallengeStatsForUsers:
                {
#line 389
                    XCORE_PRINT("Plasma", "INFO: user skill single event user stats received\n");
                    CastPtr<Transaction_GetChallengeStatsForUsers> userData(ptr);
                    userData->PrintResults();
                    OnTransactionCompleted();
                    break;
                }
                case TT_GetChallengeStatsForTopNUsers:
                {
#line 397
                    XCORE_PRINT("Plasma", "INFO: user skill single event topn user stats received\n");
                    CastPtr<Transaction_GetChallengeStatsForTopNUsers> userData(ptr);
                    userData->PrintResults();
                    OnTransactionCompleted();
                    break;
                }
                default:
                    break;
            }
        }
    }

    /**
      \brief Sends the current stats request (one per run, see StatsTestCase) unless one is running.
      \param listener  Receives the transaction's events.
    */
    // 0x82CFD200
    virtual void Execute(IEventListener *listener)
#line 413
    {
        __int64 userIds[MAX_STATS_NUM_USERS];
        userIds[0] = GetLocalPeerID();
        userIds[1] = kTestUserId1;
        userIds[2] = kTestUserId2;

        if (!mIsActive)
        {
            switch (mCurrentTestCase)
            {
                case STC_GetUserProfile:
                {
#line 429
                    XCORE_PRINT("Plasma", "INFO: STC_GetUserProfile: %i\n", GetLocalPeerID());
                    Ptr<ITransaction> myTransaction0(new ("Transaction_GetUserProfile") Transaction_GetUserProfile(GetLocalPeerID()));
                    TheNetwork::Get().StartTransaction(myTransaction0, listener);
                    break;
                }
                case STC_GetUserRankingSummary:
                {
#line 436
                    XCORE_PRINT("Plasma", "INFO: STC_GetUserRankingSummary: %i\n", GetLocalPeerID());
                    Ptr<ITransaction> myTransaction1(new ("Transaction_GetUserRankingSummary") Transaction_GetUserRankingSummary(GetLocalPeerID()));
                    TheNetwork::Get().StartTransaction(myTransaction1, listener);
                    break;
                }
                case STC_GetOverallStatsForUsers:
                {
#line 443
                    XCORE_PRINT("Plasma", "INFO: STC_GetOverallStatsForUsers: %i\n", GetLocalPeerID());
                    Ptr<ITransaction> myTransaction2(new ("Transaction_GetOverallStatsForUsers") Transaction_GetOverallStatsForUsers(userIds, 3, false));
                    TheNetwork::Get().StartTransaction(myTransaction2, listener);
                    break;
                }
                case STC_GetOverallStatsForTOPNUsers:
                {
#line 450
                    XCORE_PRINT("Plasma", "INFO: STC_GetOverallStatsForTOPNUsers \n");
                    Ptr<ITransaction> myTransaction3(new ("Transaction_GetOverallStatsForTOPNUsers") Transaction_GetOverallStatsForTopNUsers(1, 50));
                    TheNetwork::Get().StartTransaction(myTransaction3, listener);
                    break;
                }
                case STC_GetSkillOverallStatsForUsers:
                {
#line 458
                    XCORE_PRINT("Plasma", "INFO: STC_GetSkillOverallStatsForUsers \n");
                    Ptr<ITransaction> myTransaction4(new ("Transaction_GetSkillOverallStatsForUsers") Transaction_GetSkillOverallStatsForUsers(userIds, 3, Skill_Trick, false));
                    TheNetwork::Get().StartTransaction(myTransaction4, listener);
                    break;
                }
                case STC_GetSkillOverallStatsForTopNUsers:
                {
#line 465
                    XCORE_PRINT("Plasma", "INFO: STC_GetSkillOverallStatsForTopNUsers \n");
                    Ptr<ITransaction> myTransaction5(new ("Transaction_GetSkillOverallStatsForTopNUsers") Transaction_GetSkillOverallStatsForTopNUsers(1, 50, Skill_Race));
                    TheNetwork::Get().StartTransaction(myTransaction5, listener);
                    break;
                }
                case STC_GetChallengeStatsForUsers:
                {
#line 472
                    XCORE_PRINT("Plasma", "INFO: STC_GetChallengeStatsForUsers \n");
                    Ptr<ITransaction> myTransaction6(new ("Transaction_GetChallengeStatsForUsers") Transaction_GetChallengeStatsForUsers(Challenge_DeathRace, userIds, 3, true));
                    TheNetwork::Get().StartTransaction(myTransaction6, listener);
                    break;
                }
                case STC_GetChallengeStatsForTopNUsers:
                {
#line 479
                    XCORE_PRINT("Plasma", "INFO: STC_GetChallengeStatsForTopNUsers \n");
                    Ptr<ITransaction> myTransaction7(new ("Transaction_GetChallengeStatsForTopNUsers") Transaction_GetChallengeStatsForTopNUsers(1, 50, Challenge_DeathRace));
                    TheNetwork::Get().StartTransaction(myTransaction7, listener);
                    break;
                }
                default:
                    break;
            }
            mIsActive = true;
        }
    }
};

/// Online test: watch friends game.
class Test_WatchFriendsGame : public IOnlineTest
{
public:
    // 0x82CD0818
    Test_WatchFriendsGame()
#line 503
    { }

    // 0x82CD0868
    virtual const char *GetName()
#line 505
    { return "Watch friend's game"; }

    // 0x82CD0878
    virtual bool IsActive()
#line 506
    { return false; }

    // 0x82CD0888
    virtual void OnEvent(const OutputEvent &event)
#line 507
    { }

    /**
      \brief Joins, as an observer, the game of the first friend that can be joined.
    */
    // 0x82CF0F38
    virtual void Execute(IEventListener *listener)
#line 509
    {
        const int friendCount = GetCommunicator()->GetFriendList()->GetCount();
        if (friendCount > 0)
        {
            bool isFound = false;
            for (int friendIndex = 0; friendIndex < friendCount; ++friendIndex)
            {
                Fesl::CommFriend *commFriend = GetCommunicator()->GetFriendList()->GetByIndex(friendIndex);
                if (commFriend != NULL && commFriend->IsJoinable())
                {
                    Flow::StateMessage_JoinGameByUserId *msg = new (kMemCategory_System, "FlowMessage", 1) Flow::StateMessage_JoinGameByUserId(commFriend->GetUserId(), false);
                    Flow::Manager &flowMan = SK8App->GetFlowMan();
                    flowMan.SendMessage(msg);
                    isFound = true;
                    break;
                }
            }

            if (!isFound)
            {
#line 530
                XCORE_PRINT("Plasma", "ERROR: the friend is not in a game!\n");
            }
        }
        else
        {
#line 535
            XCORE_PRINT("Plasma", "ERROR: no friend found!\n");
        }
    }
};

/// Online test: watch game top ranked.
class Test_WatchGameTopRanked : public IOnlineTest
{
public:
    // 0x82CD0898
    Test_WatchGameTopRanked()
#line 546
    { }

    // 0x82CD08E8
    virtual const char *GetName()
#line 548
    { return "Watch Top Ranked Game"; }

    // 0x82CD08F8
    virtual bool IsActive()
#line 549
    { return false; }

    // 0x82CD0908
    virtual void OnEvent(const OutputEvent &event)
#line 550
    { }

    /// Finds and watches the top ranked game.
    // 0x82CF1288
    virtual void Execute(IEventListener *listener)
#line 552
    {
        Flow::StateMessage *msg = new (kMemCategory_System, "FlowMessage", 1) Flow::StateMessage_FindAndWatchGame(SMF_TOPRANK);
        Flow::Manager &flowMan = SK8App->GetFlowMan();
        flowMan.SendMessage(msg);
    }
};

/// Online test: watch game most popular.
class Test_WatchGameMostPopular : public IOnlineTest
{
public:
    // 0x82CD0918
    Test_WatchGameMostPopular()
#line 566
    { }

    // 0x82CD0968
    virtual const char *GetName()
#line 568
    { return "Watch Most Popular Game"; }

    // 0x82CD0978
    virtual bool IsActive()
#line 569
    { return false; }

    // 0x82CD0988
    virtual void OnEvent(const OutputEvent &event)
#line 570
    { }

    /// Finds and watches the most popular game.
    // 0x82CF1400
    virtual void Execute(IEventListener *listener)
#line 572
    {
        Flow::StateMessage *msg = new (kMemCategory_System, "FlowMessage", 1) Flow::StateMessage_FindAndWatchGame(SMF_MOST_POPULAR);
        Flow::Manager &flowMan = SK8App->GetFlowMan();
        flowMan.SendMessage(msg);
    }
};

/// Online test: watch game ranked.
class Test_WatchGameRanked : public IOnlineTest
{
public:
    // 0x82CD0998
    Test_WatchGameRanked()
#line 585
    { }

    // 0x82CD09E8
    virtual const char *GetName()
#line 587
    { return "Watch Any Ranked Game"; }

    // 0x82CD09F8
    virtual bool IsActive()
#line 588
    { return false; }

    // 0x82CD0A08
    virtual void OnEvent(const OutputEvent &event)
#line 589
    { }

    /// Finds and watches a ranked game.
    // 0x82CF1578
    virtual void Execute(IEventListener *listener)
#line 591
    {
        Flow::StateMessage *msg = new (kMemCategory_System, "FlowMessage", 1) Flow::StateMessage_FindAndWatchGame(SMF_RANKED);
        Flow::Manager &flowMan = SK8App->GetFlowMan();
        flowMan.SendMessage(msg);
    }
};

/// Online test: watch game unranked.
class Test_WatchGameUnranked : public IOnlineTest
{
public:
    // 0x82CD0A18
    Test_WatchGameUnranked()
#line 604
    { }

    // 0x82CD0A68
    virtual const char *GetName()
#line 606
    { return "Watch Any Unranked Game"; }

    // 0x82CD0A78
    virtual bool IsActive()
#line 607
    { return false; }

    // 0x82CD0A88
    virtual void OnEvent(const OutputEvent &event)
#line 608
    { }

    /// Finds and watches an unranked game.
    // 0x82CF16F0
    virtual void Execute(IEventListener *listener)
#line 610
    {
        Flow::StateMessage *msg = new (kMemCategory_System, "FlowMessage", 1) Flow::StateMessage_FindAndWatchGame(SMF_UNRANKED);
        Flow::Manager &flowMan = SK8App->GetFlowMan();
        flowMan.SendMessage(msg);
    }
};

/// Online test: watch game free skate.
class Test_WatchGameFreeSkate : public IOnlineTest
{
public:
    // 0x82CD0A98
    Test_WatchGameFreeSkate()
#line 623
    { }

    // 0x82CD0AE8
    virtual const char *GetName()
#line 625
    { return "Watch Any FreeSkate Game"; }

    // 0x82CD0AF8
    virtual bool IsActive()
#line 626
    { return false; }

    // 0x82CD0B08
    virtual void OnEvent(const OutputEvent &event)
#line 627
    { }

    /// Finds and watches a free skate game.
    // 0x82CF1868
    virtual void Execute(IEventListener *listener)
#line 629
    {
        Flow::StateMessage *msg = new (kMemCategory_System, "FlowMessage", 1) Flow::StateMessage_FindAndWatchGame(SMF_FREESKATE);
        Flow::Manager &flowMan = SK8App->GetFlowMan();
        flowMan.SendMessage(msg);
    }
};

/// Online test: get friends list.
class Test_GetFriendsList : public IOnlineTest
{
    bool mIsActive;

public:
    // 0x82CD0B18
    Test_GetFriendsList()
#line 643
        : mIsActive(false) { }

    // 0x82CD0B68
    virtual const char *GetName()
#line 645
    { return "Get FriendsList"; }

    // 0x82CD0B78
    virtual bool IsActive()
#line 646
    { return mIsActive; }

    /**
      \brief Prints the friend list when it arrives (or the error).
    */
    // 0x82CD0B88
    virtual void OnEvent(const OutputEvent &event)
#line 648
    {
        switch (event.mType)
        {
            case OE_FriendList:
            {
                const eastl::vector<NetUserData, eastl::allocator> &friendList = static_cast<const OutputEvent_FriendList &>(event).mFriendList;
                const int friendCount = friendList.size();
#line 655
                XCORE_PRINT("Plasma", "INFO: GetFriendList output event: count=%d\n", friendCount);
                for (int friendIndex = 0; friendIndex < friendCount; ++friendIndex)
                {
                    const NetUserData &friendData = friendList[friendIndex];
#line 660
                    XCORE_PRINT("Plasma", "INFO: friend index: %d, name: %s, isOnline:%d, isPlayingSkate:%d, presence:%s, inGamestatus:%d \n", friendData.index, friendData.name, friendData.isOnline, friendData.isPlayingSkate, friendData.richPresence, friendData.userInGameStatus);
                }
                mIsActive = false;
                break;
            }
            case OE_Error:
#line 668
                XCORE_PRINT("Plasma", "ERROR: GetFriendList error\n");
                mIsActive = false;
                break;
            default:
#line 674
                XCORE_PRINT("Plasma", "ERROR: GetFriendList detect event not interested\n");
                break;
        }
    }

    /// Asks for the friend list.
    // 0x82D04708
    virtual void Execute(IEventListener *listener)
#line 680
    {
#line 682
        XCORE_PRINT("Plasma", "INFO: POST GetFriendsList\n");
        mIsActive = true;
        TheNetwork::Get().PostEvent(InputEvent_GetFriendList());
    }
};

/// Online test: play history.
class Test_PlayHistory : public IOnlineTest
{
    bool mIsActive;

public:
    // 0x82CD0D60
    Test_PlayHistory()
#line 698
        : mIsActive(false)
    {
    }

    // 0x82CD0DB0
    virtual const char *GetName()
#line 701
    {
        return "Play History";
    }

    // 0x82CD0DC0
    virtual bool IsActive()
#line 706
    {
        return mIsActive;
    }

    /**
      \brief Prints the challenge key, position and score of each game of the play history when it
             arrives.
    */
    // 0x82CDAFF0
    virtual void OnEvent(const OutputEvent &event)
#line 711
    {
        if (event.mType == OE_OnTransactionCompleted)
        {
            Ptr<ITransaction> ptr = static_cast<const OutputEvent_OnTransactionComplete &>(event).mTransaction;
            if (ptr->GetType() == TT_GetPlayHistory)
            {
                CastPtr<Transaction_GetPlayHistory> userData(ptr);
                const int numberOfGames = userData->GetNumberOfGames();
#line 723
                XCORE_PRINT("Plasma", "INFO: play history  received, counter:%d\n", numberOfGames);

                Transaction_GetPlayHistory::PlayHistoryGame gameInfo;
                for (int gameIndex = 0; gameIndex < numberOfGames; ++gameIndex)
                {
                    gameInfo = userData->GetHistoryGameByIndex(gameIndex);
#line 728
                    XCORE_PRINT("Plasma", "INFO: playHistory gameInfo. challengeKey:%s\n", gameInfo.challengeKey);
                    XCORE_PRINT("Plasma", "INFO: playHistory gameInfo. position:%d\n", gameInfo.position);
                    XCORE_PRINT("Plasma", "INFO: playHistory gameInfo. score:%d\n", gameInfo.score);
                }
                mIsActive = false;
            }
        }
    }

    /// Asks for the local user's play history (any game).
    // 0x82CFD900
    virtual void Execute(IEventListener *listener)
#line 744
    {
        mIsActive = true;
#line 747
        XCORE_PRINT("Plasma", "INFO: Test_PlayHistory: \n");
        Ptr<ITransaction> myTransaction(new ("Transaction_GetPlayHistory") Transaction_GetPlayHistory(Transaction_GetPlayHistory::PHF_Any));
        TheNetwork::Get().StartTransaction(myTransaction, listener);
    }
};

/// Online test: update account info.
class Test_UpdateAccountInfo : public IOnlineTest
{
    bool mIsActive;
    bool mAllowEmails;

public:
    // 0x82CD0DD8
    Test_UpdateAccountInfo()
#line 762
        : mIsActive(false), mAllowEmails(true)
    {
    }

    // 0x82CD0EA0
    virtual const char *GetName()
#line 765
    {
        return "Update Account Info";
    }

    // 0x82CD0EB0
    virtual bool IsActive()
#line 770
    {
        return mIsActive;
    }

    // 0x82CDB348
    virtual void OnEvent(const OutputEvent &event)
#line 775
    {
        if (event.mType == OE_OnTransactionCompleted)
        {
            Ptr<ITransaction> ptr = static_cast<const OutputEvent_OnTransactionComplete &>(event).mTransaction;
            if (ptr->GetType() == TT_UpdateAccountInfo)
            {
                CastPtr<Transaction_UpdateAccountInfo> userData(ptr);
#line 786
                XCORE_PRINT("Plasma", "INFO: account info updated\n");
                mIsActive = false;
            }
        }
    }

    /// Toggles the e-mail preferences (EA and third party together) and sends them.
    // 0x82CFDAC0
    virtual void Execute(IEventListener *listener)
#line 801
    {
        mIsActive = true;
#line 804
        XCORE_PRINT("Plasma", "INFO: Test_UpdateAccountInfo: \n");
        mAllowEmails = !mAllowEmails;
        Ptr<ITransaction> myTransaction(new ("Transaction_UpdateAccountInfo") Transaction_UpdateAccountInfo(mAllowEmails, mAllowEmails));
        TheNetwork::Get().StartTransaction(myTransaction, listener);
    }
};

/// Online test: get account info.
class Test_GetAccountInfo : public IOnlineTest
{
    bool mIsActive;

public:
    // 0x82CD0FE8
    Test_GetAccountInfo()
#line 821
        : mIsActive(false)
    {
    }

    // 0x82CD10B8
    virtual const char *GetName()
#line 824
    {
        return "Get Account Info";
    }

    // 0x82CD10C8
    virtual bool IsActive()
#line 829
    {
        return mIsActive;
    }

    // 0x82CDB538
    virtual void OnEvent(const OutputEvent &event)
#line 834
    {
        if (event.mType == OE_OnTransactionCompleted)
        {
            Ptr<ITransaction> ptr = static_cast<const OutputEvent_OnTransactionComplete &>(event).mTransaction;
            if (ptr->GetType() == TT_GetAccountInfo)
            {
                CastPtr<Transaction_GetAccountInfo> userData(ptr);
#line 845
                XCORE_PRINT("Plasma", "INFO: account info received\n");
                XCORE_PRINT("Plasma", "allowEAEmail:%d, allowThirdyPartyEmail:%d \n", userData->mAccountInfo.allowEAEmail, userData->mAccountInfo.allowThirdPartyEmail);
                mIsActive = false;
            }
        }
    }

    /// Asks for the account's e-mail preferences.
    // 0x82CFDCF0
    virtual void Execute(IEventListener *listener)
#line 861
    {
        mIsActive = true;
#line 864
        XCORE_PRINT("Plasma", "INFO: Test_GetAccountInfo: \n");
        Ptr<ITransaction> myTransaction(new ("Transaction_GetAccountInfo") Transaction_GetAccountInfo);
        TheNetwork::Get().StartTransaction(myTransaction, listener);
    }
};

/// Online test: grant offline achievement.
class Test_GrantOfflineAchievement : public IOnlineTest
{
    AchievementType mType;
    bool mIsActive;
    eastl::basic_string<char,eastl::allocator> mName;

public:
    // 0x82CE6B70
    Test_GrantOfflineAchievement(AchievementType type)
#line 882
        : mType(type), mIsActive(false)
    {
        mName.sprintf("Grant %s", GetAchievementDisplayName(type));
    }

    // 0x82CE6C58
    virtual const char *GetName()
#line 887
    {
        return mName.c_str();
    }

    // 0x82CE6C68
    virtual bool IsActive()
#line 892
    {
        return mIsActive;
    }

    // 0x82CE6C78
    virtual void OnEvent(const OutputEvent &event)
#line 897
    {
        if (event.mType == OE_AchievementGranted)
            mIsActive = false;
    }

    /// Grants the test's achievement (offline) unless the user has it.
    // 0x82D047D8
    virtual void Execute(IEventListener *listener)
#line 905
    {
        if (!IsAchievementGranted(mType))
        {
            mIsActive = true;
            TheNetwork::Get().PostEvent(InputEvent_GrantAchievement(mType));
        }
    }
};

/// Online test: get my progression.
class Test_GetMyProgression : public IOnlineTest
{
    ProgressionType mType;
    bool mIsActive;
    eastl::basic_string<char,eastl::allocator> mName;

public:
    // 0x82CE6D98
    Test_GetMyProgression(ProgressionType type)
#line 927
        : mType(type), mIsActive(false)
    {
        mName.sprintf("Get %s Progression", GetProgressionId(type));
    }

    // 0x82CE6E88
    virtual const char *GetName()
#line 932
    {
        return mName.c_str();
    }

    // 0x82CE6E98
    virtual bool IsActive()
#line 937
    {
        return false;
    }

    // 0x82CE6EA8
    virtual void OnEvent(const OutputEvent &event)
#line 942
    {
    }

    /// Prints the local user's level of the test's progression.
    // 0x82CE6EB0
    virtual void Execute(IEventListener *listener)
#line 947
    {
        const ProgressionLevel level = GetMyProgression(mType);
#line 950
        XCORE_SPAM("My Progression is %s\n", GetProgressionLevelId(mType, level));
    }
};

/// Online test: telemetry.
class Test_Telemetry : public IOnlineTest
{
public:
    // 0x82CD1270
    Test_Telemetry()
#line 965
    {
    }

    // 0x82CD12C0
    virtual const char *GetName()
#line 970
    {
        return "Telemetry Test";
    }

    // 0x82CD12D0
    virtual bool IsActive()
#line 975
    {
        return false;
    }

    // 0x82CD12E0
    virtual void OnEvent(const OutputEvent &event)
#line 980
    {
    }

    /// Logs 16 telemetry events TEST/TELE "0" to "15".
    // 0x82CD12E8
    virtual void Execute(IEventListener *listener)
#line 985
    {
        for (unsigned int eventIndex = 0; eventIndex < 16; ++eventIndex)
            LogEventF(FourCC("TEST"), FourCC("TELE"), "%d", eventIndex);
    }
};

/// Online test: set progression.
class Test_SetProgression : public IOnlineTest
{
    ProgressionType mType;
    ProgressionLevel mLevel;
    char mName[64];
    bool mIsActive;

public:
    // 0x82CD1370
    Test_SetProgression(ProgressionType type, ProgressionLevel level)
#line 1003
        : mType(type), mLevel(level), mIsActive(false)
    {
        _snprintf(mName, sizeof(mName), "Set Progression to %s", GetProgressionLevelId(type, level));
    }

    // 0x82CD1430
    virtual const char *GetName()
#line 1008
    {
        return mName;
    }

    // 0x82CD1440
    virtual bool IsActive()
#line 1013
    {
        return mIsActive;
    }

    /// Re-evaluates the progression once the stat is set.
    // 0x82CD1450
    virtual void OnEvent(const OutputEvent &event)
#line 1018
    {
        if (event.mType == OE_OnTransactionCompleted)
        {
            EvaluateProgression(mType);
            mIsActive = false;
        }
    }

    /// Sets the progression's skill stat to the skill of the test's level.
    // 0x82CFDF08
    virtual void Execute(IEventListener *listener)
#line 1034
    {
        mIsActive = true;
        const char *stat = GetStatForProgression(mType);
        const float skill = GetSkillForProgressionLevel(mType, mLevel);
        Ptr<Transaction_SetStat> transaction(new ("SetSkill") Transaction_SetStat(stat, skill, Fesl::STAT_UPDATE_SET));
        TheNetwork::Get().StartTransaction(transaction, listener);
    }
};

/// Online test: lookup progression.
class Test_LookupProgression : public IOnlineTest
{
    bool mIsActive;

public:
    // 0x82CD14B0
    Test_LookupProgression()
#line 1109
        : mIsActive(false)
    {
    }

    // 0x82CD1500
    virtual const char *GetName()
#line 1113
    {
        return "Lookup Progression";
    }

    // 0x82CD1510
    virtual bool IsActive()
#line 1118
    {
        return mIsActive;
    }

    /// Prints the progression levels the lookup returned.
    // 0x82CD1520
    virtual void OnEvent(const OutputEvent &event)
#line 1123
    {
        if (event.mType == OE_ProgressionLookup)
        {
            const OutputEvent_ProgressionLookup &lookup = static_cast<const OutputEvent_ProgressionLookup &>(event);
            for (unsigned int resultIndex = 0; resultIndex < lookup.mCount; ++resultIndex)
            {
                const ProgressionLookupResult &result = lookup.mResults[resultIndex];
#line 1135
                XCORE_SPAM("User %d %s progression: %s\n", result.userId, GetProgressionId(result.progressionType), GetProgressionLevelId(result.progressionType, result.progressionLevel));
            }
            mIsActive = false;
        }
    }

    /// Looks up the progression of the three test accounts.
    // 0x82D04890
    virtual void Execute(IEventListener *listener)
#line 1147
    {
        mIsActive = true;
        __int64 userIds[MAX_STATS_NUM_USERS];
        userIds[0] = kTestUserId1;
        userIds[1] = kTestUserId2;
        userIds[2] = kTestUserId3;
        TheNetwork::Get().PostEvent(InputEvent_LookupProgression(userIds, 3));
    }
};

/// Online test: announcements.
class Test_Announcements : public IOnlineTest
{
    bool mIsActive;

public:
    // 0x82CD1698
    Test_Announcements()
#line 1167
        : mIsActive(false)
    {
    }

    // 0x82CD16E8
    virtual const char *GetName()
#line 1173
    {
        return "Get Announcements";
    }

    // 0x82CD16F8
    virtual bool IsActive()
#line 1178
    {
        return mIsActive;
    }

    /// Prints the announcements once they arrive.
    // 0x82CDB898
    virtual void OnEvent(const OutputEvent &event)
#line 1183
    {
        if (event.mType == OE_OnTransactionCompleted)
        {
            Ptr<ITransaction> ptr = static_cast<const OutputEvent_OnTransactionComplete &>(event).mTransaction;
            CastPtr<Transaction_GetAnnouncements> result(ptr);
            if (result)
            {
                mIsActive = false;
                for (unsigned int announcementIndex = 0; announcementIndex < result->GetCount(); ++announcementIndex)
                {
                    const Transaction_GetAnnouncements::Announcement &announcement = result->GetAnnouncement(announcementIndex);
#line 1199
                    XCORE_SPAM("Annoucement: %s,%s,%s\n", announcement.date.c_str(), announcement.shortText.c_str(), announcement.longText.c_str());
                }
            }
        }
    }

    /// Downloads the announcements.
    // 0x82CFE170
    virtual void Execute(IEventListener *listener)
#line 1211
    {
        Ptr<Transaction_GetAnnouncements> transaction(new ("NetTest") Transaction_GetAnnouncements);
        TheNetwork::Get().StartTransaction(transaction, listener);
        mIsActive = true;
    }
};

/// Online test: stream painter challenges.
class Test_StreamPainterChallenges : public IOnlineTest
{
public:
    // 0x82CD1778
    Test_StreamPainterChallenges()
#line 1226
    {
    }

    // 0x82CD17C8
    virtual const char *GetName()
#line 1229
    {
        return "Test For Bad Challenges";
    }

    // 0x82CD17D8
    virtual bool IsActive()
#line 1234
    {
        return false;
    }

    // 0x82CD17E8
    virtual void OnEvent(const OutputEvent &event)
#line 1239
    { }

    /**
      \brief Checks the data files of every online challenge: its stream painter data
             (data/stream/<name>.xml) and its required hulls (data/content/missions/<hull>.rx2).
    */
    // 0x82CDBB00
    virtual void Execute(IEventListener *listener)
#line 1243
    {
        eastl::vector<unsigned __int64> challengeKeys;
        AttribSysUtils::GetLeafCollections(Attrib::Gen::challenges::ClassKey(), challengeKeys);

        for (eastl::vector<unsigned __int64>::iterator it = challengeKeys.begin(), itEnd = challengeKeys.end(); it != itEnd; ++it)
        {
            Attrib::Gen::challenges challenge(*it, 0);
            if (challenge.AvailableOnline())
            {
                char filename[256];
                _snprintf(filename, sizeof(filename), "data\\stream\\%s.xml", challenge.Name());
                xcore::ConvertSlashes(filename, filename);
                if (!rw::core::filesys::Exists(filename))
                {
#line 1258
                    XCORE_SPAM("Warning: Challenge %s is missing Stream Painter Data!!!\n", challenge.Name());
                }

                const int hullCount = challenge.Num_RequiredChallengeHulls();
                for (int hullIndex = 0; hullIndex < hullCount; ++hullIndex)
                {
                    const char *hull = challenge.RequiredChallengeHulls(hullIndex);
                    _snprintf(filename, sizeof(filename), "data\\content\\missions\\%s" ASSMANEX_ARENA_EXT, hull);
                    xcore::ConvertSlashes(filename, filename);
                    if (!rw::core::filesys::Exists(filename))
                    {
#line 1270
                        XCORE_SPAM("Warning: Challenge %s is missing hull (%d): (%s)!!\n", challenge.Name(), hullIndex, hull);
                    }
                }
            }
        }
    }
};

/// Online test: 360 export OTS keys.
class Test_360_ExportOTSKeys : public IOnlineTest
{
public:
    // 0x82CD17F8
    Test_360_ExportOTSKeys()
#line 1284
    {
    }

    // 0x82CD1848
    virtual const char *GetName()
#line 1290
    {
        return "Export Own The Spot Stats Data";
    }

    // 0x82CD1858
    virtual bool IsActive()
#line 1295
    {
        return false;
    }

    // 0x82CD1868
    virtual void OnEvent(const OutputEvent &event)
#line 1300
    { }

    /**
      \brief Writes the Own The Spot stat definitions (one per online Own The Spot challenge and
             stat partition) to d:\ots_stats.xml.
    */
    // 0x82CDBF78
    virtual void Execute(IEventListener *listener)
#line 1304
    {
        eastl::vector<unsigned __int64> challengeKeys;
        AttribSysUtils::GetLeafCollections(Attrib::Gen::challenges::ClassKey(), challengeKeys);

        FILE *file = fopen(FIXFOPEN_PATH("d:\\ots_stats.xml"), "wt");
        const char *kStatPartitions[2] = { "XBL2:SKATE-2008", "PS3:SKATE-2008" };
        for (int partitionIndex = 0; partitionIndex < 2; ++partitionIndex)
        {
            const char *statPartition = kStatPartitions[partitionIndex];
            fprintf(file, "\t\t<!-- %s -->\n", statPartition);
            for (eastl::vector<unsigned __int64>::iterator it = challengeKeys.begin(), itEnd = challengeKeys.end(); it != itEnd; ++it)
            {
                Attrib::Gen::challenges challenge(*it, 0);
                if (challenge.ChallengeType() == Sk8::Challenge::eChallengeTypes_OwnTheSpot && !challenge.AvailableOnline())
                {
                    char statKey[64];
                    GetOwnTheSpotStatKey(*it, statKey);
                    fprintf(file, "\t\t<stat content_status=\"0\">\n");
                    fprintf(file, "\t\t\t<stat_partition>%s</stat_partition>\n", statPartition);
                    fprintf(file, "\t\t\t<stat_code>%s</stat_code>\n", statKey);
                    fprintf(file, "\t\t\t<stat_desc>OTS Score for %s</stat_desc>\n", challenge.Name());
                    fprintf(file, "\t\t\t<stat_order>0</stat_order>\n");
                    fprintf(file, "\t\t\t<stat_default>0</stat_default>\n");
                    fprintf(file, "\t\t</stat>\n");
                }
            }
            fprintf(file, "\n");
        }
        fclose(file);
    }
};

/// Online test: 360 show achievements.
class Test_360_ShowAchievements : public IOnlineTest
{
public:
    // 0x82CD1878
    Test_360_ShowAchievements()
#line 1348
    {
    }

    // 0x82CD18C8
    virtual const char *GetName()
#line 1353
    {
        return "Show Xbox360 Achievements";
    }

    // 0x82CD18D8
    virtual bool IsActive()
#line 1358
    {
        return false;
    }

    // 0x82CD18E8
    virtual void OnEvent(const OutputEvent &event)
#line 1363
    { }

    /// Opens the Xbox 360 achievements guide of the signed-in user.
    // 0x82CD18F0
    virtual void Execute(IEventListener *listener)
#line 1368
    {
        XShowAchievementsUI(XenonSystemHudMonitor::GetUserIndex());
    }
};

/// Online test: set stat (sets a stat to a value). Not registered: the binary has no code of it.
class Test_SetStat : public IOnlineTest
{
    char mName[64];
    eastl::basic_string<char,eastl::allocator> mStat;
    float mValue;
    bool mIsActive;

public:
    Test_SetStat(const char *stat, float value);

    virtual const char *GetName();

    virtual bool IsActive();

    virtual void OnEvent(const OutputEvent &event);

    virtual void Execute(IEventListener *listener);
};

/**
  \brief Makes the online tests of the debug front end.
  \param tests  Receives the tests, in menu order.
*/
// 0x82CF7DF0
void RegisterTests(eastl::vector<Ptr<IOnlineTest>, eastl::allocator> &tests)
#line 1572
{
    tests.push_back(new ("NetTest") Test_FileUpload);
    tests.push_back(new ("NetTest") Test_FileDownload);
    tests.push_back(new ("NetTest") Test_AdidasOffer(0));
    tests.push_back(new ("NetTest") Test_AdidasOffer(1));
    tests.push_back(new ("NetTest") Test_AdidasClear(0));
    tests.push_back(new ("NetTest") Test_AdidasClear(1));
    tests.push_back(new ("NetTest") Test_GetStats);
    tests.push_back(new ("NetTest") Test_PlayHistory);
    tests.push_back(new ("NetTest") Test_WatchFriendsGame);
    tests.push_back(new ("NetTest") Test_WatchGameTopRanked);
    tests.push_back(new ("NetTest") Test_WatchGameMostPopular);
    tests.push_back(new ("NetTest") Test_WatchGameRanked);
    tests.push_back(new ("NetTest") Test_WatchGameUnranked);
    tests.push_back(new ("NetTest") Test_WatchGameFreeSkate);
    tests.push_back(new ("NetTest") Test_GetFriendsList);
    tests.push_back(new ("NetTest") Test_UpdateAccountInfo);
    tests.push_back(new ("NetTest") Test_GetAccountInfo);

    for (int achievement = 0; achievement < AT_Count; ++achievement)
        tests.push_back(new ("NetTest") Test_GrantOfflineAchievement(static_cast<AchievementType>(achievement)));

    for (int progression = 0; progression < PT_Count; ++progression)
        tests.push_back(new ("NetTest") Test_GetMyProgression(static_cast<ProgressionType>(progression)));

    for (int progression = 0; progression < PT_Count; ++progression)
    {
        for (int level = 0; level < PL_Count; ++level)
            tests.push_back(new ("NetTest") Test_SetProgression(static_cast<ProgressionType>(progression), static_cast<ProgressionLevel>(level)));
    }

    tests.push_back(new ("NetTest") Test_LookupProgression);
    tests.push_back(new ("NetTest") Test_Announcements);
    tests.push_back(new ("NetTest") Test_Telemetry);
    tests.push_back(new ("NetTest") Test_StreamPainterChallenges);
    tests.push_back(new ("NetTest") Test_360_ShowAchievements);
    tests.push_back(new ("NetTest") Test_360_ExportOTSKeys);
}

} // namespace Net
} // namespace Sk8
