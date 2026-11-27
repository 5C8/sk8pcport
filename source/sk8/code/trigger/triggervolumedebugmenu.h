// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cTriggerVolumeDebugMenu: debug menu ("Trigger Volume Menu") of the trigger volume tuning variables.

#ifndef TRIGGER_TRIGGERVOLUMEDEBUGMENU_H
#define TRIGGER_TRIGGERVOLUMEDEBUGMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_vector.h"
#include "util/menu/menu.h"
#include "util/menu/menuitem/command.h"
#include "util/menu/menuitem/null.h"
#include "util/menu/menuitem/space.h"
#include "util/menu/menuitem/submenu.h"

class cMenuItem;
class cVarRef;
struct tVarLabel;

namespace Sk8 {

/// Debug menu ("Trigger Volume Menu") with one submenu per group of trigger volume variables of the
/// "Challenge_TriggerVolumes" section (character, oct tree, standard and temporary trigger groups);
/// AddMenuItem makes a console variable item (cConsoleVarMenu::CreateMenuItem) for a variable label or
/// reference and records it in an item vector (MenuItems for the fixed submenus).
class cTriggerVolumeDebugMenu : public cMenu
{
    typedef eastl::fixed_vector<cMenuItem *,16,1,eastl::allocator> tMenuItemVector;
public:
    /// Submenu of the temporary trigger groups: its items are rebuilt each time it gains the focus;
    /// with no temporary groups it shows the "No Temporary Trigger Volume Groups" item.
    class cTemporaryGroupMenu : public cMenu
    {
        cCommandMenuItem NoTemporaryGroups;
        eastl::fixed_vector<cMenuItem *,16,1,eastl::allocator> TemporaryGroupMenuItems;

    public:
        cTemporaryGroupMenu();

        virtual ~cTemporaryGroupMenu();

        virtual void onGainFocus(cMenuSys *parent);

    private:
        void ClearMenuItems();
    };

private:
    cNullMenuItem TitleItem;
    cSpaceMenuItem SpaceItem;
    cSubMenuItem CharacterSubMenuItem;
    cMenu CharacterSubMenu;
    cSubMenuItem OctTreeSubMenuItem;
    cMenu OctTreeSubMenu;
    cSubMenuItem StandardGroupSubMenuItem;
    cMenu StandardGroupSubMenu;
    cSubMenuItem TemporaryGroupSubMenuItem;
    cTriggerVolumeDebugMenu::cTemporaryGroupMenu TemporaryGroupSubMenu;
    eastl::fixed_vector<cMenuItem *,16,1,eastl::allocator> MenuItems;
    static const char *kTriggerVolumeSectionName;

public:
    cTriggerVolumeDebugMenu();

    virtual ~cTriggerVolumeDebugMenu();

private:
    void Setup();

    void ConfigureCharacterSubMenu();

    void ConfigureOctTreeSubMenu();

    void ConfigureStandardGroupSubMenu();

    void ConfigureTemporaryGroupSubMenu();

    static bool AddMenuItem(tVarLabel &label, cMenu &menu, eastl::fixed_vector<cMenuItem *,16,1,eastl::allocator> &itemVector);

    static bool AddMenuItem(cVarRef &variable, cMenu &menu, eastl::fixed_vector<cMenuItem *,16,1,eastl::allocator> &itemVector);
};

} // namespace Sk8

#endif // TRIGGER_TRIGGERVOLUMEDEBUGMENU_H
