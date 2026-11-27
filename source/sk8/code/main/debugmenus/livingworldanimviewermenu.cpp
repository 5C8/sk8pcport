// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::cLivingWorldAnimViewerDebugMenu: debug menu of the living world animation viewer.

#include "livingworldanimviewermenu.h"
#include "livingworld/livingworldmanager.h"
#include "util/menu/menuitem/alphabetenum.h"
#include "sim/sim.h"

namespace Sk8 {
namespace LivingWorld {
/// \brief Builds the items; "Entity Type:" lists the pedestrian entity collections.
// 0x82C039C0
cLivingWorldAnimViewerDebugMenu::cLivingWorldAnimViewerDebugMenu()
    : TitleItem("LivingWorld Anim Viewer Menu"), SpaceItem(20),
      AnimViewer(eAnimViewerMenuCommand_AnimViewer, "LivingWorld Anim Viewer: ", 0),
      ResetSequence(eAnimViewerMenuCommand_ResetSequence, "Reset Sequence", 0),
      ForceSpawnCharacters(eAnimViewerMenuCommand_ForceSpawnCharacters, "Force Spawn Characters: ", 0)
{
    CharacterTypes.ClassKey = 0x60D703C77CAB1631ULL;  // attribute class and collection keys of the entity types
    CharacterTypes.NameKey = 0xBD8F02BA1986215AULL;
    CharacterTypes.DescendantKey = Attrib::StringToKey("pedestrians");  // only the pedestrian entities
    CharacterTypes.MenuID = eAnimViewerMenuCommand_CharacterType;
    CharacterTypes.NameString = "EntityType";
    CharacterTypes.LeafCollectionsOnly = false;

    XCORE_ASSERT(Sk8::MenuUtil::CreateCollectionEnumMenuItem( "Entity Type: ", this->CharacterTypes ));

    Setup();
}

#line 33
// 0x82BF9CD8
cLivingWorldAnimViewerDebugMenu::~cLivingWorldAnimViewerDebugMenu()
{
    Sk8::MenuUtil::DestroyCollectionEnumMenuItem(CharacterTypes);
}

/// \brief Refreshes the item labels and rebuilds the item list.
#line 38
// 0x82C00CF8
void cLivingWorldAnimViewerDebugMenu::Setup()
{
    remAllItems();

    SetViewerStateText();
    SetForceSpawnText();

    addItem(&TitleItem, -1);  // -1: append
    addItem(&SpaceItem, -1);

    addItem(&AnimViewer, -1);
    addItem(&ResetSequence, -1);
    addItem(CharacterTypes.EnumMenuItem, -1);
    addItem(&ForceSpawnCharacters, -1);
}

/// \brief Labels the viewer command with what choosing it does: "Start" or "Stop".
#line 54
// 0x82BF9DB0
void cLivingWorldAnimViewerDebugMenu::SetViewerStateText()
{
    cLivingWorldAnimViewer &animViewer = TheSimulation::Get().GetLivingWorldManager().GetLivingWorldAnimViewer();
    AnimViewer.setStateText(animViewer.IsViewerRunning() ? "Stop" : "Start");
}

/// \brief Labels the force spawn command with the current setting: "No" or "Yes".
#line 69
// 0x82BF9E70
void cLivingWorldAnimViewerDebugMenu::SetForceSpawnText()
{
    cLivingWorldAnimViewer &animViewer = TheSimulation::Get().GetLivingWorldManager().GetLivingWorldAnimViewer();
    ForceSpawnCharacters.setStateText(animViewer.IsForceSpawnCharacters() ? "Yes" : "No");
}

/**
  \brief Runs a command of the menu on the living world animation viewer.
  \param item  The item chosen (its ID is an eAnimViewerMenuCommand).
  \param arg   Unused.
  \return      MIR_ExitMenu after starting/stopping the viewer or resetting its sequence, else MIR_Null.
*/
#line 85
// 0x82BF9F30
tMIR cLivingWorldAnimViewerDebugMenu::onCommand(cMenuItem *item, int arg)
{
    tMIR result = MIR_Null;

    cLivingWorldAnimViewer &animViewer = TheSimulation::Get().GetLivingWorldManager().GetLivingWorldAnimViewer();


    switch (item->getID())
    {
        case eAnimViewerMenuCommand_AnimViewer:
        {
            animViewer.ToggleViewer();
            SetViewerStateText();
            result = MIR_ExitMenu;
            break;
        }

        case eAnimViewerMenuCommand_ResetSequence:
        {
            animViewer.ResetCurrentSequence();
            result = MIR_ExitMenu;
            break;
        }

        case eAnimViewerMenuCommand_CharacterType:
        {
            animViewer.ChangeEntity(CharacterTypes.CollectionKeyVector[CharacterTypes.EnumValue]);  // show the entity chosen
            break;
        }

        case eAnimViewerMenuCommand_ForceSpawnCharacters:
        {
            animViewer.ToggleForceSpawnCharacters();
            SetForceSpawnText();
            break;
        }
    }

    return result;
}

} // namespace LivingWorld
} // namespace Sk8
