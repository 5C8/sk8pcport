// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Front-end back-end module: front-end settings and state (icons, language, HUD, current screen, FE/game transitions).

#ifndef BE_BE_FE_H
#define BE_BE_FE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be.h"
#include "be_online.h"

namespace Sk8 {
namespace BE {

/// Back-end module of the front end (BE_MODULE_FE): keeps, in one static block, the platform icon
/// override, language, HUD flag, Apt screen status, boot-flow flag and the front-end state, plus the
/// current screen's name, the session marker flag, the skate shop being visited and whether the
/// "no profile signed in" popup is open.
class FEBackEnd : public IBackEndModule
{
public:
    /// Where the game is in the moves between front end and game.
    enum eFE_STATE
    {
        eFE_STATE_NONE = 0,
        eFE_STATE_ENTER_FE = 1,
        eFE_STATE_IN_FE = 2,
        eFE_STATE_EXIT_FE = 3,
        eFE_STATE_ENTER_GAME = 4,
        eFE_STATE_IN_GAME = 5,
        eFE_STATE_EXIT_GAME = 6,
    };

    /// The module's front-end settings and state (FEBackEnd::Data).
    struct tFeData
    {
        eFEIconType mFEIconType;
        int mLanguageID;
        bool mHUDActive;
        eFEAptScreenState mScreenStatus;
        bool mBootFlowExecuted;
        FEBackEnd::eFE_STATE mFEState;
    };

private:
    static volatile FEBackEnd::tFeData Data;
    static const int FE_SCREEN_NAME_SIZE = 128;
    static char mCurrentScreen[FE_SCREEN_NAME_SIZE];
    static bool mSessionMarkerActive;
    static eFESkateShopTypes mSkateShopType;
    static bool mNoProfilePopupOpen;

public:
    // 0x838E4810
    FEBackEnd() : IBackEndModule(BE_MODULE_FE)
    {
    }

    // 0x838E48A8
    virtual ~FEBackEnd()
    {
    }

    virtual void Init();

    virtual void Purge();

    // 0x83834B98
    eFEIconType GetFEIconOverride()
    {
        return FEBackEnd::Data.mFEIconType;
    }

    // 0x83834B80
    const int GetLanguage()
    {
        return FEBackEnd::Data.mLanguageID;
    }

    // 0x838E5F50
    void SetFEIconOverride(eFEIconType type)
    {
        FEBackEnd::Data.mFEIconType = type;
    }

    // 0x838350F0
    void SetLanguage(const int langID)
    {
        FEBackEnd::Data.mLanguageID = langID;
    }

    // 0x838E5F70
    void SetHUDActive(const bool active)
    {
        FEBackEnd::Data.mHUDActive = active;
    }

    const int IsHUDActive();

    // 0x82C1CED8
    const bool IsBootFlowExecuted()
    {
        return FEBackEnd::Data.mBootFlowExecuted;
    }

    // 0x82C1CEF0
    void SetBootFlowExecuted(bool value)
    {
        FEBackEnd::Data.mBootFlowExecuted = value;
    }

    // 0x82A94688
    FEBackEnd::eFE_STATE GetFEState() const
    {
        return FEBackEnd::Data.mFEState;
    }

    // 0x829E7530
    void SetFEState(FEBackEnd::eFE_STATE state)
    {
        FEBackEnd::Data.mFEState = state;
    }

    void SetCurrentScreenName(const char *newCurrentScreen);

    char *GetCurrentScreenName();

    bool IsSessionMarkerActive();

    void SetSessionMarkerActive(bool flag);

    void SetAptScreenStatus(eFEAptScreenState status);

    eFEAptScreenState GetAptScreenStatus();

    void SetSkateShopType(eFESkateShopTypes type);

    eFESkateShopTypes GetSkateShopType();

    void OpenMainProfileSignedOutPopup();

    void OpenMainProfileSignedInPopup();

    // 0x82C1CF08
    bool GetIsNoProfilePopupOpen()
    {
        return FEBackEnd::mNoProfilePopupOpen;
    }

    void Reset();

private:
    static void MainProfileSignedOutCallback(int popupId, int buttonindex, void *pObject);
};

} // namespace BE
} // namespace Sk8

#endif // BE_BE_FE_H
