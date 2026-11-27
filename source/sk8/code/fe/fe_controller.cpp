// (c) Electronic Arts. All Rights Reserved.
/// \file
/// FEControllerManager: the front end's controller tracking (pad status, locked port, removed pads and the
/// controller-pulled popup) and the per-frame feed of pad input into the HUD and back-end states.

#include "fe_controller.h"

#include "fe.h"
#include "fe_popup.h"
#include "be/be_fe.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/common/bestate_popup.h"
#include "be/bestates/main/bestate_partyplay.h"
#include "fe/apt/aptinputintegration.h"
#include "fe/movieplayer/MoviePlayer.hpp"
#include "generated/eventsys/messages/cmsgcontrollerinserted.h"
#include "generated/eventsys/messages/cmsgcontrollerremoved.h"
#include "main/modules/gamemodule.h"
#include "main/pauseman.h"
#include "input/inputman.h"
#include "main/sk8appman.h"
#include "sim/nismanager.h"
#include "sim/sim.h"

/// Localizer label of the controller-pulled message ("reconnect controller %d"; the string id is unknown).
enum { kLocIdControllerPulled = 0xB667C3B4 };

/// Number of entries in Sk8::FE::AptInputIntegration::mPlatformButtonMap.
enum { kNumAptInputButtons = sizeof(Sk8::FE::AptInputIntegration::mPlatformButtonMap) / sizeof(Sk8::FE::AptInputIntegration::mPlatformButtonMap[0]) };

namespace Sk8 {
namespace FE {

/// The front-end manager singleton.
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The Apt integration singleton.
typedef SingletonHolder<AptIntegration, DynamicMemorySingletonTypeTraits<AptIntegration> > TheAptIntegration;
/// The back-end state manager singleton.
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;
/// The pause manager singleton.
typedef SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> > ThePauseMan;
/// The simulation singleton.
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

// 0x837FEB18
/**
  \brief Starts uninitialized with the cross button as accept and every port unlocked.
*/
FEControllerManager::FEControllerManager()
: mControllerRemoved(),
  mInitialized(false),
  mbUseCrossAccept(true),
  mNISRunning(false),
  mReceiveControllerRemoveMsgListener(),
  mReceiveControllerInsertMsgListener()
{
    Reset();
}

// 0x837FEBA0
/**
  \brief Unlocks the ports, forgets the popup and the removed pads and marks every pad absent.
*/
void FEControllerManager::Reset()
{
    mLockPort = -1;
    mControllerPort = -1;
    mLastControllerPort = -1;
    mPopupPulledHandle = -1;
    mControllerRemoved.clear();

    for (int i = 0; i < Sk8::Input::kNumInputs; ++i)
        mControllerStatus[i] = false;
}

// 0x837FEC38
/**
  \brief Destructor.
*/
FEControllerManager::~FEControllerManager()
{
    mControllerRemoved.clear();
}

// 0x837FEC88
/**
  \brief Listens (once) for the controller inserted and removed messages on the front-end broadcaster.
*/
void FEControllerManager::Initialize()
{
    if (mInitialized)
        return;

    mInitialized = true;
    FrontEndManager *fe = &TheFrontEndManager::Get();
    mReceiveControllerInsertMsgListener = fe->GetBroadcaster().AddHandler(this, &FEControllerManager::ReceiveControllerInsertMsg, 0);
    mReceiveControllerRemoveMsgListener = fe->GetBroadcaster().AddHandler(this, &FEControllerManager::ReceiveControllerRemoveMsg, 0);
}

// 0x837FED50
/**
  \brief Nothing to shut down.
*/
void FEControllerManager::Shutdown()
{
}

// 0x837FED58
/**
  \brief Registers each platform button's Apt name with its index as an ActionScript input enum.
*/
void FEControllerManager::RegisterAptInputEnums()
{
    char Scratch[32];
    AptIntegration *aptInt = &TheAptIntegration::Get();

    for (int i = 0; i < kNumAptInputButtons; ++i)
    {
        rw::core::stdc::Snprintf(Scratch, sizeof(Scratch), "%d", i);
        const char *pText = AptInputIntegration::mPlatformButtonMap[i].aptName;
        aptInt->CallFunction(eASCall_RegisterAptInputEnum, true, NULL, NULL, 2, pText, Scratch);
    }
}

// 0x837FEE08
/**
  \brief Feeds the platform buttons of every active pad (only the locked one while a port is locked) to the HUD,
  opens the debug menu on L3 in the front end and updates the controller-pulled popup.
  \param dT  Frame time (not used).
*/
void FEControllerManager::Update(unsigned int dT)
{
    FrontEndManager *fe = &TheFrontEndManager::Get();

    fe->GetHudManager().PrepareInput();


    for (int j = 0; j < Sk8::Input::kNumInputs; ++j)
    {
        if (mControllerPort < 0 || mControllerPort == j)
        {
            Sk8::Input::InputSK8 *pInput = Sk8::SK8App->GetSimInput(j);
            mControllerStatus[j] = pInput->IsActive();
            if (mControllerStatus[j])
            {
                for (int i = 0; i < kNumAptInputButtons; ++i)
                {
#line 127
                    XCORE_ASSERT(AptInputIntegration::mPlatformButtonMap[ i ].exclusiveGroup <= eExclusivityGroups_Count);

                    if (pInput->GetState(AptInputIntegration::mPlatformButtonMap[i].inputState))
                    {
                        mLastControllerPort = j;
                        fe->GetHudManager().ReceiveInput(-1, i, j);
                    }
                }

                const Sk8::BE::FEBackEnd *feBackEnd = (const Sk8::BE::FEBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE);
                Sk8::BE::FEBackEnd::eFE_STATE feState = feBackEnd->GetFEState();
                if (feState == Sk8::BE::FEBackEnd::eFE_STATE_IN_FE)
                {
                    if (pInput->GetState(Sk8::Input::kIS_AptLShift3))
                    {
                        Sk8::GameModule *mo = QueryModule<Sk8::GameModule>(Sk8::SK8App->GetActiveModule());
                        if (mo != NULL && !mo->IsDebugMenuActive())
                            mo->LoadDebugMenu();
                    }
                }
            }
        }
    }

    UpdateControllerPulledMessage();
}

// 0x837FF028
/**
  \brief Locks the front end to the port locked last, else to the port used last (if no port is locked yet).
*/
void FEControllerManager::LockControllerPort()
{
    if (mControllerPort == -1)
    {
        if (mLockPort == -1)
            mControllerPort = mLastControllerPort;
        else
            mControllerPort = mLockPort;
    }
}

// 0x837FF078
/**
  \brief Locks the front end to a port.
*/
void FEControllerManager::LockControllerPort(int port)
{
    mLastControllerPort = port;
    mControllerPort = port;
}

// 0x837FF0A0
/**
  \brief Unlocks the port, remembering it for the next LockControllerPort().
*/
void FEControllerManager::UnlockControllerPort()
{
    mLockPort = mControllerPort;
    mControllerPort = -1;
}

// 0x837FF0C8
/**
  \brief The locked port (-1 when none).
*/
int FEControllerManager::GetActivePlayerPort() const
{
    return mControllerPort;
}

// 0x837FF0D8
/**
  \brief Marks the pad present and takes it off the removed list.
*/
void FEControllerManager::ReceiveControllerInsertMsg(const cMsgControllerInserted &msg)
{
    mControllerStatus[msg.GetControllerIndex()] = true;

    eastl::list<int>::iterator controllerIterator;
    for (controllerIterator = mControllerRemoved.begin(); controllerIterator != mControllerRemoved.end(); ++controllerIterator)
    {
        if (*controllerIterator == msg.GetControllerIndex())
        {
            mControllerRemoved.erase(controllerIterator);
            return;
        }
    }
}

// 0x837FF1C0
/**
  \brief Marks the pad absent and puts it on the removed list if a human player uses it (in party play: always).
*/
void FEControllerManager::ReceiveControllerRemoveMsg(const cMsgControllerRemoved &msg)
{
    mControllerStatus[msg.GetControllerIndex()] = false;

    Sk8::BE::PlayersBackEnd *playerBackEnd = (Sk8::BE::PlayersBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS);
    int numPlayers = 0;
    Sk8::StateManagerBackEnd *be = &TheStateManagerBackEnd::Get();

    // In party play the players are counted by the party play state.
    if (!be->IsStackEmpty() && be->GetState() == eSk8HUDState_PartyPlay)
    {
        const Sk8::BackEndState_PartyPlay *be_pp = (const Sk8::BackEndState_PartyPlay *)be->GetBackEndState(eSk8HUDState_PartyPlay);
        numPlayers = be_pp->GetPlayerCount();
    }
    else
    {
        numPlayers = playerBackEnd->GetNumHumanPlayers();
    }

    for (int i = 0; i < numPlayers; ++i)
    {
        if (playerBackEnd->GetPlayerType(i) == Sk8::BE::PT_Human && playerBackEnd->GetPlayerControllerIndex(i) == msg.GetControllerIndex())
        {
            mControllerRemoved.push_back(msg.GetControllerIndex());
            return;
        }
        else if (be->GetState() == eSk8HUDState_PartyPlay)
        {
            mControllerRemoved.push_back(msg.GetControllerIndex());
            return;
        }
    }
}

// 0x837FF328
/**
  \brief Number of pads present.
*/
int FEControllerManager::GetControllerCount()
{
    int count = 0;
    for (int j = 0; j < Sk8::Input::kNumInputs; ++j)
    {
        if (mControllerStatus[j])
            ++count;
    }
    return count;
}

// 0x837FF388
/**
  \brief Closes the controller-pulled popup, unpauses and forgets the removed pads.
*/
void FEControllerManager::HideControllerPulledMessage()
{
    if (mPopupPulledHandle != -1)
    {
        FrontEndManager *fe = &TheFrontEndManager::Get();
        fe->ClosePopup(mPopupPulledHandle);
        mPopupPulledHandle = -1;
        ThePauseMan::Get().Pull(kPAUSE_STATE_CONTROLLERPULLED);
        mControllerRemoved.clear();
    }
}

// 0x837FF400
/**
  \brief Update callback of the controller-pulled popup: hidden while an NIS plays.
*/
void FEControllerManager::ControllerPullUpdate(int popupid, int index, void *pObject)
{
    if (SimulationSingleton::Get().GetNISManager().IsInNIS())
        TheFrontEndManager::Instance().ShowScreen(popupid, false);
    else
        TheFrontEndManager::Instance().ShowScreen(popupid, true);
}

// 0x837FF478
/**
  \brief Opens the controller-pulled popup for a pad (and pauses), or updates its text if it is open and active.
  \param index  Index of the removed pad (shown as index + 1).
*/
void FEControllerManager::ShowControllerPulledMessage(int index)
{
    char popupBuffer[256];

    if (mPopupPulledHandle == -1)
    {
        sPopupInfo popupInfo;
        popupInfo.SetTitle("ID_COMMON_WARNING_TITLE");
        EA::Localizer::LocalizerManager::FormatString(popupBuffer, kLocIdControllerPulled, index + 1);
        popupInfo.SetNumOptions(0);
        popupInfo.SetDescription(popupBuffer);
        popupInfo.SetUpdateCallBack(FEControllerManager::ControllerPullUpdate);

        FrontEndManager *fe = &TheFrontEndManager::Get();
        mPopupPulledHandle = fe->OpenPopup(&popupInfo);
        if (mPopupPulledHandle != -1)
            ThePauseMan::Get().Push(kPAUSE_STATE_CONTROLLERPULLED);
    }
    else
    {
        FrontEndManager *fe = &TheFrontEndManager::Instance();
        if (fe->GetActivePopup()->GetPopupId() == mPopupPulledHandle)
        {
            EA::Localizer::LocalizerManager::FormatString(popupBuffer, kLocIdControllerPulled, index + 1);
            fe->GetActivePopup()->SetDescription(popupBuffer);
            fe->GetActivePopup()->Refresh();
        }
    }
}

// 0x837FF5C8
/**
  \brief Shows the controller-pulled popup for the first removed pad while in game (not while paused without it,
  loading, in an NIS or a movie; always in party play), and hides it once no pad is missing.
*/
void FEControllerManager::UpdateControllerPulledMessage()
{
    if (mControllerRemoved.size() == 0)
    {
        HideControllerPulledMessage();
    }
    else
    {
        bool showError = true;
        const Sk8::BE::GameBackEnd *gameBackEnd = (const Sk8::BE::GameBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME);
        const Sk8::BE::FEBackEnd *feBackEnd = (const Sk8::BE::FEBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE);
        Sk8::BE::FEBackEnd::eFE_STATE feState = feBackEnd->GetFEState();
        Sk8::StateManagerBackEnd *be = &TheStateManagerBackEnd::Get();

        if (feState != Sk8::BE::FEBackEnd::eFE_STATE_IN_GAME)
            showError = false;

        if (be->IsPaused() && mPopupPulledHandle < 0)
            showError = false;
        if (be->GetState() == eSk8HUDState_LoadingController || be->GetState() == eSk8HUDState_LoadingQuick
            || be->GetState() == eSk8HUDState_LoadingTips)
            showError = false;
        if (gameBackEnd->GetGameState() != Sk8::BE::GameBackEnd::eGameState_In_Game)
            showError = false;
        if (mNISRunning)
            showError = false;
        if (SimulationSingleton::Get().GetNISManager().IsInNIS())
            showError = false;
        if (TheFrontEndManager::Get().GetMoviePlayer().GetMovieState() == FEMoviePlayer::eMovieState_Playing)
            showError = false;
        if (be->GetState() == eSk8HUDState_PartyPlay)
            showError = true;

        if (showError)
            ShowControllerPulledMessage(mControllerRemoved.front());
    }
}

// 0x837FF768
/**
  \brief Nothing to do on this platform.
*/
void FEControllerManager::UpdatePS3AcceptButton()
{
}

} // namespace FE
} // namespace Sk8
