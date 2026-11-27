// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE user context: the game's ICE contexts and the channel and input tables of its camera runtime.

#ifndef ICE_RUNTIME_USER_PLUGINS_ICEUSERCONTEXT_H
#define ICE_RUNTIME_USER_PLUGINS_ICEUSERCONTEXT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iceuserinputdesc.h"

/// Ids of the game's ICE contexts (ICEContext::GetID), in the order RegisterContext creates them; the
/// game looks its camera groups up by these (TheICEContextManager.GetCameraGroup).
enum ICEContextIDs
{
    eICE_FMV = 0,
    eICE_MARKETING = 1,
    eICE_GENERIC = 2,
    eICE_NIS_FLYTHROUGH = 3,
    eICE_NIS_CHALLENGE = 4,
    eICE_NIS_SKATE = 5,
    eICE_NIS_SPOT = 6,
    eICE_NIS_PRO_INTRO = 7,
    eICE_NIS_PRO_CHALLENGE = 8,
    eICE_NIS_RIGHT_OF_PASSAGE = 9,
    eICE_NIS_TUTORIAL = 10,
    eICE_NIS_EXTRAS = 11,
};

namespace ICE {

// Creates the 12 ICEContexts of the game (FMV, Marketing, Generic, Debug and the NIS contexts Flythrough, Challenge,
// Skate, Spot, ProIntro, ProChallenge, RightOfPassage, Tutorial and Extras) and registers them with
// TheICEContextManager.
void RegisterContext();

} // namespace ICE

// Input descriptions of the ICE editor (6 entries of ICEInputDescription) and the names of the 34 ICE channels (MAIN,
// LENS, FOCUS, RAWFOCUS, SHAKE, TIME, TAG, OVERLAY, LETTERBOX, FADE, LIGHT_RIG, TONEMAP, MOTION_BLUR, BLOOM, NOISE,
// FISHEYE, FOG, NEAR_FAR, BRIGHTNESS, CONTRAST, GREYSCALE, SATURATE, TINT, POST_MODULATE, POST_QUANTISE,
// POST_BRIGHTNESS, CHARACTER_EFFECT_MASK, AUDIO_EFFECT, AUDIO_MUSIC, AUDIO_SPEECH, AUDIO_POST, FREEZE, ASSEMBLY,
// SHAKE_DATA).
extern ICEInputDescription ICEInputDescriptions[];
extern const char *ICEChannelNames[34];

#endif // ICE_RUNTIME_USER_PLUGINS_ICEUSERCONTEXT_H
