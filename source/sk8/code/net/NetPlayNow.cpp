// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Play now (automatic matchmaking): PlayNowManager builds the Plasma play-now options from the
/// requested type, filters and preferences, starts and cancels the search, and reports its result.

#include "netplaynow.h"

#include "netconfig.h"
#include "netoutputevent.h"
#include "NetUtil.h"
#include "fesl/gamebrowser/gamebrowser.h"
#include "fesl/gamebrowser/playnowoptions.h"
#include "fesl/gamebrowser/playnowoptionsfilter.h"
#include "fesl/gamebrowser/playnowoptionspreference.h"
#include "main/sk8printchannelman.h"

namespace Sk8 {
namespace Net {

// 0x82CE2A18






PlayNowManager::PlayNowManager(const PlayNowSettings &settings, IEventBroadcaster *broadcaster)
    : DefGameBrowserListener(broadcaster), mSettings(settings), mPlayNowOptions(NULL), mProcotol(""), mPlayNowType(PNT_Invalid)
{
}

// 0x82CE6A88
PlayNowManager::~PlayNowManager()
{
    Cleanup();
}

/**
  \brief Destroys the play-now options and forgets the request.
*/
// 0x82CE2AA0
void PlayNowManager::Cleanup()
{
    if (mPlayNowOptions != NULL)
    {
        Fesl::PlayNowOptions::Destroy(mPlayNowOptions);
        mPlayNowOptions = NULL;
    }

    mPlayNowType = PNT_Invalid;
    mPlayNowFilters.clear();
    mPlayNowIntegerPrefs.clear();
    mPlayNowStringPrefs.clear();
}

/**
  \brief Starts a play-now search of type for the game protocol proc with the given filters and
         preferences; asserts when one is already running.
  \param proc        Game protocol.
  \param type        Create a game, join an existing one or find a server.
  \param filters     Game attribute filters.
  \param intPrefs    Integer attribute preferences.
  \param strPrefs    String attribute preferences.
  \param maxplayers  Player count of the game to find (PNT_FindServer).
*/
// 0x82CF7CA8
#line 59
void PlayNowManager::StartPlayNow(const char *proc, PlayNowType type, const eastl::vector<Ptr<IPlayNowFilter>,eastl::allocator> &filters, const eastl::vector<Ptr<IPlayNowIntegerPreference>,eastl::allocator> &intPrefs, const eastl::vector<Ptr<IPlayNowStringPreference>,eastl::allocator> &strPrefs, int maxplayers)
{
    if (mPlayNowOptions == NULL || GetGameBrowser() == NULL)
    {

        mProcotol = proc;
        mPlayNowType = type;
        mPlayNowFilters = filters;
        mPlayNowIntegerPrefs = intPrefs;
        mPlayNowStringPrefs = strPrefs;
        mMaxPlayers = maxplayers;

        SetupOptions();
        SetupFilters();
        SetupIntegerPreferences();
        SetupStringPreferences();

        // PrintPlayNowOptions();

        GetGameBrowser()->StartPlayNow(mPlayNowOptions);
    }
    else
    {
        XCORE_ASSERT(xFAIL);
    }
}

/**
  \brief Creates the play-now options for the request type: its session type and pool rules.
*/
// 0x82CC69A8
#line 89
void PlayNowManager::SetupOptions()
{
    XCORE_ASSERT(mPlayNowOptions == NULL);
    mPlayNowOptions = Fesl::PlayNowOptions::Create(Fesl::PlayNowOptions::SESSION_TYPE_RESET_SERVER, mProcotol, 1);

    switch (mPlayNowType)
    {
        case PNT_CreateGame:
            // A pool of this player alone, which creates the game.
            mPlayNowOptions->SetSessionType(Fesl::PlayNowOptions::SESSION_TYPE_RESET_SERVER);
            mPlayNowOptions->AddPoolPlayerCountThreshold(0, 1);
            mPlayNowOptions->SetPoolMaxPlayers(1);
            mPlayNowOptions->SetPoolPlayerTimeout(mSettings.mPlayNowPoolTimeOut);
            mPlayNowOptions->AddPoolPlayerFitThreshold(0, 0);
            break;

        case PNT_FindExistingGame:


            mPlayNowOptions->SetSessionType(Fesl::PlayNowOptions::SESSION_TYPE_FIND_SERVER);
            mPlayNowOptions->AddPoolPlayerCountThreshold(0, 1);
            mPlayNowOptions->AddPoolPlayerFitThreshold(0, 0);
            break;

        case PNT_FindServer:
            // A pool of up to mMaxPlayers players, which settles for fewer as time passes.
            mPlayNowOptions->SetSessionType(Fesl::PlayNowOptions::SESSION_TYPE_RESET_SERVER);
            mPlayNowOptions->SetPoolMaxPlayers(mMaxPlayers);
            mPlayNowOptions->SetPoolPlayerTimeout(mSettings.mPlayNowPoolTimeOut);
            mPlayNowOptions->AddPoolPlayerCountThreshold(mSettings.mPlayNowThreshold_1, mSettings.mPlayNowMinPlayer_1);
            mPlayNowOptions->AddPoolPlayerCountThreshold(mSettings.mPlayNowThreshold_2, mSettings.mPlayNowMinPlayer_2);
            mPlayNowOptions->AddPoolPlayerFitThreshold(0, 0);
            break;

        default:
            XCORE_ASSERT(xFAIL);
            break;
    }

    mPlayNowOptions->SetDebugThreshold(Fesl::PlayNowOptions::DEBUG_THRESHOLD_LOW);
}

/**
  \brief Adds the requested filters to the play-now options.
*/
// 0x82CCFF20
#line 133
void PlayNowManager::SetupFilters()
{
    for (eastl::vector<Ptr<IPlayNowFilter>,eastl::allocator>::iterator it = mPlayNowFilters.begin(), itEnd = mPlayNowFilters.end();
         it != itEnd; ++it)
    {
        Ptr<IPlayNowFilter> filter = *it;

        const char *name = filter->GetAttributeName();
        Fesl::PlayNowFilter *f = mPlayNowOptions->AddFilter(name, filter->GetPossibleValues(), filter->GetPossibleValuesCount(), name);
        XCORE_ASSERT(f != NULL);
        f->AddValue(filter->GetValue());
    }
}

/**
  \brief Adds the requested integer preferences to the play-now options.
*/
// 0x82CD0110
#line 149
void PlayNowManager::SetupIntegerPreferences()
{
    for (eastl::vector<Ptr<IPlayNowIntegerPreference>,eastl::allocator>::iterator it = mPlayNowIntegerPrefs.begin(), itEnd = mPlayNowIntegerPrefs.end();
         it != itEnd; ++it)
    {
        Ptr<IPlayNowIntegerPreference> pref = *it;

        const char *name = pref->GetAttributeName();
        const Fesl::PlayNowPreferenceMatchingOption option = pref->GetShouldSetOnServer() ? Fesl::PNOWPREF_MATCHING_OPTION_NORMAL : Fesl::PNOWPREF_MATCHING_OPTION_MATCH_ONLY;
        Fesl::PlayNowIntegerPreference *p = mPlayNowOptions->AddIntegerPreference(name, pref->GetWeight(), pref->GetScale(), name, option);
        XCORE_ASSERT(p != NULL);
        p->SetValue(pref->GetValue());
    }
}

/**
  \brief Adds the requested string preferences to the play-now options (lottery voting).
*/
// 0x82CD0338
#line 166
void PlayNowManager::SetupStringPreferences()
{
    for (eastl::vector<Ptr<IPlayNowStringPreference>,eastl::allocator>::iterator it = mPlayNowStringPrefs.begin(), itEnd = mPlayNowStringPrefs.end();
         it != itEnd; ++it)
    {
        Ptr<IPlayNowStringPreference> pref = *it;

        const char *name = pref->GetAttributeName();
        const Fesl::PlayNowPreferenceMatchingOption option = pref->GetShouldSetOnServer() ? Fesl::PNOWPREF_MATCHING_OPTION_NORMAL : Fesl::PNOWPREF_MATCHING_OPTION_MATCH_ONLY;
        Fesl::PlayNowStringPreference *p = mPlayNowOptions->AddStringPreference(name, pref->GetWeight(), pref->GetLabels(), pref->GetLabelCount(), pref->GetFitTable(), pref->GetFitTableCount(), name, option, Fesl::PlayNowStringPreference::VOTING_METHOD_LOTTERY);
        XCORE_ASSERT(p != NULL);
        p->AddValue(pref->GetValue());
    }
}

/**
  \brief Cancels the running play-now search; without one, reports it cancelled at once.
*/
// 0x82CE2B50
void PlayNowManager::CancelPlayNow()
{
    if (mPlayNowOptions != NULL)
    {
        if (GetGameBrowser() != NULL)
        {
            GetGameBrowser()->CancelPlayNow();
        }

        Cleanup();
    }
    else
    {
        mBroadcaster->BroadcastEvent(OutputEvent_PlayNowResult(PNR_Canceled), NULL);
    }
}

/**
  \brief Prints Plasma's play-now debug output while the Plasma print channel is off.
  \param message  The message.
*/
// 0x82CD9C98
#line 201
void PlayNowManager::OnPlayNowDebugMessage(const char *message)
{

    if (!SingletonHolder<PrintChannelMan, DynamicMemorySingletonTypeTraits<PrintChannelMan> >::Get().IsChannelEnabled("Plasma"))
    {
        XCORE_SPAM("PlayNow Debug: %s\n", message);
    }
}

/**
  \brief The search started; on an error reports OE_ERROR_PLAYNOW_FAILED and forgets the request.
  \param err  Plasma error code (0: started).
*/
// 0x82CE2C18
#line 213
void PlayNowManager::OnPlayNowStarted(int err)
{
    if (err != 0)
    {
        XCORE_ASSERT(xFAIL);
        mBroadcaster->BroadcastEvent(OutputEvent_Error(OE_ERROR_PLAYNOW_FAILED, err), NULL);
        Cleanup();
    }
}

/**
  \brief The search ended without a game: reports why (cancelled, no match, no server; nothing for
         other reasons) or the error, and forgets the request.
  \param err         Plasma error code.
  \param reason      Why the search ended.
  \param attributes  Unused.
*/
// 0x82CE2CC8
void PlayNowManager::OnPlayNowCancelled(int err, Fesl::PlayNowCancelReason reason, const Fesl::AttributeMap *attributes)
{
    if (err == 0)
    {
        switch (reason)
        {
            case Fesl::PLAYNOW_CANCEL_USER:
                mBroadcaster->BroadcastEvent(OutputEvent_PlayNowResult(PNR_Canceled), NULL);
                break;

            case Fesl::PLAYNOW_CANCEL_NO_MATCH:
                mBroadcaster->BroadcastEvent(OutputEvent_PlayNowResult(PNR_NoMatch), NULL);
                break;

            case Fesl::PLAYNOW_CANCEL_NO_SERVER:
                mBroadcaster->BroadcastEvent(OutputEvent_PlayNowResult(PNR_NoServer), NULL);
                break;
        }
    }
    else
    {
        mBroadcaster->BroadcastEvent(OutputEvent_Error(OE_ERROR_PLAYNOW_FAILED, err), NULL);
    }

    Cleanup();
}

/**
  \brief The search found a game: reports it to join (while connected) and forgets the request.
  \param lobby             Lobby of the game.
  \param game              The game.
  \param customAttributes  Unused.
  \param matchQuality      Unused.
*/
// 0x82CE2DC0
void PlayNowManager::OnPlayNowJoinGame(int lobby, int game, const Fesl::AttributeMap *customAttributes, float matchQuality)
{
    if (GetGameManager() != NULL)
    {
        mBroadcaster->BroadcastEvent(OutputEvent_PlayNowJoinGame(PNR_Success, lobby, game), NULL);
    }

    Cleanup();
}

/**
  \brief Prints the play-now options (debugging).
*/
// 0x82CC6C20
#line 269
void PlayNowManager::PrintPlayNowOptions()
{
    const unsigned int bufferSize = mPlayNowOptions->GetWriteToStringBufferSize();
    char *buffer = new char[bufferSize];

    if (mPlayNowOptions->WriteToString(buffer, bufferSize))
    {
        XCORE_SPAM(buffer);
    }

    delete[] buffer;
}

} // namespace Net
} // namespace Sk8
