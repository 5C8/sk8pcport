// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_MainMenuOptions: back-end state of the main menu options screen.

#ifndef BE_BESTATES_MAIN_BESTATE_MAINMENUOPTIONS_H
#define BE_BESTATES_MAIN_BESTATE_MAINMENUOPTIONS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/options/bestate_optionsbase.h"

namespace Sk8 {

/// Back-end state of the options screen reached from the main menu (the OptionsBase settings with the
/// main menu's display setting items).
class BackEndState_MainMenuOptions : public BackEndState_OptionsBase
{
    static BackEndState_OptionsBase::eDisplayItem mDisplaySettingItems[6];

public:
    // 0x838EAF30
    BackEndState_MainMenuOptions()
    {
    }

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnUpdate(unsigned int dT);

    virtual bool ReceiveInput(int screenid, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    const char *GetPauseOptionText(int index) const;

    int GetNumPauseOptions() const;

    bool IsToggleOption(int index) const;

private:
    void ToggleOption();

#if defined(SK8_PC_SETTINGS)
    /// PC port: the PC row at index of the current page (the Display page has its own item list), or -1.
    int MainPcRow(int index) const;

    /// The number of this screen's own display items (mDisplaySettingItems up to eDisplayItem_None).
    static int NumDisplaySettingItems();
#endif

    static void OnlineGameSignOutCallback(int popupid, int index, void *pObject);
};

} // namespace Sk8

#endif // BE_BESTATES_MAIN_BESTATE_MAINMENUOPTIONS_H
