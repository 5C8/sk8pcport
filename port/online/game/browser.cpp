// port/online/game/browser.cpp - the phone's Lobby Browser (docs/online/README.md, "Lobby browser"), as the Skate 2 PC
// port has it: the public games of the server, listed with their players, place, challenge and stage; one is joined from
// the list.
//
// The page is the phone's own leaderboard (onlineleaderboards.swf), whose table takes a row for each game: the movie
// draws the rows of the sidekick's LeaderboardManager, scrolls them and tells the row it is on (NotifySelection). Its
// texts are the browser's while it is open (BrowserText). A joins the game, X asks for the list again, Y lists the game's
// players, B goes back.
//
// A join first asks the server whether the game takes the player now: a full or ended game is told here, before the
// player leaves the game it is in. A game whose challenge is being played takes the player when that is over: the page
// waits for it.

#include "online_hooks.h"
#include "browser.h"

#include "hub/hub_internal.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "fe/fe.h"
#include "fe/fe_popup.h"
#include "fe/online/common/leaderboardmanager.h"
#include "fesl/connection.h"
#include "generated/attribsys/classes/challenges.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/flow/States/statesmartphone.h"
#include "main/sk8appman.h"
#include "net/NetUtil.h"
#include "scaffold/attrib/attribsysutils.h"
#include "sk8pc/log.h"

#include <stdio.h>
#include <string.h>

namespace Sk8Online {

namespace {

typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > TheFrontEndManager;
typedef SingletonHolder<Sk8::FE::AptIntegration, DynamicMemorySingletonTypeTraits<Sk8::FE::AptIntegration> > TheApt;

/// The hub's one lobby (StateMessage_JoinGame).
const int kLobbyRef = 1;
/// The rows the table shows at once (onlineleaderboards.kMaxVisEntries).
const int kVisibleRows = 11;
/// The table's object, as the phone's movie keeps its open page.
const char kTableObject[] = "_global.sidekick.mThis.main_option_active";
/// The least time between two lists asked for, and how long one may take before it is asked for again (ms).
const unsigned long long kRequestInterval = 1000;
const unsigned long long kListTimeout = 5000;
/// How long the server may take to answer a join (ms), and how often a game in play is asked again.
const unsigned long long kJoinTimeout = 10000;
const unsigned long long kPlayingInterval = 2000;

const char kPageTitle[] = "Lobby Browser";
const char kPopupTitle[] = "#LOBBY BROWSER";
const char kTextFull[] = "#Couldn't connect: the server is full!";
const char kTextGone[] = "#The game session you are attempting to join no longer exists.";
const char kTextFailed[] = "#Unable to join game session. Please try again.";
const char kTextPlaying[] = "#This challenge is being played. You join the game when it is over.";

/// The phone's texts the browser replaces while it is open.
struct PageText
{
    const char *id;
    const char *text;
};
const PageText kPageTexts[] = {
    { "ID_SIDEKICK_CATEGORY_OVERALL_LEADERBOARD", kPageTitle },
    { "ID_LEADERBOARD_HEADER_RANK", "Players" },
    { "ID_LEADERBOARD_GAMERTAG", "Location" },
    { "ID_LEADERBOARD_HEADER_PROG_POINTS", "Challenge" },
    { "ID_LEADERBOARD_HEADER_PPG", "Status" },
    { "ID_LEADERBOARD_FILTER_FILTER", "Refresh" },
    { "ID_LEADERBOARD_FILTER_FRIENDS", "" },
    { "ID_LEADERBOARD_NO_ENTRIES", "No online games right now." },
    { "ID_SIDEKICK_MESSENGER", "Players" },
};
/// The phone's Online page's News item, which opens the browser.
const char kNewsId[] = "ID_SIDEKICK_MENU_NEWS";
/// The colour of the heading over that page's news, which has the item's text and keeps it.
const unsigned int kNewsHeadingColour = 0xFFDDDDBB;

struct Lobby
{
    unsigned int game;
    std::string place;      ///< The challenge's place, as the text the player reads.
    std::string challenge;  ///< The challenge's name (a string id).
    std::string players;    ///< The names, a line each.
    unsigned int count;
    unsigned int most;
    unsigned int phase;
};

enum JoinStage
{
    kJoin_None,
    kJoin_Asking,       // the server is asked whether the game takes the player
    kJoin_Playing,      // the game's challenge is being played: asked again until it is over
    kJoin_Joined        // the game's flow has the join
};

struct Browser
{
    bool open;
    std::vector<Lobby> lobbies;
    bool received;                  // a new list, not shown yet
    bool wanted;                    // a list is to be asked for
    bool waiting;                   // one was, and has not come
    unsigned long long listAsked;
    int target;                     // the row to select once the table has drawn, -1 none
    int pages;                      // the pages to turn before it
    JoinStage join;
    unsigned int joinGame;
    unsigned long long joinAsked;   // the last question (its answer is due while joinWaiting)
    bool joinWaiting;
    int popup;                      // the popup open, -1 none
};

Browser gBrowser = { false, std::vector<Lobby>(), false, false, false, 0, -1, 0, kJoin_None, 0, 0, false, -1 };

unsigned long long Now()
{
    return GetTickCount64();
}

Sk8::BackEndState_Sidekick *Phone()
{
    return static_cast<Sk8::BackEndState_Sidekick *>(Sk8::TheBackEndStateManager::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_Sidekick));
}

/// A challenge's place as the location pages name it (SidekickCmdTranslator::sMethod_GetLocationString), localized: the
/// table shows the text as it is.
std::string Place(const char *keyText)
{
    unsigned __int64 key = 0;
    AttribSysUtils::StringToKey(keyText, key);
    if (key == 0)
        return std::string();
    Attrib::Gen::challenges challenge(key, 0);
    const char *id = challenge.LocationID();
    if (id == NULL || id[0] == '\0')
        return challenge.DebugName() != NULL ? challenge.DebugName() : "";
    if (id[0] == '#')
        return id + 1;
    const char *text = EA::Localizer::LocalizerManager::GetPackedString(EA::Localizer::LocalizerManager::StringHash(id), true);
    return text != NULL ? text : id;
}

void CloseBrowserPopup()
{
    if (gBrowser.popup < 0)
        return;
    const int popup = gBrowser.popup;
    gBrowser.popup = -1;
    TheFrontEndManager::Get().ClosePopup(popup);
}

/// A popup's callback: the popup is gone; the list is asked for again after a join that failed.
void PlayersClosed(int, int, void *)
{
    gBrowser.popup = -1;
}

void NoticeClosed(int, int, void *)
{
    gBrowser.popup = -1;
    gBrowser.wanted = true;
}

void WaitCanceled(int, int, void *)
{
    gBrowser.popup = -1;
    gBrowser.join = kJoin_None;
    sk8pc::Logf("[online] lobby browser: no longer waiting for game %u\n", gBrowser.joinGame);
}

void OpenBrowserPopup(const char *title, const char *text, const char *button, void (*closed)(int, int, void *))
{
    CloseBrowserPopup();
    Sk8::FE::sPopupInfo dialog;
    dialog.SetStyle(Sk8::FE::eSk8FEPopupStyle_Sidekick);
    dialog.SetTitle(title);
    dialog.SetDescription(text);
    dialog.SetNumOptions(1);
    dialog.SetOption(0, button);
    dialog.SetDefaultSelection(0);
    dialog.SetSelectCallBack(closed);
    dialog.SetIsCancellable(true);
    gBrowser.popup = TheFrontEndManager::Get().OpenPopup(&dialog);
}

void JoinFailed(const char *text)
{
    gBrowser.join = kJoin_None;
    gBrowser.joinWaiting = false;
    OpenBrowserPopup(kPopupTitle, text, "ID_COMMON_OK", NoticeClosed);
}

void AskJoin()
{
    gBrowser.joinAsked = Now();
    gBrowser.joinWaiting = true;
    TheHub()->JoinLobby(gBrowser.joinGame);
}

/// The game's own join of a game found (StateOnlinePlayNow::OnEvent).
void JoinGame()
{
    sk8pc::Logf("[online] lobby browser: joining game %u\n", gBrowser.joinGame);
    gBrowser.join = kJoin_Joined;
    CloseBrowserPopup();
    Sk8::Net::Ptr<Sk8::Flow::StateMessage> message =
        new (kMemCategory_System, "FlowMessage", 0) Sk8::Flow::StateMessage_JoinGame(kLobbyRef, static_cast<int>(gBrowser.joinGame), true, NULL, Sk8::Net::SMF_Invalid);
    Sk8::SK8App->GetFlowMan().SendMessage(message);
}

/// A row of the table: its texts take a # of their own, but for the name, which the table joins one to.
Sk8::FE::sLeaderboardEntry Row(unsigned int id, int rank, const char *players, const char *name, const char *challenge, const char *status)
{
    Sk8::FE::sLeaderboardEntry row;
    row.mUserId = static_cast<__int64>(id);
    row.mRank = rank;
    row.mRankString = players;
    row.mSkaterName = name;
    row.mScoreString = challenge;
    row.mComment = "#";
    row.mPPG = status;
    return row;
}

void AddRow(Sk8::FE::LeaderboardManager &table, int row, const Lobby &lobby)
{
    char players[16];
    snprintf(players, sizeof(players), "#%u/%u", lobby.count, lobby.most);
    const char *status = lobby.phase == SK1NET_PHASE_IN_GAME ? "#In Game" : lobby.phase == SK1NET_PHASE_PRE_GAME ? "#Pre-Game" : "#";
    table.AddEntry(Row(lobby.game, row + 1, players, lobby.place.c_str(), lobby.challenge.c_str(), status));
}

/// Shows the list: the row stays on the game it was on, else on the same row.
void ShowList(std::vector<Lobby> &lobbies)
{
    Sk8::BackEndState_Sidekick *phone = Phone();
    const int before = phone->GetSelectedIndex("current");
    const bool shown = before >= 0 && before < static_cast<int>(gBrowser.lobbies.size());
    const unsigned int game = shown ? gBrowser.lobbies[before].game : 0;
    const int count = static_cast<int>(lobbies.size());
    int target = shown ? before : 0;
    for (int i = 0; i < count; ++i)
    {
        if (shown && lobbies[i].game == game)
            target = i;
    }
    if (target >= count)
        target = count > 0 ? count - 1 : 0;

    gBrowser.lobbies.swap(lobbies);
    Sk8::FE::LeaderboardManager &table = phone->GetLeaderboardManager();
    table.Clear();
    for (int i = 0; i < count; ++i)
        AddRow(table, i, gBrowser.lobbies[i]);
    phone->SetSelectedIndex("current", target);

    // The movie draws the page it is on, or the first; the pages up to the row's are turned once it has.
    const int page = target / kVisibleRows;
    const bool samePage = shown && page > 0 && before / kVisibleRows == page;
    table.SetIsFirstTime(!samePage);
    table.SetIsReady(true);
    gBrowser.target = count > 0 ? target : -1;
    gBrowser.pages = samePage ? 0 : page;
}

/// The table has drawn the list: on to the row's page, then to the row.
void SelectRow()
{
    if (gBrowser.target < 0 || Phone()->GetLeaderboardManager().GetIsReady())
        return;
    if (gBrowser.pages > 0)
    {
        --gBrowser.pages;
        TheApt::Get().CallMethod(kTableObject, "PageDown", 0, 0);
        return;
    }
    TheApt::Get().CallMethod(kTableObject, "SelectEntry", 1, gBrowser.target % kVisibleRows);
    gBrowser.target = -1;
}

void UpdateList()
{
    if (gBrowser.received)
    {
        gBrowser.received = false;
        Phone()->RemoveOnlineLoadingIcon();
    }
    SelectRow();
    const unsigned long long now = Now();
    if (gBrowser.waiting && now - gBrowser.listAsked >= kListTimeout)
        gBrowser.wanted = true;
    if (gBrowser.wanted && now - gBrowser.listAsked >= kRequestInterval)
    {
        gBrowser.wanted = false;
        gBrowser.waiting = true;
        gBrowser.listAsked = now;
        Phone()->ShowOnlineLoadingIcon();
        TheHub()->ListLobbies();
    }
}

void UpdateJoin()
{
    const unsigned long long now = Now();
    if (gBrowser.joinWaiting)
    {
        if (now - gBrowser.joinAsked >= kJoinTimeout)
            JoinFailed(kTextFailed);
    }
    else if (gBrowser.join == kJoin_Playing && now - gBrowser.joinAsked >= kPlayingInterval)
        AskJoin();
}

const Lobby *SelectedLobby()
{
    const int row = Phone()->GetSelectedIndex("current");
    return row >= 0 && row < static_cast<int>(gBrowser.lobbies.size()) ? &gBrowser.lobbies[row] : NULL;
}

void BrowserOpens()
{
    Sk8::BackEndState_Sidekick *phone = Phone();
    gBrowser.open = true;
    gBrowser.lobbies.clear();
    gBrowser.received = false;
    gBrowser.wanted = true;
    gBrowser.waiting = false;
    gBrowser.target = -1;
    gBrowser.pages = 0;
    gBrowser.join = kJoin_None;
    gBrowser.joinWaiting = false;
    gBrowser.popup = -1;
    phone->SetIsRoot(false);
    phone->SetSelectedIndex("current", 0);
    Sk8::FE::LeaderboardManager &table = phone->GetLeaderboardManager();
    table.Reset();
    table.SetType(Sk8::FE::eLBTYPE_OVERALL);
    table.SetMode(Sk8::FE::eLBFILTER_FRIENDS);
    // The table marks the row that bears the player's name: no game's does.
    table.SetLocalUserStats(Row(0, 0, "#", "", "#", "#"));
}

/// The phone's bar names Y's page: the text is taken again once the state shown changes.
void RefreshBar()
{
    Phone()->UpdateMessengerBar(Sk8::BE::eONLINE_CONNECTING);
    Phone()->UpdateMessengerBar(Sk8::BE::eONLINE_CONNECTED);
}

void BrowserCloses()
{
    gBrowser.open = false;
    gBrowser.join = kJoin_None;
    CloseBrowserPopup();
    Phone()->RemoveOnlineLoadingIcon();
    if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
        RefreshBar();
    gBrowser.lobbies.clear();
}

} // namespace

const char *BrowserText(const char *id, unsigned int colour)
{
    if (strcmp(id, kNewsId) == 0)
        return colour != kNewsHeadingColour ? kPageTitle : NULL;
    if (!gBrowser.open)
        return NULL;
    for (size_t i = 0; i < sizeof(kPageTexts) / sizeof(kPageTexts[0]); ++i)
    {
        if (strcmp(id, kPageTexts[i].id) == 0)
            return kPageTexts[i].text;
    }
    return NULL;
}

void LobbiesReceived(const Sk1NetEvent &event)
{
    if (!gBrowser.open || gBrowser.join == kJoin_Joined)
        return;
    std::vector<Lobby> lobbies;
    for (uint32_t i = 0; i < event.lobby_count; ++i)
    {
        const Sk1NetLobby &from = event.lobbies[i];
        Lobby lobby;
        lobby.game = from.game;
        lobby.place = Place(from.challenge_key);
        lobby.challenge = Sk8::GetOnlineChallengeName(Sk8::Net::GetChallengeType(from.challenge_type));
        lobby.players = "#";
        for (uint32_t player = 0; player < from.player_count; ++player)
        {
            if (player > 0)
                lobby.players += "^";
            lobby.players += from.names[player];
        }
        lobby.count = from.player_count;
        lobby.most = from.max_players;
        lobby.phase = from.phase;
        lobbies.push_back(lobby);
    }
    sk8pc::Logf("[online] lobby browser: %u games\n", event.lobby_count);
    gBrowser.received = true;
    gBrowser.waiting = false;
    ShowList(lobbies);
}

void LobbyJoinAnswered(unsigned int game, unsigned int result)
{
    if (!gBrowser.open || !gBrowser.joinWaiting || game != gBrowser.joinGame)
        return;
    gBrowser.joinWaiting = false;
    if (gBrowser.join != kJoin_Asking && gBrowser.join != kJoin_Playing)
        return;
    sk8pc::Logf("[online] lobby browser: game %u answers %u\n", game, result);
    switch (result)
    {
        case SK1NET_LOBBY_READY:
            JoinGame();
            break;
        case SK1NET_LOBBY_PLAYING:
            if (gBrowser.join == kJoin_Asking)
            {
                gBrowser.join = kJoin_Playing;
                OpenBrowserPopup(kPopupTitle, kTextPlaying, "ID_COMMON_CANCEL", WaitCanceled);
            }
            break;
        case SK1NET_LOBBY_FULL:
            JoinFailed(kTextFull);
            break;
        default:
            JoinFailed(kTextGone);
            break;
    }
}

} // namespace Sk8Online

namespace Sk8 {
namespace Flow {

/**
  \brief State function: the Lobby Browser. A asks to leave the current game, as every other match of the phone does, and
         after the auto save joins the game picked.
  \param event  The flow event.
*/
void StateSmartPhone::LobbyBrowser(EventType event)
{
    using namespace Sk8Online;
    switch (event)
    {
        case Event_Enter:
            StatePrintHelper(this).Print("Entering the lobby browser\n");
            BrowserOpens();
            LoadScreen(eSMARTPHONE_SCREEN_Leaderboard, false);
            RefreshBar();
            mSelectionPending = false;
            mOptionPressed = false;
            mMessengerOpen = false;
            mGoBack = false;
            break;

        case Event_SubstateExit:
            if (mIsExitSubStateAndTransitToIdle)
                TransitionTo(&StateSmartPhone::SmartPhoneIdle);
            break;

        case Event_Update:
            if (Fesl::HubSingle::ConnInstance()->GetStatus() != Fesl::CONNECTION_READY)
            {
                if (GetSubState() == NULL)
                    TransitionTo(&StateSmartPhone::SmartPhoneOffline);
                break;
            }
            if (gBrowser.join != kJoin_None)
            {
                if (mGoBack && gBrowser.join == kJoin_Playing && gBrowser.popup < 0)
                    gBrowser.join = kJoin_None;
                mSelectionPending = false;
                mOptionPressed = false;
                mMessengerOpen = false;
                mGoBack = false;
                UpdateJoin();
                break;
            }
            UpdateList();
            if (mStartMemCardFlow)
            {
                mStartMemCardFlow = false;
                mPreviousState = EPS_LobbyBrowser;
                TransitionToMemcardState();
            }
            else if (mDestructiveActionConfirmed)
            {
                mDestructiveActionConfirmed = false;
                TriggerAutoSave();
            }
            else if (mAutoSaveComplete)
            {
                mAutoSaveComplete = false;
                gBrowser.join = kJoin_Asking;
                AskJoin();
            }
            else if (mGoBack)
            {
                mGoBack = false;
                TransitionTo(&StateSmartPhone::SmartPhoneOnline);
            }
            else if (mSelectionPending)
            {
                mSelectionPending = false;
                if (const Lobby *lobby = SelectedLobby())
                {
                    gBrowser.joinGame = lobby->game;
                    Phone()->OpenConfirmDestructiveActionPopup();
                }
            }
            else if (mOptionPressed)
            {
                mOptionPressed = false;
                gBrowser.wanted = true;
            }
            else if (mMessengerOpen)
            {
                mMessengerOpen = false;
                if (const Lobby *lobby = SelectedLobby())
                    OpenBrowserPopup("#PLAYERS", lobby->players.c_str(), "ID_COMMON_OK", PlayersClosed);
            }
            break;

        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Exit:
            BrowserCloses();
            break;
    }
}

} // namespace Flow
} // namespace Sk8
