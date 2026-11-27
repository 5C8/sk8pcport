// (c) Electronic Arts. All Rights Reserved.
/// \file
/// StateOnlinePlayNow: finds a game for the player through Plasma's Play Now matchmaking: reads the player's
/// skill, searches existing game servers with the play-now filters and preferences defined here, else finds a
/// new server and creates the game there, then waits for the connection or in the server's queue. Also finds
/// a file server for a protocol (uploads, the Adidas key server).
#include "StateOnlinePlayNow.h"
#include "challenge/online/challengeonlinemanager.h"
#include "debug/manager.h"
#include "fesl/gamebrowser/gamebrowser.h"
#include "fesl/hubsingle.h"
#include "main/flow/FlowFactory.h"
#include "main/flow/flowman.h"
#include "main/sk8appman.h"
#include "net/net.h"
#include "net/netinputevent.h"
#include "net/netoutputevent.h"
#include "net/netranking.h"
#include "net/NetUtil.h"
#include "netversion.h"
#include "scaffold/attrib/attribsysutils.h"

static const char *STRING_TRUE = "true";
static const char *STRING_FALSE = "false";

namespace Sk8 {
namespace Flow {

const char *const kDevVersion = "dev_version";  ///< Game version a development build's servers advertise.




/// Play-now filter on the challenge type (Attribute_ChallengeType): the server must run this challenge.
class ChallengeTypeFilter : public Sk8::Net::IPlayNowFilter
{
public:
    // 0x82C7C3E8
    ChallengeTypeFilter(Sk8::Net::ChallengeType type)
    {

        XCORE_ASSERT(type != Net::Challenge_Invalid);
        mValue = Net::GetChallengeName(type);

        // Every challenge type is a possible value.

        for (int challenge = Net::Challenge_Begin; challenge < Net::Challenge_Count; ++challenge) mPossiblePtr.push_back(Net::GetChallengeName(static_cast<Net::ChallengeType>(challenge)));

    }
    // 0x82C7C570, 0x82C7C590, 0x82C7C5A0, 0x82C7C5C0
    virtual const char *GetAttributeName() { return Net::GetAttributeName(Net::Attribute_ChallengeType); }
    virtual const char **GetPossibleValues() { return mPossiblePtr.begin(); }
    virtual unsigned int GetPossibleValuesCount() { return mPossiblePtr.size(); }
    virtual const char *GetValue() { return mValue.c_str(); }

private:
    eastl::fixed_string<char,64,1,eastl::allocator> mValue;
    eastl::fixed_vector<char const *,10,1,eastl::allocator> mPossiblePtr;
};
/// Play-now filter on the private flag (Attribute_IsPrivate): "true" or "false".
class IsPrivateFilter : public Sk8::Net::IPlayNowFilter
{
public:
    // 0x82C7C6D0
    IsPrivateFilter(bool isPrivate)
    {


        // The file statics, not Sk8::STRING_TRUE/STRING_FALSE (main_lib).
        if (isPrivate)

            mValue = ::STRING_TRUE;
        else
            mValue = ::STRING_FALSE;

        mPossiblePtr.push_back(::STRING_TRUE);
        mPossiblePtr.push_back(::STRING_FALSE);
    }
    // 0x82C7C878, 0x82C7C888, 0x82C7C898, 0x82C7C8B8
    virtual const char *GetAttributeName() { return Net::GetAttributeName(Net::Attribute_IsPrivate); }
    virtual const char **GetPossibleValues() { return mPossiblePtr.begin(); }
    virtual unsigned int GetPossibleValuesCount() { return mPossiblePtr.size(); }
    virtual const char *GetValue() { return mValue.c_str(); }

private:
    eastl::fixed_string<char,64,1,eastl::allocator> mValue;
    eastl::fixed_vector<char const *,10,1,eastl::allocator> mPossiblePtr;
};
/// Play-now filter on the ranked flag (Attribute_IsRanked): "true" or "false".
class IsRankedFilter : public Sk8::Net::IPlayNowFilter
{
public:
    // 0x82C7C9C8
    IsRankedFilter(bool isRanked)
    {



        if (isRanked)

            mValue = ::STRING_TRUE;
        else
            mValue = ::STRING_FALSE;

        mPossiblePtr.push_back(::STRING_TRUE);
        mPossiblePtr.push_back(::STRING_FALSE);
    }
    // 0x82C7CB70, 0x82C7CB80, 0x82C7CB90, 0x82C7CBB0
    virtual const char *GetAttributeName() { return Net::GetAttributeName(Net::Attribute_IsRanked); }
    virtual const char **GetPossibleValues() { return mPossiblePtr.begin(); }
    virtual unsigned int GetPossibleValuesCount() { return mPossiblePtr.size(); }
    virtual const char *GetValue() { return mValue.c_str(); }

private:
    eastl::fixed_string<char,64,1,eastl::allocator> mValue;
    eastl::fixed_vector<char const *,10,1,eastl::allocator> mPossiblePtr;
};
/// Play-now preference on the challenge key (Attribute_ChallengeKey): labels are the type's online challenge keys
/// in the world; the fit table (labels x labels) rewards only the requested key, or is flat for any key.
class ChallengeKeyPreference : public Sk8::Net::IPlayNowStringPreference
{
public:
    // 0x82C8A968
    ChallengeKeyPreference(Sk8::Net::ChallengeType type, unsigned __int64 challengeKey, const char *worldFile)
    {

        Challenge::eChallengeTypes sk8type = Net::GetSk8ChallengeType(type);
        XCORE_ASSERT(sk8type != Challenge::eChallengeTypes_Unknown);

        eastl::vector<unsigned __int64> valid;
        Challenge::ChallengeOnlineManager::GetOnlineChallengesByType(sk8type, valid);
        Challenge::ChallengeOnlineManager::FilterChallengesByWorldFile(valid, worldFile);
        XCORE_ASSERT(!valid.empty());

        // The labels: each valid challenge key as a string.

        for (unsigned int i = 0; i < valid.size(); ++i)
        {
            char temp[64];
            AttribSysUtils::KeyToString(valid[i], temp); XCORE_ASSERT(*temp != 0);
            mPossible.push_back(eastl::fixed_string<char,64,1,eastl::allocator>(temp));
        }

        // A single key gets a dummy second label "0" (not wanted: -1 fit with everything but itself), so the
        // server still has a choice to weigh.
        bool addedDummy = false;



        if (mPossible.size() == 1)
        {
            mPossible.push_back(eastl::fixed_string<char,64,1,eastl::allocator>("0"));
            addedDummy = true;
        }

        // The fixed_strings own the label text; the label table points into them.
        for (unsigned int i = 0; i < mPossible.size(); ++i)
        {
            mPossiblePtr.push_back(mPossible[i].c_str());
        }

        const unsigned int count = mPossiblePtr.size();


        if (challengeKey == static_cast<unsigned __int64>(-1))
        {
            // Any key will do: a flat fit table, and this console advertises a random key.
            if (addedDummy)
            {
                mFitTable.resize(count * count, -1.0f);
                mFitTable[0] = 0.0f;
            }
            else
            {
                mFitTable.resize(count * count, 0.0f);
            }



            // The time base register serves as the random number.
            const unsigned int selected = addedDummy ? 0 : static_cast<unsigned int>(__mftb()) % count;
            mValue = mPossiblePtr[selected];
        }
        else
        {
            // Only the requested key fits.
            eastl::vector<unsigned __int64>::iterator it = eastl::find(valid.begin(), valid.end(), challengeKey);
            XCORE_ASSERT(it != valid.end());





            mFitTable.resize(count * count, -1.0f);
            const unsigned int index = it - valid.begin();

            mFitTable[(count + 1) * index] = 1.0f;


            mValue = mPossiblePtr[index];
        }
    }
protected:
    // 0x82C8B390, 0x82C8B3A0, 0x82C8B3F0, 0x82C8B400, 0x82C8B420, 0x82C8B430, 0x82C8B3B0, 0x82C8B450
    virtual const char *GetAttributeName() { return Net::GetAttributeName(Net::Attribute_ChallengeKey); }
    virtual unsigned int GetWeight() { return 100; }
    virtual const char **GetLabels() { return mPossiblePtr.begin(); }
    virtual unsigned int GetLabelCount() { return mPossiblePtr.size(); }
    virtual float *GetFitTable() { return mFitTable.begin(); }
    virtual unsigned int GetFitTableCount() { return mFitTable.size(); }
    virtual bool GetShouldSetOnServer() { return true; }
    virtual const char *GetValue() { return mValue.c_str(); }

private:
    eastl::fixed_string<char,64,1,eastl::allocator> mValue;
    eastl::fixed_vector<eastl::fixed_string<char,64,1,eastl::allocator>,10,1,eastl::allocator> mPossible;
    eastl::fixed_vector<char const *,10,1,eastl::allocator> mPossiblePtr;
    eastl::fixed_vector<float,400,1,eastl::allocator> mFitTable;
};
/// Play-now preference on the ping site (Attribute_PingSite): the labels are the game browser's ping sites, the
/// fit table the identity, and this console advertises its lowest-latency site.
class LocationPreference : public Sk8::Net::IPlayNowStringPreference
{
public:
    // 0x82C8B5C8
    LocationPreference()
    {

        Fesl::GameBrowser *browser = Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY ? Fesl::HubSingle::Instance()->GetGameBrowser() : NULL;

        // The lowest-latency site.
        int selected = -1;
        if (browser)
        {
            const int siteCount = browser->GetPingSiteCount();
            for (int i = 0; i < siteCount; ++i)
            {
                Fesl::GameBrowserPingSite *site = browser->GetPingSiteByIndex(i);
                if (site)
                {
                    XCORE_PRINT("Plasma", "SetLatencyOption ping site: %s latency %d \n", site->GetName(), site->GetLatency());

                    mPossible.push_back(eastl::fixed_string<char,64,1,eastl::allocator>(site->GetName()));
                    if (selected < 0 || browser->GetPingSiteByIndex(selected)->GetLatency() > site->GetLatency())
                    {
                        selected = i;
                    }
                }
            }
        }

        // The fixed_strings own the label text; the label table points into them.


        for (unsigned int i = 0; i < mPossible.size(); ++i)
        {
            mPossiblePtr.push_back(mPossible[i].c_str());
        }

        // Identity fit table: a site only fits itself.

        unsigned int count = mPossiblePtr.size();

        mFitTable.resize(count * count, 0.0f);


        for (unsigned int i = 0; i < count; ++i)
        {
            mFitTable[i * (count + 1)] = 1.0f;
        }

        // Binary bug, kept: with no game browser (not connected) or no ping site, selected stays -1 and is used as an index.
        XCORE_PRINT("Plasma", "Selected ping site: %s latency %d \n", browser->GetPingSiteByIndex(selected)->GetName(), browser->GetPingSiteByIndex(selected)->GetLatency());
        mValue = mPossiblePtr[selected];

    }
protected:
    // 0x82C8BC98, 0x82C8BCA8, 0x82C8BCC8, 0x82C8BCD8, 0x82C8BCF8, 0x82C8BD08, 0x82C8BCB8, 0x82C8BD28
    virtual const char *GetAttributeName() { return Net::GetAttributeName(Net::Attribute_PingSite); }
    virtual unsigned int GetWeight() { return 50; }
    virtual const char **GetLabels() { return mPossiblePtr.begin(); }
    virtual unsigned int GetLabelCount() { return mPossiblePtr.size(); }
    virtual float *GetFitTable() { return mFitTable.begin(); }
    virtual unsigned int GetFitTableCount() { return mFitTable.size(); }
    virtual bool GetShouldSetOnServer() { return true; }
    virtual const char *GetValue() { return mValue.c_str(); }

private:
    eastl::fixed_string<char,64,1,eastl::allocator> mValue;
    eastl::fixed_vector<eastl::fixed_string<char,64,1,eastl::allocator>,10,1,eastl::allocator> mPossible;
    eastl::fixed_vector<char const *,10,1,eastl::allocator> mPossiblePtr;
    eastl::fixed_vector<float,400,1,eastl::allocator> mFitTable;
};

/// Play-now filter on the game version (Attribute_GameVersion): "<version>#<world file>", where the version is
/// kDevVersion for a development build, else the last 12 characters of the game version string.
class VersionFilter : public Sk8::Net::IPlayNowFilter
{
public:
    // 0x82C7CCC0
    VersionFilter(bool devVersion, const char *worldFile)
    {

        const char *version = Sk8::GetGameVersionString();
        unsigned int length = strlen(version);
        if (length > 12)
        {
            version += length - 12;
        }

        mVersions[0].sprintf("%s#%s", kDevVersion, worldFile);
        mVersions[1].sprintf("%s#%s", version, worldFile);

        mPossiblePtr.push_back(mVersions[0].c_str());
        mPossiblePtr.push_back(mVersions[1].c_str());
        mValue = devVersion ? mVersions[0] : mVersions[1];
    }
    // 0x82C7CFA8, 0x82C7CFB8, 0x82C7CFC8, 0x82C7CFE8
    virtual const char *GetAttributeName() { return Net::GetAttributeName(Net::Attribute_GameVersion); }
    virtual const char **GetPossibleValues() { return mPossiblePtr.begin(); }
    virtual unsigned int GetPossibleValuesCount() { return mPossiblePtr.size(); }
    virtual const char *GetValue() { return mValue.c_str(); }

private:
    eastl::fixed_string<char,64,1,eastl::allocator> mVersions[2];
    eastl::fixed_string<char,64,1,eastl::allocator> mValue;
    eastl::fixed_vector<char const *,10,1,eastl::allocator> mPossiblePtr;
};




/// Play-now integer preference on a skill (Attribute_SkillRace or Attribute_SkillTrick): the player's skill,
/// read when the preference is sent.
class SkillPreference : public Sk8::Net::IPlayNowIntegerPreference
{
public:

    // 0x82C41190
    SkillPreference(float &skill, Sk8::Net::AttributeType attribute) : mSkill(skill), mAttribute(attribute)
    {

    }
    // 0x82C411E8, 0x82C411F8, 0x82C41208, 0x82C41218, 0x82C41228
    virtual const char *GetAttributeName() { return Net::GetAttributeName(mAttribute); }
    virtual unsigned int GetWeight() { return 100; }
    virtual unsigned int GetScale() { return 2; }
    virtual bool GetShouldSetOnServer() { return true; }
    virtual int GetValue() { return static_cast<int>(mSkill); }

private:
    float &mSkill;
    Sk8::Net::AttributeType mAttribute;
};
/// Play-now filter for file servers: the server's client string must be this title's (or "Unknown").
class UploadClientFilter : public Sk8::Net::IPlayNowFilter
{
public:
    // 0x82C34A48
    UploadClientFilter()
    {

        mPossible[0] = Fesl::HubSingle::Instance()->GetTitleParameters()->GetServerInfo()->GetClientString();
        mPossible[1] = "Unknown";
    }
    // 0x82C34B20, 0x82C34B30, 0x82C34B40, 0x82C34B50
    virtual const char *GetAttributeName() { return "ClientString"; }
    virtual const char **GetPossibleValues() { return mPossible; }
    virtual unsigned int GetPossibleValuesCount() { return 2; }
    virtual const char *GetValue() { return mPossible[0]; }

private:
    const char *mPossible[2];
};

static StateRegObject sRegStateOnlinePlayNow(STATE_OnlinePlayNow, CreateHelper<StateOnlinePlayNow>);

/**
  \brief Makes the play-now state, idle.
  \param manager  The flow manager.
*/
// 0x82C619A0
#line 380
StateOnlinePlayNow::StateOnlinePlayNow(Manager *manager) : StateOnlineBase(manager)
{
    Reset();
}

/** \brief Leaving the state: stops listening to the network and resets the search. */
// 0x82C61D08
#line 387
void StateOnlinePlayNow::OnLeaveState()
{
    StateOnlineBase::OnLeaveState();
    Reset();
}

/** \brief Clears the search: flags, challenge, protocol, result, transaction, skills, world, filters and preferences. */
// 0x82C4FFB0
#line 395
void StateOnlinePlayNow::Reset()
{
    mConnected = false;
    mCanceled = false;
    mQueued = false;
    mError = false;
    mIsQuickMatch = false;
    mIsRankedQuickMatch = false;
    mIsFindingFileServer = false;
    mAutoConnect = false;
    mChallengeKey = static_cast<unsigned __int64>(-1);
    mChallengeType = Net::Challenge_Invalid;
    mDevVersion = false;
    mIsPrivate = false;
    mIsRanked = false;
    mProtocol = Net::GetProtocolVersion();
    mPlayNowResult = Net::PNR_Invalid;
    mTransaction = NULL;
    mSkillRace = 0.0f;
    mSkillTrick = 0.0f;
    mWorldFile = "";
    mDisconnected = Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY;

    mFilters.clear();
    mIntegerPrefs.clear();
    mStringPrefs.clear();
}

/** \brief Asks the network to cancel the running Play Now search. */
// 0x82C41328
#line 423
void StateOnlinePlayNow::CancelPlayNow()
{
    Sk8::Net::InputEvent_CancelPlayNow cancel;
    SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(cancel);
}

/**
  \brief Starts a custom match: reads the player's skill, then searches existing games (a private game is
         created directly).
  \param type          Challenge type.
  \param challengeKey  Challenge key, or -1 for any key.
  \param isPrivate     Private game.
  \param isRanked      Ranked game (never for a private game or online free skate).
  \param world         World file, NULL for "BAM".
  \param devVersion    Match development builds (kDevVersion).
*/
// 0x82C94B38
#line 431
void StateOnlinePlayNow::DoPlayNow(Sk8::Net::ChallengeType type, unsigned __int64 challengeKey, bool isPrivate, bool isRanked, const char *world, bool devVersion)
{
    Reset();

    // Free skate and private games are never ranked.
    if (type == Net::Challenge_OnlineFreeSkate || isPrivate)
    {
        isRanked = false;
    }

    mChallengeType = type;
    mChallengeKey = challengeKey;
    mDevVersion = devVersion;
    mIsPrivate = isPrivate;
    mIsRanked = isRanked;


    if (world == NULL)
    {
        mWorldFile = "BAM";
    }
    else
    {
        mWorldFile = world;
    }
    mProtocol = Net::GetProtocolVersion();

    Sk8::Net::LogEventF("FLOW", "PNOW", "T.%s", Sk8::Net::GetChallengeName(type));
    Sk8::Net::LogEventF("FLOW", "PNOW", "K.%I64d", challengeKey);
    Sk8::Net::LogEventF("FLOW", "PNOW", "P.%d", isPrivate != 0);
    Sk8::Net::LogEventF("FLOW", "PNOW", "R.%d", isRanked != 0);
    Sk8::Net::LogEventF("FLOW", "PNOW", "W.%s", world);
    Sk8::Net::LogEventF("FLOW", "PNOW", "V.%s", Sk8::GetGameVersionString());
    Sk8::Net::LogEvent("FLOW", "PNOW", "CustomMatch");

    mIsQuickMatch = false;
    mIsRankedQuickMatch = false;
    BuildFilters();

    TransitionTo(&StateOnlinePlayNow::FindMySkill);
}

/**
  \brief Starts a quick match: searches existing games of any challenge in the world.
  \param world       World file, NULL for "BAM".
  \param devVersion  Match development builds (kDevVersion).
  \param isRanked    Ranked games only.
*/
// 0x82C94DE0
#line 475
void StateOnlinePlayNow::DoQuickMatch(const char *world, bool devVersion, bool isRanked)
{
    Reset();

    mDevVersion = devVersion;


    if (world == NULL)
    {
        mWorldFile = "BAM";
    }
    else
    {
        mWorldFile = world;
    }
    mProtocol = Net::GetProtocolVersion();
    mIsQuickMatch = true;
    mIsRankedQuickMatch = isRanked;

    Sk8::Net::LogEventF("FLOW", "PNOW", "World.%s", world);
    Sk8::Net::LogEvent("FLOW", "PNOW", "QuickMatch");

    BuildFilters();

    TransitionTo(&StateOnlinePlayNow::FindExistingServers);
}

/**
  \brief Searches a file server for a protocol (the upload protocol adds UploadClientFilter).
  \param protocol     Protocol version the server must speak.
  \param autoConnect  Joins the server once found (else the state ends with the result).
*/
// 0x82C88AF8
#line 504
void StateOnlinePlayNow::DoFindFileServer(const char *protocol, bool autoConnect)
{
    Reset();

    StatePrintHelper(this).Print("INFO: StateOnlinePlayNow::DoFindFileServer\n");
    mProtocol = protocol;
    mAutoConnect = autoConnect;
    mIsFindingFileServer = true;


    if (rw::core::stdc::StringCompare(protocol, Sk8::Net::GetFileServerProtocolVersion()) == 0)
    {
        mFilters.push_back(new ("Filter") UploadClientFilter());
    }

    Sk8::Net::LogEventF("FLOW", "PNOW", "Upload.%s", protocol);

    TransitionTo(&StateOnlinePlayNow::FindExistingServers);
}

/**
  \brief Builds the search's filters and preferences: version; for a quick match public games (ranked as
         asked) only; otherwise challenge type, ranked, private, ping site, challenge key, the player limit and
         the skill the challenge type ranks by.
*/
// 0x82C8BEA0
#line 526
void StateOnlinePlayNow::BuildFilters()
{
    mFilters.push_back(new ("Filter") VersionFilter(mDevVersion, mWorldFile.c_str()));
    if (mIsQuickMatch)
    {
        mFilters.push_back(new ("Filter") IsPrivateFilter(false));
        mFilters.push_back(new ("Filter") IsRankedFilter(mIsRankedQuickMatch));
        return;
    }

    mFilters.push_back(new ("Filter") ChallengeTypeFilter(mChallengeType));
    if (mIsPrivate || mChallengeType == Net::Challenge_OnlineFreeSkate)
    {
        mFilters.push_back(new ("Filter") IsRankedFilter(false));
    }
    else
    {
        mFilters.push_back(new ("Filter") IsRankedFilter(mIsRanked));
    }
    mFilters.push_back(new ("Filter") IsPrivateFilter(mIsPrivate));

    mStringPrefs.push_back(new ("Pref") LocationPreference());

    mStringPrefs.push_back(new ("Pref") ChallengeKeyPreference(mChallengeType, mChallengeKey, mWorldFile.c_str()));

    if (mChallengeType == Net::Challenge_SKATE)
    {
        mMaxPlayers = 4;
    }
    else
    {
        // Every other challenge takes up to six skaters.


        mMaxPlayers = 6;
    }

    // Match the skill the challenge type ranks by.
    switch (Net::GetChallengeSkillType(mChallengeType))
    {
        case Net::Skill_Race:

            mIntegerPrefs.push_back(new ("Pref") SkillPreference(mSkillRace, Net::Attribute_SkillRace));
            break;

        case Net::Skill_Trick:

            mIntegerPrefs.push_back(new ("Pref") SkillPreference(mSkillTrick, Net::Attribute_SkillTrick));

            break;
    }





}

/**
  \brief State function: reads the player's race and trick skill (Transaction_GetSkillForOwners), then creates a
         private game or searches existing ones.
  \param event  The flow event.
*/
// 0x82C88D18
#line 586
void StateOnlinePlayNow::FindMySkill(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            __int64 peerId = Net::GetLocalPeerID();
            Sk8::Net::Ptr<Sk8::Net::Transaction_GetSkillForOwners> ptr = new ("GetSkill") Sk8::Net::Transaction_GetSkillForOwners(&peerId, 1, Net::RSPT_PERIOD_INDEFINITE);
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().StartTransaction(ptr, this);
        }
            break;


        case Event_Update:

            if (mDisconnected)
            {
                TransitionToExit();
            }
            else if (mError)
            {
                Sk8::Net::ShowOnlineError(BE::eONLINE_ERROR_GENERIC);
                TransitionToExit();
            }
            else if (mTransaction)  // OnEvent stored the completed transaction
            {
                Sk8::Net::CastPtr<Sk8::Net::Transaction_GetSkillForOwners> ptr(mTransaction);
                if (ptr)
                {
                    if (!ptr->HasError())
                    {
                        XCORE_ASSERT(ptr->GetNumberOfPlayers() == 1);
                        XCORE_ASSERT(ptr->GetSkillStatsByIndex(0).userId == Net::GetLocalPeerID());
                        mSkillRace = ptr->GetSkillStatsByIndex(0).skillRace;
                        mSkillTrick = ptr->GetSkillStatsByIndex(0).skillTrick;
                    }

                    // A private game is never searched for: it is created.

                    if (mIsPrivate) TransitionTo(&StateOnlinePlayNow::CreateNewServer);
                    else
                    {

                        TransitionTo(&StateOnlinePlayNow::FindExistingServers);
                    }
                }
                else
                {
                    XCORE_ASSERT(xFAIL);
                    TransitionToExit();
                }
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }






}

/**
  \brief State function: Play Now search of the existing games (PNT_FindExistingGame). A match joins it (with
         mAutoConnect) or ends the state; no match ends a quick match or a file server search, else a new
         server is searched.
  \param event  The flow event.
*/
// 0x82C82A60
#line 655
void StateOnlinePlayNow::FindExistingServers(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("enter FindExistingServers\n");
            mPlayNowResult = Net::PNR_Invalid;
            DEBUG_SetOnlineStatus("Searching for Existing Games");
            StatePrintHelper(this).Print("Doing Play Now!\n");
            Sk8::Net::InputEvent_PlayNow pnevent(mProtocol, Net::PNT_FindExistingGame);
            pnevent.mPlayNowFilters = mFilters;
            pnevent.mPlayNowIntegerPrefs = mIntegerPrefs;
            pnevent.mPlayNowStringPrefs = mStringPrefs;
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(pnevent);

            Sk8::Net::LogEvent("FLOW", "PNOW", "Find");
        }
            break;


        case Event_Update:

            if (mDisconnected)
            {
                CancelPlayNow();
                TransitionToExit();
            }
            else if (mError)
            {
                CancelPlayNow();
                Sk8::Net::ShowOnlineError(BE::eONLINE_ERROR_GENERIC);
                TransitionToExit();
            }
            else if (mPlayNowResult != Net::PNR_Invalid)  // OnEvent stored the search result
            {
                switch (mPlayNowResult)
                {
                    case Net::PNR_NoMatch:
                    case Net::PNR_NoServer:

                        Sk8::Net::LogEvent("FLOW", "PNOW", "Find.Failed");

                        if (mIsQuickMatch)
                        {
                            DEBUG_SetOnlineStatus("Quick match,No match found ...");

                            Sk8::Net::ShowOnlineError(BE::eONLINE_ERROR_QUICKMATCH_NO_RB_OR_GAME);
                            TransitionToExit();
                        }
                        else if (mIsFindingFileServer)
                        {
                            DEBUG_SetOnlineStatus("No file server found ...");
                            TransitionToExit();
                        }
                        else
                        {
                            TransitionTo(&StateOnlinePlayNow::FindNewServer);
                        }
                        break;


                    case Net::PNR_Success:
                        Sk8::Net::LogEvent("FLOW", "PNOW", "Find.Success");

                        if (mAutoConnect)
                        {
                            TransitionTo(&StateOnlinePlayNow::WaitForConnection);
                        }
                        else
                        {
                            TransitionToExit();
                        }
                        break;

                    default:
                        TransitionToExit();
                        break;
                }
            }
            break;


        case Event_RequestExit:

            CancelPlayNow();
            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("exit FindExistingServers\n");
            break;
    }

}

/**
  \brief State function: Play Now search of a free server to create the game on (PNT_FindServer, at most
         mMaxPlayers); no server found goes on to CreateNewServer.
  \param event  The flow event.
*/
// 0x82C7D138
#line 754
void StateOnlinePlayNow::FindNewServer(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("enter FindNewServer\n");
            mPlayNowResult = Net::PNR_Invalid;
            DEBUG_SetOnlineStatus("Finding a new game");
            StatePrintHelper(this).Print("Doing Play Now!\n");
            Sk8::Net::InputEvent_PlayNow pnevent(mProtocol, Net::PNT_FindServer);
            pnevent.mPlayNowFilters = mFilters;
            pnevent.mPlayNowIntegerPrefs = mIntegerPrefs;
            pnevent.mPlayNowStringPrefs = mStringPrefs;
            pnevent.mMaxPlayers = mMaxPlayers;
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(pnevent);

            Sk8::Net::LogEvent("FLOW", "PNOW", "FindNew");
        }
            break;


        case Event_Update:

            if (mDisconnected)
            {
                CancelPlayNow();
                TransitionToExit();
            }
            else if (mError)
            {
                CancelPlayNow();
                Sk8::Net::ShowOnlineError(BE::eONLINE_ERROR_GENERIC);
                TransitionToExit();
            }
            else if (mPlayNowResult != Net::PNR_Invalid)  // OnEvent stored the search result
            {
                switch (mPlayNowResult)
                {
                    case Net::PNR_NoMatch:
                    case Net::PNR_NoServer:

                        Sk8::Net::LogEvent("FLOW", "PNOW", "FindNew.Fail");

                        TransitionTo(&StateOnlinePlayNow::CreateNewServer);
                        break;

                    case Net::PNR_Success:

                        Sk8::Net::LogEvent("FLOW", "PNOW", "FindNew.Success");

                        TransitionToExit();
                        break;

                    default:
                        TransitionToExit();
                        break;
                }
            }
            break;


        case Event_RequestExit:

            CancelPlayNow();
            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("exit FindNewServer\n");
            break;
    }

}

/**
  \brief State function: Play Now creation of a game (PNT_CreateGame); no server reports the error.
  \param event  The flow event.
*/
// 0x82C78478
#line 832
void StateOnlinePlayNow::CreateNewServer(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
            StatePrintHelper(this).Print("enter CreateNewServer\n");
            mPlayNowResult = Net::PNR_Invalid;
            DEBUG_SetOnlineStatus("Create a new game");
            StatePrintHelper(this).Print("Creating a new Game!\n");
            Sk8::Net::InputEvent_PlayNow pnevent(mProtocol, Net::PNT_CreateGame);
            pnevent.mPlayNowFilters = mFilters;
            pnevent.mPlayNowIntegerPrefs = mIntegerPrefs;
            pnevent.mPlayNowStringPrefs = mStringPrefs;
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(pnevent);

            Sk8::Net::LogEvent("FLOW", "PNOW", "CreateNew");
        }
            break;


        case Event_Update:

            if (mDisconnected)
            {
                CancelPlayNow();
                TransitionToExit();
            }
            else if (mError)
            {
                CancelPlayNow();
                Sk8::Net::ShowOnlineError(BE::eONLINE_ERROR_GENERIC);
                TransitionToExit();
            }
            else if (mPlayNowResult != Net::PNR_Invalid)  // OnEvent stored the search result
            {
                switch (mPlayNowResult)
                {
                    case Net::PNR_NoMatch:
                    case Net::PNR_NoServer:

                        Sk8::Net::LogEvent("FLOW", "PNOW", "CreateNew.Failed");

                        DEBUG_SetOnlineStatus("No RB found ...");
                        Sk8::Net::ShowOnlineError(BE::eONLINE_ERROR_NO_GAME_SERVER);
                        TransitionToExit();
                        break;

                    case Net::PNR_Success:

                        Sk8::Net::LogEvent("FLOW", "PNOW", "CreateNew.Success");

                        TransitionToExit();
                        break;

                    default:
                        TransitionToExit();
                        break;
                }
            }
            break;


        case Event_RequestExit:

            CancelPlayNow();
            TransitionToExit();
            break;

        case Event_Exit:

            StatePrintHelper(this).Print("exit CreateNewServer\n");
            break;
    }

}

/**
  \brief State function: waits until the game is joined (ends the state), the search is canceled or fails, or
         the player is queued (WaitInQueue).
  \param event  The flow event.
*/
// 0x82C413A8
#line 911
void StateOnlinePlayNow::WaitForConnection(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            DEBUG_SetOnlineStatus("Connecting...");
            break;



        case Event_Update:

            if (mDisconnected)
            {
                TransitionToExit();
            }
            else if (mCanceled || mConnected || mError)
            {

                if (mError)
                {
                    Sk8::Net::ShowOnlineError(BE::eONLINE_ERROR_GENERIC);
                }
                TransitionToExit();
            }
            else if (mQueued)
            {
                TransitionTo(&StateOnlinePlayNow::WaitInQueue);
            }
            break;
    }











}

/**
  \brief State function: as WaitForConnection, while connecting to a file server for an upload.
  \param event  The flow event.
*/
// 0x82C414C0
#line 958
void StateOnlinePlayNow::ConnectToGame(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            DEBUG_SetOnlineStatus("Connecting to game (file upload)..");
            break;



        case Event_Update:

            if (mDisconnected)
            {
                TransitionToExit();
            }
            else if (mCanceled || mConnected || mError)
            {
                if (mError)
                {
                    Sk8::Net::ShowOnlineError(BE::eONLINE_ERROR_GENERIC);
                }







                TransitionToExit();
            }
            else if (mQueued)
            {
                TransitionTo(&StateOnlinePlayNow::WaitInQueue);
            }
            break;
    }











}

/**
  \brief State function: waits in the game server's queue until the game is joined, the search is canceled or
         fails, or the player leaves the queue.
  \param event  The flow event.
*/
// 0x82C34BD8
#line 1011
void StateOnlinePlayNow::WaitInQueue(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            DEBUG_SetOnlineStatus("Waiting in queue..");
            break;



        case Event_Update:

            if (mDisconnected)
            {
                TransitionToExit();
            }
            else if (mConnected || mCanceled || !mQueued || mError)
            {
                if (mError)
                {
                    Sk8::Net::ShowOnlineError(BE::eONLINE_ERROR_GENERIC);
                }

                TransitionToExit();
            }
            break;
    }











}

/**
  \brief Network events: disconnect, join, error and queue flags, the Play Now result (a game found joins it
         directly with mAutoConnect, else the flow manager gets a JoinGame message), the completed transaction.
  \param event  The network event.
*/
// 0x82C70440
#line 1054
void StateOnlinePlayNow::OnEvent(const Sk8::Net::OutputEvent &event)
{
    switch (event.mType)
    {
        case Sk8::Net::OE_Disconnected:

            mDisconnected = true;

            break;
        case Sk8::Net::OE_GameJoined:

            mConnected = true;

            break;
        case Sk8::Net::OE_Error:
        case Sk8::Net::OE_GameJoinFailed:
            mError = true;

            break;





        case Sk8::Net::OE_GameQueued:

            mQueued = true;

            break;
        case Sk8::Net::OE_GameQueuedLeft:

            mQueued = false;

            break;
        case Sk8::Net::OE_PlayNowResult:

            mPlayNowResult = static_cast<const Sk8::Net::OutputEvent_PlayNowResult &>(event).mResult;

            break;
        case Sk8::Net::OE_PlayNowJoinGame:
        {
            const Sk8::Net::OutputEvent_PlayNowJoinGame &joinGame = static_cast<const Sk8::Net::OutputEvent_PlayNowJoinGame &>(event); mPlayNowResult = joinGame.mResult;
            if (mAutoConnect)
            {
                SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(Sk8::Net::InputEvent_JoinGame(joinGame.mLobby, joinGame.mGameRef, true));
            }
            else
            {
                Manager &flowMan = Sk8::SK8App->GetFlowMan();
                Sk8::Net::Ptr<StateMessage> msg = new (kMemCategory_System, "FlowMessage", 0) StateMessage_JoinGame(joinGame.mLobby, joinGame.mGameRef, true, NULL, Sk8::Net::SMF_Invalid);
                flowMan.SendMessage(msg);
            }
        }
            break;

        case Sk8::Net::OE_OnTransactionCompleted:
            mTransaction = static_cast<const Sk8::Net::OutputEvent_OnTransactionComplete &>(event).mTransaction;

            break;
    }


}

} // namespace Flow
} // namespace Sk8
