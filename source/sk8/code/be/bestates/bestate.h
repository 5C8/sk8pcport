// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState: base class of the back-end (front-end screen and HUD) states.

#ifndef BE_BESTATES_BESTATE_H
#define BE_BESTATES_BESTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/fe_screens.h"

namespace Sk8 {
namespace FE {

// fe/fe_thumbnail.h defines these after its includes, some of which lead back here: declared ahead
// (MSVC forward-declared enums) so that this header compiles in either order.
enum eScreenState : int;
enum eSk8FEScreenState : int;
enum eSk8HUDState : int;

} // namespace FE

struct sBEStateInfo;

/// Base of the back-end states that StateManagerBackEnd stacks (one per FE::eSk8HUDState): hooks
/// for entering, updating and leaving the state and for input, the front-end screen the state
/// opens (OpenScreen/CloseScreen, with the screen's loaded/intro/outro callbacks) and the
/// callbacks of its menus. The default hooks do nothing.
class BackEndState
{
protected:
    unsigned int mCurrentTimer;
    int mScreenId;
    sBEStateInfo *mpBEStateInfo;
    FE::eScreenState mScreenState;
    FE::sScreenCallBack mScreenCallBack;
    const char *mScreenLayer;
    FE::eSk8FEScreenState mScreenType;
    bool mbScreenDestroy;
    bool mbAllowInput;

public:
    BackEndState();

    // 0x838EA9B0
    virtual ~BackEndState()
    {
    }

    // 0x838EA868
    virtual void Initialise()
    {
    }

    // 0x838EA870
    virtual void Shutdown()
    {
    }

    // 0x838EA9C8
    virtual void OnEnter()
    {
    }

    // 0x838EA9D0
    virtual void OnUpdate(unsigned int dT)
    {
    }

    // 0x838EA9E0
    virtual void OnLeave()
    {
    }

    virtual void Show(bool bEnable);

    // 0x838EA878
    virtual void OnGainFocus()
    {
    }

    // 0x838EA9E8
    virtual bool ReceiveInput(int ScreenId, int keycode, int controller)
    {
        return false;
    }

    // 0x838EAA00
    virtual void SetState(int state)
    {
    }

    // 0x838EA880
    virtual void SetInfo(sBEStateInfo *pInfo)
    {
        mpBEStateInfo = pInfo;
    }

    // 0x838EA898
    virtual void Refresh()
    {
    }

    virtual void OpenScreen(FE::eSk8FEScreenState screen, const char *pScreenType);

    virtual void CloseScreen(bool bForceDestroy);

    bool IsScreenReady();

    // 0x838EA8A0
    virtual void OnMenuSelect(int menuId, int index, const char *pItemText)
    {
    }

    // 0x838EA8B8
    virtual void OnMenuHilight(int menuId, int index, const char *pItemText)
    {
    }

    // 0x838EA8D0
    virtual bool OnMenuGetItemEnabled(int menuId, int index)
    {
        return true;
    }

    // 0x838EA8E8
    virtual bool OnMenuRefresh(int menuId)
    {
        return false;
    }

    // 0x838EA8F8
    virtual bool OnMenuGetItemCheckBoxEnabled(int menuId, int index)
    {
        return false;
    }

    // 0x838EA910
    virtual bool OnMenuGetItemCheckBoxState(int menuId, int index)
    {
        return false;
    }

    // 0x838EA928
    virtual void OnIntroDone()
    {
    }

    // 0x838EAA10
    virtual void OnLoaded()
    {
    }

    // 0x838EAA18
    virtual void OnOutroDone()
    {
    }

    // 0x838ECE60
    int GetScreenId()
    {
        return mScreenId;
    }

    // 0x838ECE50
    FE::eSk8FEScreenState GetScreenType()
    {
        return mScreenType;
    }

    void UpdateScreen();

    FE::eScreenState GetScreenState();

    void UpdateScreenTransition(FE::eSk8HUDState targetstate);

    void RemoveScreen();

    // 0x83834938
    void AllowInput(bool bEnable)
    {
        mbAllowInput = bEnable;
    }

    // 0x838ECE70
    bool IsInputAllowed()
    {
        return mbAllowInput;
    }

protected:
    void OnScreenReady(int screenId);

    void OnScreenLoaded(int screenId);

    void OnScreenOutroDone(int screenId);

    static void OnScreenLoadedCallBack(int screenId, void *pObject);

    static void OnScreenIntroCallBack(int screenId, void *pObject);

    static void OnScreenOutroCallBack(int screenId, void *pObject);

    bool IsTransitionScreen();
};

} // namespace Sk8

// The FE enums' definitions, for the files that include this header. Included after BackEndState:
// its includes lead (through the former global PDB type header) to the back-end states derived from it.
#include "fe/fe_thumbnail.h"

#endif // BE_BESTATES_BESTATE_H
