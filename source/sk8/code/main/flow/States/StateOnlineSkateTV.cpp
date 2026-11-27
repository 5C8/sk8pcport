// (c) Electronic Arts. All Rights Reserved.
/// \file
/// SkateOnlineSkateTV: Skate TV: lists the online games open to spectators and joins one to watch, chosen by
/// the spectator mode filter (top ranked, most watched, ranked, unranked, free skate, or the first one).
/// ::STRING_TRUE/::STRING_FALSE are StateOnlinePlayNow.cpp's file statics: flow_lib's unity build includes it first.
#include "StateOnlineSkateTV.h"
#include "netchallenge.h"
#include "fesl/attributemap.h"
#include "main/flow/FlowFactory.h"
#include "main/flow/flowman.h"
#include "main/sk8appman.h"
#include "net/net.h"
#include "net/netinputevent.h"
#include "net/netoutputevent.h"
#include "net/NetUtil.h"
#include "fesl/gamebrowser/gamebrowserlobby.h"
namespace Sk8 {
namespace Flow {
#line 18
static StateRegObject sRegSkateOnlineSkateTV(STATE_OnlineSkateTV, CreateHelper<SkateOnlineSkateTV>);

enum
{
    kGameListPending = 0x7FFFFFFF,  ///< mGame: the game list has not come yet.
    kNoGameFound = -1               ///< mGame: the game list had no game to watch.
};

/**
  \brief Makes the Skate TV state, idle.
  \param manager  The flow manager.
*/
// 0x82C34E08
#line 22
SkateOnlineSkateTV::SkateOnlineSkateTV(Manager *manager) : StateOnlineBase(manager)
{
    Reset();
}

/** \brief Leaving the state: stops listening to the network and forgets the search. */
// 0x82C51398
#line 29
void SkateOnlineSkateTV::OnLeaveState()
{
    StateOnlineBase::OnLeaveState();
    Reset();
}

/** \brief Forgets the filter and the chosen game. */
// 0x82C203B8
#line 37
void SkateOnlineSkateTV::Reset()
{
    mSpectatorModeFilter = Sk8::Net::SMF_Invalid;
    mGame = kGameListPending;
}

/**
  \brief Starts looking for a game to watch.
  \param filter  How to choose among the games open to spectators.
*/
// 0x82C51408
#line 46
void SkateOnlineSkateTV::DoFindAndWatchGame(Sk8::Net::SpectatorModeFilter filter)
{
    mGame = kGameListPending;
    mSpectatorModeFilter = filter;

    TransitionTo(&SkateOnlineSkateTV::ListGamesForSpectators);
}

/**
  \brief State function: asks the network for the games that accept spectators; OnEvent picks one and joins it.
         The state ends once the list came (or the connection is lost).
  \param event  The flow event.
*/
// 0x82C41A68
#line 58
void SkateOnlineSkateTV::ListGamesForSpectators(EventType event)
{
    switch (event)
    {
        case Event_Enter:

            DEBUG_SetOnlineStatus("Getting Game List..");
            mGame = kGameListPending;
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().PostEvent(Sk8::Net::InputEvent_EnumGames(true, Sk8::Net::GetAttributeName(Sk8::Net::Attribute_AcceptObservers), "true"));
            break;




        case Event_Update:
            // The kNoGameFound test is redundant (it is not kGameListPending either); the binary makes both.
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY || mGame == kNoGameFound || mGame != kGameListPending)
            {
                TransitionToExit();
            }
            break;

        case Event_RequestExit:

            TransitionToExit();
            break;
    }






}

/**
  \brief Network events: the game list. Picks the game to watch by mSpectatorModeFilter, then sends the flow manager
         a JoinGame message for it as a spectator; with none, returns to the front end when the player already
         spectates, else reports that no game can be watched.
  \param event  The network event.
*/
// 0x82C71B20
#line 95
void SkateOnlineSkateTV::OnEvent(const Sk8::Net::OutputEvent &event)
{
    if (event.mType == Sk8::Net::OE_GameList)
    {
        const Sk8::Net::OutputEvent_GameList &gameList = static_cast<const Sk8::Net::OutputEvent_GameList &>(event);
        const int gameCount = gameList.mGameList.size();
        const char *userName = NULL;    // the top ranked player's name, from the game's Attribute_TopRanked
        char buffer[64];


        XCORE_PRINT("Plasma", "INFO: SkateOnlineSkateTV::OnEvent OE_GameList, find a game to watch \n");

        mGame = kNoGameFound;
        switch (mSpectatorModeFilter)
        {
            case Sk8::Net::SMF_TOPRANK:
            {
                const int topRanked = Sk8::Net::FindTopRankedGame(gameList);
                if (topRanked != -1)
                {
                    mGame = topRanked;
                    Fesl::GameBrowserGame *game = gameList.mGameList[mGame];
                    // Attribute_TopRanked holds "<rank>#<user name>".

                    game->GetAttributes()->GetString(Sk8::Net::GetAttributeName(Sk8::Net::Attribute_TopRanked), buffer, sizeof(buffer));
                    StatePrintHelper(this).Print("FLOW::INFO: SkateOnlineSkateTV::OnEvent OE_GameList,  buffer:%s\n", buffer);

                    userName = strchr(buffer, '#');
                    if (userName)
                    {
                        ++userName;
                    }

                    StatePrintHelper(this).Print("INFO: SkateOnlineSkateTV::OnEvent OE_GameList, found a top ranked game to watch, idx:%d , userName:%s\n", mGame, userName);
                }
            }
                break;


            case Sk8::Net::SMF_MOST_POPULAR:
            {
                int maxObservers = -1;
                int mostPopular = -1;
                for (int i = 0; i < gameCount; ++i)
                {
                    Fesl::GameBrowserGame *game = gameList.mGameList[i];
                    if (Sk8::Net::IsGameAcceptObervers(game))
                    {
                        const int observers = game->GetPlayerTypeCount(Fesl::GAME_PLAYER_TYPE_OBSERVER);
                        if (observers > maxObservers)
                        {
                            maxObservers = observers; mostPopular = i;
                        }
                    }
                }

                if (mostPopular != -1)
                {
                    mGame = mostPopular;
                    XCORE_PRINT("Plasma", "INFO: SkateOnlineSkateTV::OnEvent OE_GameList, found a most popular game to watch, idx:%d \n", mGame);
                }
            }
                break;

            case Sk8::Net::SMF_RANKED:

                for (int i = 0; i < gameCount; ++i)
                {
                    Fesl::GameBrowserGame *game = gameList.mGameList[i];
                    if (Sk8::Net::IsGameAcceptObervers(game))
                    {

                        game->GetAttributes()->GetString(Sk8::Net::GetAttributeName(Sk8::Net::Attribute_IsRanked), buffer, sizeof(buffer));
                        if (rw::core::stdc::StringCompare(buffer, ::STRING_TRUE) == 0)
                        {
                            mGame = i;
                            XCORE_PRINT("Plasma", "INFO: SkateOnlineSkateTV::OnEvent OE_GameList, found a ranked game to watch, idx:%d \n", mGame);
                            break;
                        }
                    }
                }

                break;

            case Sk8::Net::SMF_UNRANKED:

                for (int i = 0; i < gameCount; ++i)
                {
                    Fesl::GameBrowserGame *game = gameList.mGameList[i];
                    if (Sk8::Net::IsGameAcceptObervers(game))
                    {

                        game->GetAttributes()->GetString(Sk8::Net::GetAttributeName(Sk8::Net::Attribute_IsRanked), buffer, sizeof(buffer));
                        if (rw::core::stdc::StringCompare(buffer, ::STRING_FALSE) == 0)
                        {
                            mGame = i;
                            XCORE_PRINT("Plasma", "INFO: SkateOnlineSkateTV::OnEvent OE_GameList, found a unranked game to watch, idx:%d \n", mGame);
                            break;
                        }
                    }
                }

                break;

            case Sk8::Net::SMF_FREESKATE:

                for (int i = 0; i < gameCount; ++i)
                {
                    Fesl::GameBrowserGame *game = gameList.mGameList[i];
                    if (Sk8::Net::IsGameAcceptObervers(game))
                    {

                        game->GetAttributes()->GetString(Sk8::Net::GetAttributeName(Sk8::Net::Attribute_ChallengeType), buffer, sizeof(buffer));
                        if (rw::core::stdc::StringCompare(buffer, Sk8::Net::GetChallengeName(Sk8::Net::Challenge_OnlineFreeSkate)) == 0)
                        {
                            mGame = i;
                            XCORE_PRINT("Plasma", "INFO: SkateOnlineSkateTV::OnEvent OE_GameList, found a freeskate game to watch, idx:%d \n", mGame);
                            break;
                        }
                    }
                }

                break;

            default:
                // Any game open to spectators.
                for (int i = 0; i < gameCount; ++i)
                {

                    if (Sk8::Net::IsGameAcceptObervers(gameList.mGameList[i]))
                    {
                        mGame = i;
                        XCORE_PRINT("Plasma", "INFO: SkateOnlineSkateTV::OnEvent OE_GameList, game found, idx:%d \n", mGame);
                        break;
                    }
                }
                break;
        }

        if (mGame == kNoGameFound)
        {
            XCORE_PRINT("Plasma", "INFO: PlayNow found no game to watch \n");
            if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY && Fesl::HubSingle::Instance()->GetGameManager() && Fesl::HubSingle::Instance()->GetGameManager()->GetGame() && Fesl::HubSingle::Instance()->GetGameManager()->GetGame()->GetLocalPlayer()->GetPlayerType() == Fesl::GAME_PLAYER_TYPE_OBSERVER)
            {
                Sk8::SK8App->EnterFE();
            }
            else
            {

                Sk8::Net::ShowOnlineError(BE::eONLINE_ERROR_NO_WATCHABLE_GAME);
            }
        }
        else
        {
            Fesl::GameBrowser *browser = Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY ? Fesl::HubSingle::Instance()->GetGameBrowser() : NULL;
            const int lobbyCount = browser->GetLobbyCount();
            if (lobbyCount > 0)
            {
                Fesl::GameBrowserLobby *lobby = browser->GetLobbyByIndex(0);
                XCORE_ASSERT(lobby);
                Manager &flowMan = Sk8::SK8App->GetFlowMan();
                Sk8::Net::Ptr<StateMessage> msg = new (kMemCategory_System, "FlowMessage", 1) StateMessage_JoinGame(lobby->GetLobbyRef(), gameList.mGameList[mGame]->GetGameRef(), false, userName, mSpectatorModeFilter);
                flowMan.SendMessage(msg);
            }
            else
            {
                XCORE_PRINT("Plasma", "ERROR: LOBBY LIST IS EMPTY! \n");
            }
        }
    }




}

} // namespace Flow
} // namespace Sk8
