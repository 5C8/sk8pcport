// port/online/game/options.cpp - the host's Challenge Options and End Challenge (docs/online/README.md, "Challenge
// Options"), as the Skate 2 PC port has them: a Spot Battle's Infinite Rounds (no last round; the host ends the battle)
// and the host's End Challenge for any Spot Battle in play.
//
// Where the host finds them:
// - The pause menu (Start), after the game's own rows: CHALLENGE OPTIONS in lobby skate of a challenge's room (greyed
//   for a challenge without options), a page of the room's challenge's options ("INFINITE ROUNDS: ON / OFF" for a Spot
//   Battle; Left, Right and A turn it); END CHALLENGE while a Spot Battle plays, which asks first.
// - The phone (Select): its online page's host items are the Flash movie's own (Start the Event, Make Game Public,
//   Change Location, Change Challenge; the movie lists no more), so Start the Event of a Spot Battle asks with Infinite
//   Rounds in its popup; while a Spot Battle plays the page has no items, and A on it offers End Challenge (the page's
//   tip says so).
//
// The server keeps the room's option and tells every member when the host changes it (each event log says so); the
// stream (turns.cpp) answers the battle's rounds and carries the host's end.

#include "online_hooks.h"

#include "chat.h"
#include "turns.h"

#include "hub/hub_internal.h"

#include "be/be_online.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/options/bestate_options.h"
#include "fe/fe.h"
#include "fe/fe_popup.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/sk8appman.h"
#include "net/net.h"
#include "net/NetUtil.h"
#include "sk8pc/log.h"

#include <string.h>

namespace Sk8Online {

namespace {

typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > TheFrontEndManager;

// The room's challenge type (the game's attribute, Sk8::Net::GetChallengeName's names).
const int kChallengeTypeAttribute = 2;
const char kSpotBattle[] = "OwnTheSpot";
const char kOnlineFreeSkate[] = "OnlineFreeSkate";

// The pause menu's online rows.
enum PauseRow
{
    kRowChallengeOptions,
    kRowEndChallenge
};

// The page's rows and the popups' texts (literal Apt text: the leading #).
const char kChallengeOptionsRow[] = "#CHALLENGE OPTIONS";
const char kEndChallengeRow[] = "#END CHALLENGE";
const char kInfiniteRoundsOn[] = "#INFINITE ROUNDS: ON";
const char kInfiniteRoundsOff[] = "#INFINITE ROUNDS: OFF";
const char kEndTitle[] = "#END CHALLENGE";
const char kEndBody[] = "#End the Spot Battle for everyone? Its results show now.";
const char kStartBodyOff[] = "#Start the Spot Battle now? It plays its rounds. Turn on Infinite Rounds for a battle with no last round.";
const char kStartBodyOn[] = "#Start the Spot Battle now? Infinite Rounds is on: no last round, the host ends the battle (End Challenge).";
// The phone's online page tip while the host's Spot Battle plays (its items are gone then).
const char kTipIdUnranked[] = "ID_SIDEKICK_ONLINE_TIP_UNRANKED";
const char kTipIdRanked[] = "ID_SIDEKICK_ONLINE_TIP_RANKED";
const char kEndTip[] = "Host: Select (A) here ends the Spot Battle for everyone (End Challenge).";

// The game's buttons in each place's popups: the pause menu's ask No, Yes (BackEndState_Options' kOptionsPopupButtonYes
// is 1), the phone's Yes, No.
const int kPausePopupYes = 1;
const int kPhonePopupYes = 0;
// The phone's Start the Event popup of a Spot Battle: the game's Yes and No (No first selected, Up then A starts, as in
// the game's own popup), then the option.
enum StartButton
{
    kStartYes,
    kStartNo,
    kStartInfiniteRounds
};
// Sk8::Net::Network::SendMessage's destination of a game request: the game host (the reset server).
const __int64 kSendToGameHost = -2;

PcGame *RoomGame()
{
    Hub *hub = TheHub();
    return hub != NULL ? hub->Game() : NULL;
}

const char *RoomChallenge()
{
    PcGame *game = RoomGame();
    return game != NULL ? game->Attribute(kChallengeTypeAttribute) : "";
}

bool RoomIsSpotBattle()
{
    return strcmp(RoomChallenge(), kSpotBattle) == 0;
}

// A challenge's room (not online free skate).
bool RoomIsChallenge()
{
    const char *type = RoomChallenge();
    return type[0] != '\0' && strcmp(type, kOnlineFreeSkate) != 0;
}

bool Host()
{
    return Enabled() && RoomGame() != NULL && Sk8::Net::IsHost();
}

// The pause menu's online rows shown now, in order: the host's alone.
int PauseRows(PauseRow *rows)
{
    if (!Host())
        return 0;
    int count = 0;
    if (SpotBattleInPlay())
        rows[count++] = kRowEndChallenge;
    else if (Sk8::BE::OnlineBackEnd::GetIsLobbySkate() && RoomIsChallenge())
        rows[count++] = kRowChallengeOptions;
    return count;
}

bool PauseRowAt(int row, PauseRow *out)
{
    PauseRow rows[2];
    const int count = PauseRows(rows);
    if (row < 0 || row >= count)
        return false;
    *out = rows[row];
    return true;
}

// The options of the room's challenge (Challenge Options' page): Infinite Rounds, a Spot Battle's.
bool HasOptions()
{
    return RoomIsSpotBattle();
}

// The host may ask to change the room's options; their pages open in lobby skate alone (the pause menu's row, the
// phone's host items). The server takes a change in its lobby and answers any other with the room's value.
bool OptionsOpen()
{
    return Host() && HasOptions();
}

void RefreshPauseMenu()
{
    if (!Sk8::TheBackEndStateManager::IsValid())
        return;
    Sk8::BackEndState_Options *options =
        static_cast<Sk8::BackEndState_Options *>(Sk8::TheBackEndStateManager::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_Options));
    if (options != NULL)
        options->RefreshScreen();
}

void ClosePhone()
{
    Sk8::Flow::StateMessage *close = new (kMemCategory_System, "FlowMessage", 0) Sk8::Flow::StateMessage_CloseSmartPhone();
    Sk8::SK8App->GetFlowMan().SendMessage(close);
}

// End Challenge asked from the pause menu: Yes ends the battle for everyone and resumes the game.
void PauseEndCallback(int, int button, void *)
{
    if (button != kPausePopupYes)
    {
        RefreshPauseMenu();
        return;
    }
    Hub *hub = TheHub();
    if (hub != NULL && SpotBattleInPlay() && Sk8::Net::IsHost())
        hub->EndChallenge();
    if (Sk8::TheBackEndStateManager::IsValid() && Sk8::TheBackEndStateManager::Instance().GetState() == Sk8::FE::eSk8HUDState_Options)
        Sk8::TheBackEndStateManager::Instance().PopState();
}

// End Challenge asked from the phone: Yes ends the battle for everyone and closes the phone.
void PhoneEndCallback(int, int button, void *)
{
    if (button != kPhonePopupYes)
        return;
    Hub *hub = TheHub();
    if (hub != NULL && SpotBattleInPlay() && Sk8::Net::IsHost())
    {
        hub->EndChallenge();
        ClosePhone();
    }
}

void OpenEndPopup(bool phone)
{
    Sk8::FE::sPopupInfo dialog;
    dialog.SetStyle(phone ? Sk8::FE::eSk8FEPopupStyle_Sidekick : Sk8::FE::eSk8FEPopupStyle_Default);
    dialog.SetTitle(kEndTitle);
    dialog.SetDescription(kEndBody);
    dialog.SetNumOptions(2);
    dialog.SetOption(0, phone ? "ID_COMMON_YES" : "ID_COMMON_NO");
    dialog.SetOption(1, phone ? "ID_COMMON_NO" : "ID_COMMON_YES");
    dialog.SetDefaultSelection(phone ? 1 : 0);   // No, as each place's own popups
    dialog.SetSelectCallBack(phone ? PhoneEndCallback : PauseEndCallback);
    dialog.SetIsCancellable(false);
    TheFrontEndManager::Get().OpenPopup(&dialog);
}

void OpenStartPopup(bool onToggle);

// The phone's Start the Event of a Spot Battle: Yes starts it as the game's own popup does; Infinite Rounds turns the
// room's option and asks again.
void StartCallback(int, int button, void *)
{
    Hub *hub = TheHub();
    if (hub == NULL || hub->Game() == NULL)
        return;
    switch (button)
    {
        case kStartYes:
        {
            // BackEndState_Sidekick::StartOnlineChallengeCallback's start.
            Sk8::Net::AutoPtr<Sk8::Net::Message_GameRequest> request;
            request->mRequest = Sk8::Net::Request_StartGame;
            request->mValue = 1;
            SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> >::Get().SendMessage(request, kSendToGameHost, false);
            ClosePhone();
            break;
        }
        case kStartInfiniteRounds:
            if (OptionsOpen())
            {
                hub->SetInfiniteRounds(!hub->InfiniteRounds());
                // Again once this popup is gone, the phone still up.
                hub->Later([]() {
                    if (Sk8::TheBackEndStateManager::IsValid()
                        && Sk8::TheBackEndStateManager::Instance().GetState() == Sk8::FE::eSk8HUDState_Sidekick && OptionsOpen())
                        OpenStartPopup(true);
                });
            }
            break;
        default:
            break;
    }
}

void OpenStartPopup(bool onToggle)
{
    Hub *hub = TheHub();
    const bool on = hub != NULL && hub->InfiniteRounds();
    Sk8::FE::sPopupInfo dialog;
    dialog.SetStyle(Sk8::FE::eSk8FEPopupStyle_Sidekick);
    dialog.SetTitle("ID_SIDEKICK_START_PRIVATE_GAME");
    dialog.SetDescription(on ? kStartBodyOn : kStartBodyOff);
    dialog.SetNumOptions(3);
    dialog.SetOption(kStartYes, "ID_COMMON_YES");
    dialog.SetOption(kStartNo, "ID_COMMON_NO");
    dialog.SetOption(kStartInfiniteRounds, on ? kInfiniteRoundsOn : kInfiniteRoundsOff);
    dialog.SetDefaultSelection(onToggle ? kStartInfiniteRounds : kStartNo);
    dialog.SetSelectCallBack(StartCallback);
    dialog.SetIsCancellable(false);
    TheFrontEndManager::Get().OpenPopup(&dialog);
}

} // namespace

int PauseRowCount()
{
    PauseRow rows[2];
    return PauseRows(rows);
}

const char *PauseRowText(int row)
{
    PauseRow which;
    if (!PauseRowAt(row, &which))
        return "#";
    return which == kRowEndChallenge ? kEndChallengeRow : kChallengeOptionsRow;
}

bool PauseRowEnabled(int row)
{
    PauseRow which;
    if (!PauseRowAt(row, &which))
        return false;
    return which == kRowEndChallenge || HasOptions();
}

bool PauseRowSelect(int row)
{
    PauseRow which;
    if (!PauseRowAt(row, &which))
        return false;
    if (which == kRowChallengeOptions)
        return HasOptions();
    OpenEndPopup(false);
    return false;
}

int ChallengeOptionCount()
{
    return OptionsOpen() ? 1 : 0;
}

const char *ChallengeOptionText(int row)
{
    Hub *hub = TheHub();
    if (row != 0 || hub == NULL || !OptionsOpen())
        return "#";
    return hub->InfiniteRounds() ? kInfiniteRoundsOn : kInfiniteRoundsOff;
}

void ChallengeOptionChange(int row, int dir)
{
    (void)dir;   // one option of two values: every step turns it
    Hub *hub = TheHub();
    if (row != 0 || hub == NULL || !OptionsOpen())
        return;
    hub->SetInfiniteRounds(!hub->InfiniteRounds());
}

bool PhoneStartEvent()
{
    if (!OptionsOpen())
        return false;
    OpenStartPopup(false);
    return true;
}

bool PhoneEndChallenge()
{
    if (!Host() || !SpotBattleInPlay())
        return false;
    OpenEndPopup(true);
    return true;
}

const char *PhoneTipText(const char *id)
{
    if (id == NULL || (strcmp(id, kTipIdUnranked) != 0 && strcmp(id, kTipIdRanked) != 0))
        return NULL;
    return Host() && SpotBattleInPlay() ? kEndTip : NULL;
}

} // namespace Sk8Online
