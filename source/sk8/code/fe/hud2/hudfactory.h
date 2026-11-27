// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::HUD::HUDFactory: creates the HUD components.

#ifndef FE_HUD2_HUDFACTORY_H
#define FE_HUD2_HUDFACTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "components/minimapiconmanager.h"
#include "fe/hud2/ihudcomponent.h"

namespace Sk8 {
namespace HUD {

class IHUDComponent;

/// Creates the HUD component of an eHUDComponent (test, mini map, timer or objective).
class HUDFactory
{
public:
    IHUDComponent *CreateHUDComponent(eHUDComponent hud);
};

} // namespace HUD
} // namespace Sk8

#endif // FE_HUD2_HUDFACTORY_H
