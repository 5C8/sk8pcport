// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE user plug-in elements: the registration of the game's ICE element descriptions and the names of two element
/// choice lists.

#ifndef ICE_RUNTIME_USER_PLUGINS_ICEUSERELEMENTS_H
#define ICE_RUNTIME_USER_PLUGINS_ICEUSERELEMENTS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace ICE {

/// Registers the ICEElementDesc descriptions of the game's ICE elements (light rig intensity, aperture, avatar eye and look,
/// bloom intensity, ...).
void RegisterElements();

} // namespace ICE

/// Fade colours: the choices of the fade colour element (ICEUserChannelFade fades the camera to one).
enum eICEFadeColor
{
    eICE_FADE_TO_BLACK = 0,
    eICE_FADE_TO_WHITE = 1,
    eICE_FADE_TO_RED = 2,
    eICE_FADE_TO_GREEN = 3,
    eICE_FADE_TO_BLUE = 4,
    eICE_NUM_FADE_COLORS = 5,
};

/// Camera shake types: the choices of the shake type element, one shake take each in the camera mover.
enum eICEShakeTypes
{
    eICE_SHAKE_DEFAULT = 0,
    eICE_SHAKE_JOG = 1,
    eICE_SHAKE_STILL = 2,
    eICE_SHAKE_WALKFAST = 3,
    eICE_SHAKE_WALKSLOW = 4,
    eICE_NUM_SHAKE_TYPES = 5,
};

/// Choices of the fade colour element: Black, White, Red, Green, Blue.
extern const char *ICEFadeColorNames[eICE_NUM_FADE_COLORS];
/// Choices of the shake type element: Default, Jog, Still, WalkFast, WalkSlow.
extern const char *ICEShakeTypeNames[eICE_NUM_SHAKE_TYPES];

#endif // ICE_RUNTIME_USER_PLUGINS_ICEUSERELEMENTS_H
