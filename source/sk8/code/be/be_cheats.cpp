// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::CheatsBackEnd: the cheats back-end module and its cheat table.
///
/// In the shipped build the module is stubbed out: no cheat can be activated or counted, and
/// the category queries return empty ranges.

#include "be_cheats.h"

#include <stddef.h>

namespace Sk8 {
namespace BE {

// The cheat table: item, category, locked text, unlocked text (pro skaters: the skater's name)
// and description string IDs; none activated or unlocked.
CheatsBackEnd::tCheatInfo CheatsBackEnd::mCheatInfo[44] = {
    { CheatsBackEnd::eCheatItem_ProSkater01, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER01", "ID_COMMON_ALEX_CHALMERS", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater02, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER02", "ID_COMMON_ALI_BOULALA", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater03, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER03", "ID_COMMON_CHRIS_COLE", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater04, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER04", "ID_COMMON_CHRIS_HASLAM", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater05, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER05", "ID_COMMON_COLIN_MACKAY", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater06, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER06", "ID_COMMON_DANNY_WAY", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater07, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER07", "ID_COMMON_DENNIS_BUSENTIZ", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater08, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER08", "ID_COMMON_JASON_DILL", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater09, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER09", "ID_COMMON_JERRY_HSU", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater10, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER10", "ID_COMMON_JOHN_RATTRAY", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater11, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER11", "ID_COMMON_GONZ", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater12, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER12", "ID_COMMON_MIKE_CARROLL", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater13, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER13", "ID_COMMON_PAT_DUFFY", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater14, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER14", "ID_COMMON_PAUL_RODRIGUEZ", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater15, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER15", "ID_COMMON_PJ_LADD", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater16, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER16", "ID_COMMON_ROB_DYRDEK", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater17, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER17", "ID_COMMON_RYAN_GALLANT", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater18, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER18", "ID_COMMON_RYAN_SMITH", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_ProSkater19, CheatsBackEnd::eCheatsCategory_ProSkaters, "ID_CHEAT_PROSKATER19", "ID_COMMON_TERRY_KENNEDY", "NO_DESC", false, false },
    { CheatsBackEnd::eCheatItem_World_BackPainPandemic, CheatsBackEnd::eCheatsCategory_World, "ID_CHEAT_BACKPAINPANDEMIC", NULL, "ID_CHEAT_BACKPAINPANDEMIC_DESC", false, false },
    { CheatsBackEnd::eCheatItem_World_RoadRage, CheatsBackEnd::eCheatsCategory_World, "ID_CHEAT_ROADRAGE", NULL, "ID_CHEAT_ROADRAGE_DESC", false, false },
    { CheatsBackEnd::eCheatItem_World_PlanetOfSkaters, CheatsBackEnd::eCheatsCategory_World, "ID_CHEAT_PLANETOFSKATERS", NULL, "ID_CHEAT_PLANETOFSKATERS_DESC", false, false },
    { CheatsBackEnd::eCheatItem_World_Mental, CheatsBackEnd::eCheatsCategory_World, "ID_CHEAT_MENTAL", NULL, "ID_CHEAT_MENTAL_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_SlowMotion, CheatsBackEnd::eCheatsCategory_Skating, "ID_CHEAT_SLOWMOTION", NULL, "ID_CHEAT_SLOWMOTION_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_Celebration, CheatsBackEnd::eCheatsCategory_Skating, "ID_CHEAT_CELEBRATION", NULL, "ID_CHEAT_CELEBRATION_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_WipeOutButton, CheatsBackEnd::eCheatsCategory_Skating, "ID_CHEAT_WIPEOUTBUTTON", NULL, "ID_CHEAT_WIPEOUTBUTTON_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_FloatingFreezeFrame, CheatsBackEnd::eCheatsCategory_Skating, "ID_CHEAT_FLOATINGFREEZEFRAME", NULL, "ID_CHEAT_FLOATINGFREEZEFRAME_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_OnYourOwn, CheatsBackEnd::eCheatsCategory_Skating, "ID_CHEAT_ONYOUROWN", NULL, "ID_CHEAT_ONYOUROWN_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_RawSlide, CheatsBackEnd::eCheatsCategory_Skating, "ID_CHEAT_RAWSLIDE", NULL, "ID_CHEAT_RAWSLIDE_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_Camera1, CheatsBackEnd::eCheatsCategory_Camera, "ID_CHEAT_CAMERA1", NULL, "ID_CHEAT_CAMERA1_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_Camera2, CheatsBackEnd::eCheatsCategory_Camera, "ID_CHEAT_CAMERA2", NULL, "ID_CHEAT_CAMERA2_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_Camera3, CheatsBackEnd::eCheatsCategory_Camera, "ID_CHEAT_CAMERA3", NULL, "ID_CHEAT_CAMERA3_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_Camera4, CheatsBackEnd::eCheatsCategory_Camera, "ID_CHEAT_CAMERA4", NULL, "ID_CHEAT_CAMERA4_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_Camera5, CheatsBackEnd::eCheatsCategory_Camera, "ID_CHEAT_CAMERA5", NULL, "ID_CHEAT_CAMERA5_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_InvisibleBoard, CheatsBackEnd::eCheatsCategory_Character, "ID_CHEAT_INVISIBLEBOARD", NULL, "ID_CHEAT_INVISIBLEBOARD_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_BlueBoxMan, CheatsBackEnd::eCheatsCategory_Character, "ID_CHEAT_BLUEBOXMAN", NULL, "ID_CHEAT_BLUEBOXMAN_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_BigHeadMode, CheatsBackEnd::eCheatsCategory_Character, "ID_CHEAT_BIGHEADMODE", NULL, "ID_CHEAT_BIGHEADMODE_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_SpecialCharacter1, CheatsBackEnd::eCheatsCategory_Character, "ID_CHEAT_SPECIALCHARACTER1", NULL, "ID_CHEAT_SPECIALCHARACTER1_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_SpecialCharacter2, CheatsBackEnd::eCheatsCategory_Character, "ID_CHEAT_SPECIALCHARACTER2", NULL, "ID_CHEAT_SPECIALCHARACTER2_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_SpecialCharacter3, CheatsBackEnd::eCheatsCategory_Character, "ID_CHEAT_SPECIALCHARACTER3", NULL, "ID_CHEAT_SPECIALCHARACTER3_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_ScreamingRails, CheatsBackEnd::eCheatsCategory_Audio, "ID_CHEAT_SCREAMINGRAILS", NULL, "ID_CHEAT_SCREAMINGRAILS_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_Clowned, CheatsBackEnd::eCheatsCategory_Audio, "ID_CHEAT_CLOWNED", NULL, "ID_CHEAT_CLOWNED_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_FreeSkateScoring, CheatsBackEnd::eCheatsCategory_GamePlay, "ID_CHEAT_FREESKATESCORING", NULL, "ID_CHEAT_FREESKATESCORING_DESC", false, false },
    { CheatsBackEnd::eCheatItem_Skating_NoHUD, CheatsBackEnd::eCheatsCategory_GamePlay, "ID_CHEAT_NOHUD", NULL, "ID_CHEAT_NOHUD_DESC", false, false }
};

// 0x8385D600
CheatsBackEnd::CheatsBackEnd()
    : IBackEndModule(BE_MODULE_CHEATS)
{
}

// 0x8385D640
void CheatsBackEnd::Init()
{
}

// 0x8385D648
void CheatsBackEnd::Purge()
{
}

// 0x8385D650
bool CheatsBackEnd::AreThereCheatsActivated() const
{
    return false;
}

// 0x8385D660
void CheatsBackEnd::ActivateCheat(CheatsBackEnd::eCheatItem item)
{
}

// 0x8385D670
void CheatsBackEnd::DeactivateAllCheats()
{
}

// 0x8385D678
CheatsBackEnd::eCheatItem CheatsBackEnd::GetFirstItem(CheatsBackEnd::eCheatsCategory category) const
{
    return eCheatItem_Total;
}

// 0x8385D688
int CheatsBackEnd::GetItemCount(CheatsBackEnd::eCheatsCategory category) const
{
    return 0;
}

// 0x8385D698
int CheatsBackEnd::GetUnlockCount(CheatsBackEnd::eCheatsCategory category) const
{
    return 0;
}

// 0x8385D6A8
int CheatsBackEnd::GetUnlockCount() const
{
    return 0;
}

} // namespace BE
} // namespace Sk8
