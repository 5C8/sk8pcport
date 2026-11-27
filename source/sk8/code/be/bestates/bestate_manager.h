// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::StateManagerBackEnd: the stacks of back-end states (the front end's screens and HUD
/// states) and the popups shown over them.

#ifndef BE_BESTATES_BESTATE_MANAGER_H
#define BE_BESTATES_BESTATE_MANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "bestate_constants.h"
#include "EASTL/vector.h"           // (bestate_constants.h already leads to it)
#include "scaffold/util/singletonholder.h"
namespace Sk8 {

class BackEndState;

namespace FE {

struct sPopupInfo;

} // namespace FE

/**
  \brief Runs the back-end states: one BackEndState object per FE::eSk8HUDState (built by
         Initialize), arranged in two stacks, the screen stack and the HUD stack
         (gFEStateInfo[state].mbHUDStack says which a state belongs to), plus the popups.

  Push, pop and set requests are queued (mNextStateStack, mNextHUDStateStack) and carried out
  by ExecuteActions, from PostUpdate, which leaves and enters the states (UpdateOnLeave,
  UpdateOnEnter) and switches the front-end music (gFEStateInfo[state].mFEMusicState).
  PushState and SetState are ignored while SetDisablePushAndSet is on. The instance is held by
  SingletonHolder (DynamicMemorySingletonTypeTraits).
*/
class StateManagerBackEnd
{
public:
    StateManagerBackEnd();

    ~StateManagerBackEnd();

    /// Creates the back-end state of every eSk8HUDState.
    void Initialize();

    /// Destroys the back-end states.
    void Shutdown();

    /// \return  The state on top of the screen stack (asserts that there is one).
    FE::eSk8HUDState GetState();

    /// \return  The back-end state the player interacts with: the popup state while a popup
    ///          is open, else the top of the screen stack unless that is Idle, else the top of
    ///          the HUD stack (NULL when both stacks are empty).
    BackEndState *GetActiveState();

    /// \return  The state on top of the HUD stack (asserts that there is one).
    FE::eSk8HUDState GetHUDState();

    /// \return  Whether stateId (a screen-stack state) is in the screen stack.
    bool IsStateInStack(FE::eSk8HUDState stateId);

    // 0x82C32598
    bool IsStackEmpty() const { return mStateStack.size() == 0; }

    // 0x838367E0
    bool IsHUDStackEmpty() const { return mHUDStateStack.size() == 0; }

    /// Queue a request on the screen stack: replace the top state (with subState), push a
    /// state (with stateInfo: sub-state, keep the previous state (visible), user data), pop
    /// the top state or stateId, pop down to state. PopAllStates pops down to Idle at once.
    void SetState(FE::eSk8HUDState stateId, int subState);

    void PushState(FE::eSk8HUDState stateId);

    void PushState(FE::eSk8HUDState stateId, sBEStateInfo stateInfo);

    void PopState();

    void PopState(FE::eSk8HUDState stateId);

    void PopToState(FE::eSk8HUDState state);

    void PopAllStates();

    /// The same on the HUD stack (PopAllHUDStates empties it at once).
    bool IsHUDStateInStack(FE::eSk8HUDState stateId);

    void SetHUDState(FE::eSk8HUDState stateId, int subState);

    void PushHUDState(FE::eSk8HUDState stateId);

    void PushHUDState(FE::eSk8HUDState stateId, sBEStateInfo stateInfo);

    void PopHUDState();

    void PopHUDState(FE::eSk8HUDState stateId);

    void PopToHUDState(FE::eSk8HUDState state);

    void PopAllHUDStates();

    /// Updates the states in the stacks (their screens).
    void Update(unsigned int dT);

    // 0x838366F8
    /// Carries out the queued stack requests.
    void PostUpdate() { ExecuteActions(); }

    /// Lets the states on top of the stacks take input this frame.
    void PrepareInput();

    /// Passes a key to the popup while one is open; else (unless input is locked or the ICE
    /// editor runs) to the session marker, the pause menu and the backpack, then to the state
    /// on top of the screen stack (and to its screen when gFEStateInfo says so) and, when that
    /// is Idle, to the state on top of the HUD stack. Nothing while stack requests are queued.
    void ReceiveInput(int screenId, int keycode, int controller);

    /// \return  The back-end state object of state.
    BackEndState *GetBackEndState(FE::eSk8HUDState state);

    /// \return  The state whose object pState is (eSk8HUDState_Unknown if none).
    FE::eSk8HUDState GetBackEndState(BackEndState *pState);

    bool IsInputLocked();

    // 0x82C1AAA8
    void LockInput() { mInputLocked = true; }

    // 0x82C1AAB8
    void UnlockInput() { mInputLocked = false; }

    /// Copies pInfo into a new popup on top of the others and shows it (the popup state).
    /// \return  The popup's id.
    int OpenPopup(FE::sPopupInfo *pInfo);

    void ClosePopup(int Id);

    void CloseAllPopups();

    // 0x82BF2C10
    bool IsPopupActive() const { return mPopupList.size() != 0; }

    /// \return  Whether the state on top of the screen stack pauses the game
    ///          (gFEStateInfo[state].mbPause): never in online missions, always with an empty
    ///          screen stack.
    bool IsPaused() const;

    /// Switches the front-end music state (cMsgFEMusicStateChange to the presentation; from
    /// Loading to InGame the music player also takes the profile's or party play's music
    /// mode). eFEMusicState_Ignore and the current state change nothing.
    void ChangeFEMusicState(FE::eFEMusicState musicState);

    /// \return  Whether the pause menu may open now.
    bool CheckForPauseState();

    // 0x829B1AC0
    void SetDisableBackpackAndPauseMenu(bool disableBackpackAndPauseMenu) { mbDisableBackpackAndPauseMenu = disableBackpackAndPauseMenu; }

    // 0x82C1AAC8
    void SetDisablePushAndSet(bool disablePushAndSet) { mbDisablePushAndSet = disablePushAndSet; }

    /// The game module's session marker answers: the overlay shows the result.
    void OnTrySetSessionMarker(bool success);

    void OnTryUseSessionMarker(bool success);

    void SetSessionMarkerClosed();

private:
    /// Switches the music to the one of newState (gFEStateInfo).
    void ChangeFEMusicState(FE::eSk8HUDState newState);

    /// Carries out the queued requests on both stacks.
    void ExecuteActions();

    /// The requests, carried out on pStack.
    void ExecutePushState(eastl::vector<sStateStack, eastl::allocator> *pStack, FE::eSk8HUDState stateId, sBEStateInfo stateInfo);

    void ExecutePopState(eastl::vector<sStateStack, eastl::allocator> *pStack);

    void ExecutePopState(eastl::vector<sStateStack, eastl::allocator> *pStack, FE::eSk8HUDState state);

    void ExecuteSetState(eastl::vector<sStateStack, eastl::allocator> *pStack, FE::eSk8HUDState stateId, int subState);

    void ExecutePopToState(eastl::vector<sStateStack, eastl::allocator> *pStack, FE::eSk8HUDState state);

    /// Enters a state (shows the HUD as gFEStateInfo says, resets the rumble, ...) / leaves it
    /// (OnLeave, then its screen transitions towards targetstate or is removed, and a pausing
    /// state releases the front-end pause).
    void UpdateOnEnter(FE::eSk8HUDState currentstate);

    void UpdateOnLeave(FE::eSk8HUDState currentstate, FE::eSk8HUDState targetstate);

    /// Input the manager handles itself: the pause menu, the backpack, the session marker.
    /// \return  Whether keycode was used.
    bool CheckForOptions(int keycode);

    bool CheckForBackpack(int keycode);

    bool CheckForSessionMarker(int keycode);

    BackEndState *mBackEndStates[FE::eSk8HUDState_Max];   ///< By eSk8HUDState.
    bool mInputLocked;
    bool mbSessionMarkerUp;                                 ///< The session marker overlay shows.

    /// Gives the popup state the popup on top.
    void UpdatePopupList();

    void EnableSessionMarkerOverlay(bool bEnable);

    eastl::vector<sStateStack, eastl::allocator> mStateStack;          ///< The screen stack.
    eastl::vector<sStateStack, eastl::allocator> mNextStateStack;      ///< Its queued requests.
    eastl::vector<sStateStack, eastl::allocator> mHUDStateStack;       ///< The HUD stack.
    eastl::vector<sStateStack, eastl::allocator> mNextHUDStateStack;   ///< Its queued requests.
    FE::eFEMusicState mFEMusicState;
    eastl::vector<FE::sPopupInfo *, eastl::allocator> mPopupList;      ///< Open popups, last on top.

    /// Keep the state on top of the HUD stack / screen stack from taking input this frame.
    void DisableInputToHudForCurrentFrame();

    void DisableInputToScreenStackForCurrentFrame();

    /// Debug: tells the presentation's state list (cMsgAddDebugBEStateStack).
    void AddBEStateToDebugList(eastl::vector<sStateStack, eastl::allocator> *pStack, FE::eSk8HUDState stateId, int substate);

    bool mbIceShiftOn;                                      ///< The ICE shift key (keycode 7) is down.
    bool mbDisableBackpackAndPauseMenu;
    bool mbDisablePushAndSet;
};

/// What each state does: pause, chyron, transition, HUD, stack, music, input to ActionScript.
extern sFEStateInfo gFEStateInfo[FE::eSk8HUDState_Max];

/// The back-end state manager singleton, under the name the front end's assert text uses
/// (Sk8::TheBackEndStateManager; the holder's sName says "Sk8::BE::TheBackEndStateManager").
typedef SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> > TheBackEndStateManager;

} // namespace Sk8

#endif // BE_BESTATES_BESTATE_MANAGER_H
