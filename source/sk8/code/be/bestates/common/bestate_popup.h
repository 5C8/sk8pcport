// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Popup: back-end state that shows a front-end popup.

#ifndef BE_BESTATES_COMMON_BESTATE_POPUP_H
#define BE_BESTATES_COMMON_BESTATE_POPUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {
namespace FE {

struct sPopupInfo;

} // namespace FE

/// Back-end state that shows a front-end popup (title, description and options of a FE::sPopupInfo) on
/// the Sk8 popup screen, or on the Sidekick popup screen for the other popup styles; the getters give the
/// screens the popup data and OnMenuSelect handles the chosen option.
class BackEndState_Popup : public BackEndState
{
    FE::sPopupInfo *mPopupInfo;
    unsigned int mElapsedTime;
    int mSk8PopupScreenId;
    int mSidekickPopupScreenId;

public:
    BackEndState_Popup();

    virtual ~BackEndState_Popup();

    virtual void Initialise();

    virtual void Shutdown();

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual void Refresh();

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    const char *GetTitle();

    void SetDescription(char *pDescription);

    const char *GetDescription();

    unsigned char GetNumOptions();

    int GetDefaultSelection();

    const char *GetOption(int index);

    int GetPopupId();

    void SetPopupInfo(FE::sPopupInfo *pPopupInfo);

    bool GetIsPopupCancelable();

private:
    static void loadCallback(int, void *);
};

} // namespace Sk8

#endif // BE_BESTATES_COMMON_BESTATE_POPUP_H
