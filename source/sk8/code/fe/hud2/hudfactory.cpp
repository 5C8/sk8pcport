// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::HUD::HUDFactory: creates the HUD2 components (test, mini map, timer, objective) for HUDManager2.

#include "hudfactory.h"

#include "fe/hud2/components/minimap.h"
#include "fe/hud2/components/objectivehud.h"
#include "fe/hud2/components/testcomponent.h"
#include "fe/hud2/components/timerhud.h"

namespace Sk8 {
namespace HUD {

// 0x83829120
/**
  \brief Creates the HUD component of a type.
  \param hud  The component to create.
  \return     The new component (front-end memory), or NULL for an unknown type.
*/
IHUDComponent *HUDFactory::CreateHUDComponent(eHUDComponent hud)
{
    // Every case returns; the dead branches of the breaks after the returns are in the binary.
    switch (hud)
    {
        case eHUDComponent_Test:
            return new (kMemCategory_FE, "hud_component", EA::Allocator::MEM_PERM) TestComponent();
            break;

        case eHUDComponent_MiniMap:
            return new (kMemCategory_FE, "hud_component", EA::Allocator::MEM_PERM) MiniMap();
            break;

        case eHUDComponent_Timer:
            return new (kMemCategory_FE, "hud_component", EA::Allocator::MEM_PERM) TimerHUD();
            break;

        case eHUDComponent_Objective:
            return new (kMemCategory_FE, "hud_component", EA::Allocator::MEM_PERM) ObjectiveHUD();
            break;

        default:
            return NULL;
    }
}

} // namespace HUD
} // namespace Sk8
