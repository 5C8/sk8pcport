// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::PresenceManager (Xbox 360): queues the rich presence of every signed-in user (presence,
/// game mode and district contexts); its thread sets them with XUserSetContext.

#include "netpresence.h"

#include "be/be_game.h"
#include "be/be_players.h"
#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "net/NetUtil.h"
#include "net/xbox2/xlast/skate.spa.h"

#include <xtl.h>

namespace Sk8 {
namespace Net {

typedef SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> > TheFrontEndManager;

/// Players of the players back end.
enum { kMaxPlayers = 7 };
/// Context values: no value to set (district not available), unknown presence or district.
enum { kContextNotAvailable = -1, kContextUnknown = -999 };

// (Each function body starts on its line of the original file (#line), so the asserts and prints
// report the binary's lines.)

/**
  \brief Whether a user plays: the one on the locked controller, a human player's, or (in party play
         before a controller is locked) anyone.
  \param userIndex  The user (controller) index.
*/
// 0x82CE18E0
bool IsUserActive(int userIndex)
#line 28
{
    if (userIndex == TheFrontEndManager::Get().GetControllerManager().GetLockedControllerPort())
        return true;

    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    for (int i = 0; i < kMaxPlayers; ++i)
    {
        if (players->GetPlayerType(i) == BE::PT_Human && players->GetPlayerControllerIndex(i) == userIndex)
            return true;
    }

    // In party play, before a controller is locked, every user plays.
    if (!TheBackEndStateManager::Instance().IsStackEmpty() && TheBackEndStateManager::Instance().GetState() == FE::eSk8HUDState_PartyPlay
        && TheFrontEndManager::Get().GetControllerManager().GetLockedControllerPort() < 0)
        return true;

    return false;
}

/**
  \brief Starts the presence thread (processor 4).
  \param broadcaster  The messenger events' broadcaster.
*/
// 0x82CF5298
PresenceManager::PresenceManager(IEventBroadcaster *broadcaster)
    : DefMessengerListener(broadcaster)
#line 61
{
    mEvent = CreateEvent(NULL, FALSE, FALSE, NULL);

    EA::Thread::ThreadParameters threadParams;
    threadParams.mnProcessor = 4;
    threadParams.mpName = "Presence";
    threadParams.mnStackSize = 0x10000;
    mPresenceThread.Begin(PresenceThreadFn, this, &threadParams);
}

/**
  \brief The presence thread.
  \param context  The PresenceManager.
*/
// 0x82CECBD0
int PresenceManager::PresenceThreadFn(void *context)
#line 74
{
    static_cast<PresenceManager *>(context)->UpdatePresence();
    return 0;
}

/**
  \brief The presence thread's loop: sets the contexts of every queued update (the ones that are
         not negative), waiting for SetPresence to queue more.
*/
// 0x82CEAA08
void PresenceManager::UpdatePresence()
#line 83
{
    Update update;
    for (;;)
    {
        WaitForSingleObject(mEvent, INFINITE);

        while (Pop(update))
        {
            if (update.gameMode >= 0)
                XUserSetContext(update.userIndex, CONTEXT_GAME_MODE, update.gameMode);
            if (update.district >= 0)
                XUserSetContext(update.userIndex, CONTEXT_DISTRICT, update.district);
            if (update.presence >= 0)
                XUserSetContext(update.userIndex, X_CONTEXT_PRESENCE, update.presence);
        }
    }
}

/**
  \brief Queues an update for the presence thread.
*/
// 0x82CF5448
void PresenceManager::Push(const PresenceManager::Update &update)
#line 116
{
    mSpinLock.Lock();
    mUpdates.push_back(update);
    mSpinLock.Unlock();
    SetEvent(mEvent);
}

/**
  \brief Takes the oldest queued update.
  \return  Whether there was one.
*/
// 0x82CE62C8
bool PresenceManager::Pop(PresenceManager::Update &update)
#line 127
{
    mSpinLock.Lock();
    if (mUpdates.empty())
    {
        mSpinLock.Unlock();
        return false;
    }

    update = mUpdates.front();
    mUpdates.pop_front();
    mSpinLock.Unlock();
    return true;
}

/**
  \brief Queues the presence of every user (inactive ones get NP_Inactive) with the game mode and
         the district. A skating presence without a known district is not set.
  \param presence  The presence.
  \param district  The district.
*/
// 0x82CF54A8
void PresenceManager::SetPresence(const NetPresence presence, const PresenceDistrict district)
#line 146
{
    for (int userIndex = 0; userIndex < XUSER_MAX_COUNT; ++userIndex)
    {
        Update update;
        update.userIndex = userIndex;
        update.presence = GetPresenceContextId(IsUserActive(userIndex) ? presence : NP_Inactive);
        update.gameMode = GetGameModeContextId();
        update.district = GetDistriceContextId(district);

        // The skating presences name the district.
        if ((update.presence == CONTEXT_PRESENCE_SKATING
             || update.presence == CONTEXT_PRESENCE_ONLINEFREESKATING
             || update.presence == CONTEXT_PRESENCE_RANKEDTRICKCHALLENGE
             || update.presence == CONTEXT_PRESENCE_RANKEDRACEEVENT
             || update.presence == CONTEXT_PRESENCE_UNRANKEDTRICKCHALLENGE
             || update.presence == CONTEXT_PRESENCE_UNRANKEDRACEEVENT)
            && (update.district == kContextNotAvailable || update.district == kContextUnknown))
        {
#line 168
            XCORE_PRINT("Plasma", "INFO: SKIP setting rich presence, presence:%d, district:%d\n", update.presence, update.district);
            return;
        }

        Push(update);
    }
}

/**
  \brief The presence of other users is not read on the Xbox 360.
  \param user  The user.
  \param data  Its rich presence text is cleared.
*/
// 0x82CC1FE0
void PresenceManager::GetPresence(Fesl::PlasmaUser *user, NetUserData &data)
#line 183
{
    data.richPresence[0] = '\0';
}

/**
  \brief The game mode context: online game, free skate, party play, tutorial, else career.
*/
// 0x82CC1FF0
int PresenceManager::GetGameModeContextId()
#line 192
{
    int gameMode = CONTEXT_GAME_MODE_CAREER;

    if (IsInOnlineGame())
        gameMode = CONTEXT_GAME_MODE_ONLINE;
    else switch (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameMode())
    {
        case BE::CommonBackEnd::GM_NoProfileFreeSkate:
        case BE::CommonBackEnd::GM_ProfileFreeSkate:
            gameMode = CONTEXT_GAME_MODE_FREESKATE;
            break;

        case BE::CommonBackEnd::GM_PartyPlay:
            gameMode = CONTEXT_GAME_MODE_PARTYPLAY;
            break;

        case BE::CommonBackEnd::GM_Tutorial:
            gameMode = CONTEXT_GAME_MODE_TUTORIAL;
            break;
    }

    return gameMode;
}

/**
  \brief The district context value (kContextNotAvailable, or kContextUnknown for an unknown
         district).
*/
// 0x82CC20E0
int PresenceManager::GetDistriceContextId(const PresenceDistrict district)
#line 238
{
    int contextId;
    switch (district)
    {
        case PD_NotAvailable:   contextId = kContextNotAvailable;        break;
        case PD_Financial:      contextId = CONTEXT_DISTRICT_FINANCIAL;  break;
        case PD_Urban:          contextId = CONTEXT_DISTRICT_URBAN;      break;
        case PD_Suburbs:        contextId = CONTEXT_DISTRICT_SUBURBS;    break;
        case PD_OldTown:        contextId = CONTEXT_DISTRICT_OLDTOWN;    break;
        case PD_XGames:         contextId = CONTEXT_DISTRICT_XGAMES;     break;
        case PD_PlanB:          contextId = CONTEXT_DISTRICT_PLANB;      break;

        default:
#line 257
            XCORE_SPAM("Error: Unknown district %d in XenonRichPresence::GetDistriceContextId() \n", district);
            contextId = kContextUnknown;
            break;
    }

    return contextId;
}

/**
  \brief The presence context value (kContextUnknown for an unknown presence).
*/
// 0x82CC2240
int PresenceManager::GetPresenceContextId(const NetPresence presence)
#line 278
{
    int contextId;
    switch (presence)
    {
        case NP_SkatingIn:                  contextId = CONTEXT_PRESENCE_SKATING;                  break;
        case NP_InSideKick:                 contextId = CONTEXT_PRESENCE_SIDEKICK;                 break;
        case NP_InBackpack:                 contextId = CONTEXT_PRESENCE_BACKPACK;                 break;
        case NP_InMainMenu:                 contextId = CONTEXT_PRESENCE_MAINMENU;                 break;
        case NP_InPauseMenu:                contextId = CONTEXT_PRESENCE_PAUSEMENU;                break;
        case NP_InSkateShop:                contextId = CONTEXT_PRESENCE_SKATESHOP;                break;
        case NP_OnlineFreeSkatingIn:        contextId = CONTEXT_PRESENCE_ONLINEFREESKATING;        break;
        case NP_RankedTrickChallengeIn:     contextId = CONTEXT_PRESENCE_RANKEDTRICKCHALLENGE;     break;
        case NP_RankedRaceEventIn:          contextId = CONTEXT_PRESENCE_RANKEDRACEEVENT;          break;
        case NP_UnrankedTrickChallengeIn:   contextId = CONTEXT_PRESENCE_UNRANKEDTRICKCHALLENGE;   break;
        case NP_UnrankedRaceEventIn:        contextId = CONTEXT_PRESENCE_UNRANKEDRACEEVENT;        break;
        case NP_SkateTV:                    contextId = CONTEXT_PRESENCE_SKATETV;                  break;
        case NP_CAC:                        contextId = CONTEXT_PRESENCE_CAC;                      break;
        case NP_Inactive:                   contextId = CONTEXT_PRESENCE_INACTIVE;                 break;

        default:
#line 311
            XCORE_SPAM("Error: Unknown presence %d in XenonRichPresence::GetPresenceContextId() \n", presence);
            contextId = kContextUnknown;
            break;
    }

    return contextId;
}

} // namespace Net
} // namespace Sk8
