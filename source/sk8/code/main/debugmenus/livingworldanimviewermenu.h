// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::cLivingWorldAnimViewerDebugMenu: the debug menu of the living world animation viewer.

#ifndef MAIN_DEBUGMENUS_LIVINGWORLDANIMVIEWERMENU_H
#define MAIN_DEBUGMENUS_LIVINGWORLDANIMVIEWERMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "util/menu/menu.h"
#include "util/menu/menuitem/command.h"
#include "util/menu/menuitem/null.h"
#include "util/menu/menuitem/space.h"
#include "util/menu/menuutil.h"

class cMenuItem;

namespace Sk8 {
namespace LivingWorld {

/// The "LivingWorld Anim Viewer Menu" (648 bytes): a command that starts or stops the living world animation viewer
/// ("LivingWorld Anim Viewer: Start/Stop"), "Reset Sequence", an "Entity Type:" choice among the pedestrian entities (the
/// viewer shows the chosen one) and a "Force Spawn Characters: No/Yes" toggle. onCommand forwards each to the
/// cLivingWorldAnimViewer of the living world manager; SetViewerStateText and SetForceSpawnText update the item labels.
class cLivingWorldAnimViewerDebugMenu : public cMenu
{
public:
    /// Ids of the commands of the menu.
    enum eAnimViewerMenuCommand
    {
        eAnimViewerMenuCommand_AnimViewer = 0,
        eAnimViewerMenuCommand_ResetSequence = 1,
        eAnimViewerMenuCommand_CharacterType = 2,
        eAnimViewerMenuCommand_ForceSpawnCharacters = 3,
    };

private:
    cNullMenuItem TitleItem;
    cSpaceMenuItem SpaceItem;
    cCommandMenuItem AnimViewer;
    cCommandMenuItem ResetSequence;
    Sk8::MenuUtil::tCollectionEnumMenuData CharacterTypes;
    cCommandMenuItem ForceSpawnCharacters;

public:
    cLivingWorldAnimViewerDebugMenu();

    virtual ~cLivingWorldAnimViewerDebugMenu();

    virtual tMIR onCommand(cMenuItem *item, int arg);

private:
    void Setup();

    void SetViewerStateText();

    void SetForceSpawnText();
};

} // namespace LivingWorld
} // namespace Sk8

#endif // MAIN_DEBUGMENUS_LIVINGWORLDANIMVIEWERMENU_H
