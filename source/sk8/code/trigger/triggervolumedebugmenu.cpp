// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cTriggerVolumeDebugMenu: the "Trigger Volume Menu" debug menu of the trigger volume console
/// variables. Compiled in the trigger volume bulk unit (triggervolume_lib) after
/// triggervolumemanager.cpp, triggervolumeutils.cpp and triggervolumeocttree.cpp, whose static
/// console variables it lists.
#include "triggervolumedebugmenu.h"

#include "triggervolumemanager.h"
#include "triggervolumetemporarygroup.h"
#include "main/debugmenus/consolevarmenu.h"
#include "sim/sim.h"

namespace Sk8 {

typedef SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > > TheSimulation;

const char *cTriggerVolumeDebugMenu::kTriggerVolumeSectionName = "Challenge_TriggerVolumes";

// 0x830981E8
cTriggerVolumeDebugMenu::cTriggerVolumeDebugMenu()
    : TitleItem("Trigger Volume Menu")
    , SpaceItem(20)
    , CharacterSubMenuItem(&CharacterSubMenu, "Character Attributes")
    , OctTreeSubMenuItem(&OctTreeSubMenu, "OctTree Attributes")
    , StandardGroupSubMenuItem(&StandardGroupSubMenu, "Standard Trigger Groups")
    , TemporaryGroupSubMenuItem(&TemporaryGroupSubMenu, "Temporary Trigger Groups")
{
    Setup();
}

/**
  \brief Deletes the console variable items the fixed submenus own.
*/
// 0x83093B68
cTriggerVolumeDebugMenu::~cTriggerVolumeDebugMenu()
{
    for (tMenuItemVector::iterator it = MenuItems.begin(); it != MenuItems.end(); ++it)
        delete *it;

    MenuItems.clear();
}

/**
  \brief Fills the menu: title, space and the four submenus.
*/
// 0x83098150
void cTriggerVolumeDebugMenu::Setup()
{
    remAllItems();
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    ConfigureCharacterSubMenu();
    ConfigureOctTreeSubMenu();
    ConfigureStandardGroupSubMenu();
    addItem(&TemporaryGroupSubMenuItem, -1);
}

/**
  \brief Adds the "Character Attributes" submenu: the character trigger capsule's size and the
         switch that draws it.
*/
// 0x83097D18
void cTriggerVolumeDebugMenu::ConfigureCharacterSubMenu()
{
    addItem(&CharacterSubMenuItem, -1);
    AddMenuItem(TriggerVolumeUtils::kTriggerVolumeCharacterHeight, CharacterSubMenu, MenuItems);
    AddMenuItem(TriggerVolumeUtils::kTriggerVolumeCharacterWidth, CharacterSubMenu, MenuItems);
    AddMenuItem(kShowCharacterTriggerVolume, CharacterSubMenu, MenuItems);
}

/**
  \brief Adds the "OctTree Attributes" submenu: the trigger tree's debug drawing and OBB test
         switches.
*/
// 0x83097DF8
void cTriggerVolumeDebugMenu::ConfigureOctTreeSubMenu()
{
    addItem(&OctTreeSubMenuItem, -1);
    AddMenuItem(kShowTriggerVolumeAABB, OctTreeSubMenu, MenuItems);
    AddMenuItem(kShowTriggerVolumeOBB, OctTreeSubMenu, MenuItems);
    AddMenuItem(kShowTriggerVolumeCollisionMesh, OctTreeSubMenu, MenuItems);
    AddMenuItem(kDoOBBTest, OctTreeSubMenu, MenuItems);
}

/**
  \brief Adds the "Standard Trigger Groups" submenu: the standard groups' draw switches.
*/
// 0x83097F08
void cTriggerVolumeDebugMenu::ConfigureStandardGroupSubMenu()
{
    addItem(&StandardGroupSubMenuItem, -1);
    AddMenuItem(kShowChallengeTriggerVolumes, StandardGroupSubMenu, MenuItems);
    AddMenuItem(kShowStairsTriggerVolumes, StandardGroupSubMenu, MenuItems);
    AddMenuItem(kShowCameraTriggerVolumes, StandardGroupSubMenu, MenuItems);
}

/**
  \brief Adds the "Temporary Trigger Groups" submenu (its items are made when it gains the focus).
*/
// 0x8308FB08
void cTriggerVolumeDebugMenu::ConfigureTemporaryGroupSubMenu()
{
    addItem(&TemporaryGroupSubMenuItem, -1);
}

// 0x83093CF0
cTriggerVolumeDebugMenu::cTemporaryGroupMenu::cTemporaryGroupMenu()
    : NoTemporaryGroups(0, "No Temporary Trigger Volume Groups", 0)
{
    NoTemporaryGroups.setStateText("");
}

// 0x83093220
cTriggerVolumeDebugMenu::cTemporaryGroupMenu::~cTemporaryGroupMenu()
{
    ClearMenuItems();
}

/**
  \brief Rebuilds the items, one per temporary group of the trigger volume manager (its render
         switch), or the "No Temporary Trigger Volume Groups" item.
  \param parent  The menu system.
*/
// 0x83096AB8
void cTriggerVolumeDebugMenu::cTemporaryGroupMenu::onGainFocus(cMenuSys *parent)
{
    cTriggerVolumeManager &triggerVolumeManager = TheSimulation::Get().GetTriggerVolumeManager();
    unsigned int groupCount = triggerVolumeManager.GetNumTemoraryGroups();

    remAllItems();
    ClearMenuItems();

    if (groupCount != 0)
    {
        for (unsigned int i = 0; i < groupCount; ++i)
            AddMenuItem(triggerVolumeManager.GetTemporaryGroup(i)->GetRenderConfigVar(), *this, TemporaryGroupMenuItems);

        cMenu::onGainFocus(parent);
    }
    else
    {
        addItem(&NoTemporaryGroups, -1);
        cMenu::onGainFocus(parent);
    }
}

/**
  \brief Deletes the console variable items of the temporary groups.
*/
// 0x83092328
void cTriggerVolumeDebugMenu::cTemporaryGroupMenu::ClearMenuItems()
{
    for (tMenuItemVector::iterator it = TemporaryGroupMenuItems.begin(); it != TemporaryGroupMenuItems.end(); ++it)
        delete *it;

    TemporaryGroupMenuItems.clear();
}

// 0x83096BF8
bool cTriggerVolumeDebugMenu::AddMenuItem(cVarRef &variable, cMenu &menu, eastl::fixed_vector<cMenuItem *,16,1,eastl::allocator> &itemVector)
{
    return AddMenuItem(*variable.GetTarget(), menu, itemVector);
}

/**
  \brief Makes a console variable item in a menu and records it.
  \param label       The console variable.
  \param menu        The menu.
  \param itemVector  Receives the item (its owner deletes it).
  \return            False if no item could be made for the variable.
*/
// 0x830963A0
bool cTriggerVolumeDebugMenu::AddMenuItem(tVarLabel &label, cMenu &menu, eastl::fixed_vector<cMenuItem *,16,1,eastl::allocator> &itemVector)
{
    cMenuItem *item = cConsoleVarMenu::CreateMenuItem(&label, &menu);

    if (item != NULL)
    {
        itemVector.push_back(item);
        return true;
    }

    return false;
}

} // namespace Sk8
