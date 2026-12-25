// port/online/game/name.cpp - the online name from the game's own menus (docs/online/README.md, "Online name").
//
// A player signs in with a name of its own choice: the PC has no gamertag to take, and its user's name is nobody else's
// business. While online-config.json (hub/settings.h) holds none the server takes, the sign-in opens the game's own
// keyboard (the one a new skater's profile is named with) and waits for one; backing out does not sign in.
//
// The phone's Online page lists Quick Match, Unranked Quick Match, Custom Match, Community and News. Community is EA's
// shared media, which the PC has no service for: here it is Online Name, and opens the keyboard on the player's name. The
// server takes a new name outside a game; online-config.json keeps it.

#include "online_hooks.h"
#include "name.h"

#include "game/browser.h"
#include "hub/hub_internal.h"
#include "hub/settings.h"

#include "be/bestates/bestate_manager.h"
#include "be/bestates/virtualkeyboard/bestate_virtualkeyboard.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/flow/States/StateOnlineSignIn.h"
#include "main/sk8appman.h"
#include "net/NetUtil.h"
#include "sk8pc/log.h"

#include <string.h>

namespace Sk8Online {

namespace {

// The Online page's Community item, and what it shows instead.
const char kCommunityId[] = "ID_SIDEKICK_MENU_COMMUNITY";
const char kNameItem[] = "Online Name";
// The popups of a sign-in that failed (fe.cpp), and what they say when the server is of another version.
const char *const kSignInFailedIds[] = { "ID_ONLINE_SIGN_IN_FAILED_XBOX2", "ID_ONLINE_SIGN_IN_FAILED_PS3", "ID_ONLINE_SIGNIN_FAILED_EA_SERVER" };
const char kVersionText[] =
    "Game client does not match server version, please download the latest Skate 1 PC port from GitHub Releases.";
// The keyboard's titles (literal Apt text: the leading #).
const char kTitleEdit[] = "#ONLINE NAME";
const char kTitleSignIn[] = "#ENTER A NAME TO CONTINUE";
const char kTitleRefused[] = "#NICKNAME NOT PERMITTED";
const char kTitleInGame[] = "#LEAVE THE GAME TO RENAME";

int gSignInName = kSignInName_None;     // the sign-in's question
std::string gRefused;                   // the name the server closed the sign-in over, until the sign-in asks again
std::string gAsked;                     // the name the player asked the server for on the Online page

typedef void (*Accepted)(int screenId, const char *text);
typedef void (*Canceled)();

// The keyboard asked for, until it opens (NameUpdate): one that is closing has to be gone first, or its input stays locked.
struct
{
    bool wanted;
    const char *title;
    std::string name;
    Accepted accepted;
    Canceled canceled;
} gKeyboard = {};

void OpenKeyboard(const char *title, const std::string &name, Accepted accepted, Canceled canceled)
{
    gKeyboard.wanted = true;
    gKeyboard.title = title;
    gKeyboard.name = name;
    gKeyboard.accepted = accepted;
    gKeyboard.canceled = canceled;
    NameUpdate();
}

} // namespace

void NameUpdate()
{
    if (!gKeyboard.wanted)
        return;
    Sk8::StateManagerBackEnd &states = Sk8::TheBackEndStateManager::Instance();
    Sk8::BackEndState_VirtualKeyboard *keyboard =
        static_cast<Sk8::BackEndState_VirtualKeyboard *>(states.GetBackEndState(Sk8::FE::eSk8HUDState_VirtualKeyboard));
    if (states.IsStateInStack(Sk8::FE::eSk8HUDState_VirtualKeyboard) || keyboard->GetScreenState() != Sk8::FE::eScreenState_None)
        return;
    gKeyboard.wanted = false;
    // The keyboard's length counts the terminator.
    keyboard->SetData(gKeyboard.title, gKeyboard.name.c_str(), gKeyboard.accepted, gKeyboard.canceled,
                      Sk8::BackEndState_VirtualKeyboard::eVKBMask_OnlineName, kNameCharacters + 1, Sk8::FE::eSk8FEPopup_Unknown);
    Sk8::sBEStateInfo info;
    info.mbKeepPrevious = true;
    states.PushState(Sk8::FE::eSk8HUDState_VirtualKeyboard, info);
}

namespace {

void EditCanceled()
{
}

void EditAccepted(int, const char *text)
{
    const std::string name = TrimName(text);
    if (!ValidName(name))
    {
        OpenKeyboard(kTitleRefused, name, EditAccepted, EditCanceled);
        return;
    }
    Hub *hub = TheHub();
    if (hub != NULL && hub->Game() != NULL)
    {
        OpenKeyboard(kTitleInGame, name, EditAccepted, EditCanceled);
        return;
    }
    gAsked = name;
    if (hub == NULL || !hub->Rename(name))
        sk8pc::Logf("[online] online name %s not set: not signed in\n", name.c_str());
}

void SignInCanceled()
{
    sk8pc::Logf("[online] no online name chosen: not signing in\n");
    gSignInName = kSignInName_Declined;
}

void SignInAccepted(int, const char *text)
{
    const std::string name = TrimName(text);
    if (!ValidName(name))
    {
        OpenKeyboard(kTitleRefused, name, SignInAccepted, SignInCanceled);
        return;
    }
    sk8pc::Logf("[online] online name chosen: %s\n", name.c_str());
    SetOnlineSetting(kSettingNickname, name);
    gSignInName = kSignInName_Given;
}

} // namespace

const char *MenuText(const char *id, unsigned int colour)
{
    if (id == NULL || !Enabled())
        return NULL;
    if (strcmp(id, kCommunityId) == 0)
        return kNameItem;
    for (const char *failed : kSignInFailedIds)
    {
        if (strcmp(id, failed) == 0)
            return TheHub() != NULL && TheHub()->VersionRefused() ? kVersionText : NULL;
    }
    if (const char *text = BrowserText(id, colour))
        return text;
    // The phone's online page tip while the host's Spot Battle plays: End Challenge (game/options.cpp).
    return PhoneTipText(id);
}

bool EditName()
{
    if (!Enabled())
        return false;
    Hub *hub = TheHub();
    OpenKeyboard(kTitleEdit, hub != NULL && hub->LocalUser() != NULL ? hub->LocalUser()->GetUsername() : OnlineName(), EditAccepted, EditCanceled);
    return true;
}

bool AskSignInName(bool silent)
{
    gSignInName = kSignInName_None;
    if (!Enabled() || !OnlineName().empty())
        return false;
    if (silent)
    {
        gRefused.clear();
        SignInCanceled();
        return true;
    }
    gSignInName = kSignInName_Asking;
    OpenKeyboard(gRefused.empty() ? kTitleSignIn : kTitleRefused, gRefused, SignInAccepted, SignInCanceled);
    gRefused.clear();
    return true;
}

int SignInName()
{
    return gSignInName;
}

bool SignInNameRefused()
{
    return !gRefused.empty();
}

void NameRefusedAtSignIn()
{
    gRefused = OnlineName();
    sk8pc::Logf("[online] the server does not take the online name %s\n", gRefused.c_str());
    SetOnlineSetting(kSettingNickname, "");
}

void NameAnswered(bool accepted, const char *name)
{
    if (accepted)
        return;
    Hub *hub = TheHub();
    OpenKeyboard(hub != NULL && hub->Game() != NULL ? kTitleInGame : kTitleRefused, gAsked.empty() ? std::string(name) : gAsked, EditAccepted, EditCanceled);
}

} // namespace Sk8Online

namespace Sk8 {
namespace Flow {

/**
  \brief The sign-in's name, before the sign-in looks at its connection (ConnectToPlasma's update): waits for the keyboard,
         connects once a name is given, ends without one, and asks again for a name the server refused.
  \return  True when the sign-in has nothing else to do this update.
*/
bool StateOnlineSignIn::WaitForName()
{
    Sk8Online::NameUpdate();
    switch (Sk8Online::SignInName())
    {
        case Sk8Online::kSignInName_Asking:
            return true;

        case Sk8Online::kSignInName_Given:
            TransitionTo(&StateOnlineSignIn::ConnectToPlasma);
            return true;

        case Sk8Online::kSignInName_Declined:
            // The main menu waits for the sign-in or for word that it failed (StateMainMenu::SignInState).
            if (Net::IsInMainMenu())
                SK8App->GetFlowMan().SendMessage(new (kMemCategory_System, "FlowMessage", 0) StateMessage_SignInFailedCallback());
            TransitionToExit();
            return true;

        default:
            break;
    }
    if (mConnectionFailed && Sk8Online::SignInNameRefused())
    {
        mConnectionFailed = false;
        mConnectionError = 0;
        TransitionTo(&StateOnlineSignIn::ConnectToPlasma);
        return true;
    }
    return false;
}

} // namespace Flow
} // namespace Sk8
