// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE user plug-in elements: the descriptions of the game's ICE elements and the names of the fade
/// colour and shake type choices.

#include "iceuserelements.h"

#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/iceelementmanager.h"
#include "ICE/runtime/common/icemath.h"

const char *ICEFadeColorNames[eICE_NUM_FADE_COLORS] = { "Black", "White", "Red", "Green", "Blue" };
const char *ICEShakeTypeNames[eICE_NUM_SHAKE_TYPES] = { "Default", "Jog", "Still", "WalkFast", "WalkSlow" };

namespace ICE {

/**
  \brief Registers the description of every ICE element with TheICEElementManager: tag, display name,
         channel, key or interval storage, data type and bits, default/minimum/maximum value, the
         cubic/linear switch and tangent scale elements (ICE_INVALID_ELEMENT for none), and the
         editor's input type, buttons, change speed/acceleration/deceleration and value names.
*/
// 0x839535F0
void RegisterElements()
{
    TheICEElementManager.RegisterElementDesc(eICE_KEY_APERTURE,
        new ICEElementDesc("APERTURE", "Aperture", eICE_CHANNEL_FOCUS, eICE_KEY, eICE_UINT, 6, 37, 0, 37,
                           eICE_INTERVAL_CUBIC_FOCUS, eICE_KEY_TANGENT_FOCUS,
                           eICE_INPUT_DISCREET, ICE::ICE_ACTION_UP, ICE::ICE_ACTION_DOWN, 4.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_AVATAR_EYE,
        new ICEElementDesc("AVATAR_EYE", "Avatar Eye", eICE_CHANNEL_MAIN, eICE_INTERVAL, eICE_UINT, 5, 0, 0, 31,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_AVATAR_LOOK,
        new ICEElementDesc("AVATAR_LOOK", "Avatar Look", eICE_CHANNEL_MAIN, eICE_INTERVAL, eICE_UINT, 5, 0, 0, 31,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_BLOOM_INTENSITY,
        new ICEElementDesc("BLOOM_INTENSITY", "Bloom Intensity", eICE_CHANNEL_BLOOM, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_BLOOM_THRESHOLD,
        new ICEElementDesc("BLOOM_THRESHOLD", "Bloom Threshold", eICE_CHANNEL_BLOOM, eICE_KEY, eICE_FIXED, 8, 0.9f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_BLUR_FALLOFF,
        new ICEElementDesc("BLUR_FALLOFF", "Blur Falloff", eICE_CHANNEL_RAWFOCUS, eICE_KEY, eICE_FIXED, 7, 0.0f, 0.0f, 1.0f,
                           eICE_INTERVAL_CUBIC_RAWFOCUS, eICE_KEY_TANGENT_RAWFOCUS,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_UP, ICE::ICE_ACTION_DOWN, 0.2f, 0.02f, 0.2f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_BLUR_INTENSITY,
        new ICEElementDesc("BLUR_INTENSITY", "Blur Intensity", eICE_CHANNEL_RAWFOCUS, eICE_KEY, eICE_FIXED, 7, 0.0f, 0.0f, 1.0f,
                           eICE_INTERVAL_CUBIC_RAWFOCUS, eICE_KEY_TANGENT_RAWFOCUS,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_RIGHT, ICE::ICE_ACTION_LEFT, 0.2f, 0.02f, 0.2f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_BRIGHTNESS_FAR,
        new ICEElementDesc("BRIGHTNESS_FAR", "Brightness far", eICE_CHANNEL_BRIGHTNESS, eICE_KEY, eICE_FIXED, 8, 0.0f, -1.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_BRIGHTNESS_NEAR,
        new ICEElementDesc("BRIGHTNESS_NEAR", "Brightness near", eICE_CHANNEL_BRIGHTNESS, eICE_KEY, eICE_FIXED, 8, 0.0f, -1.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_PLAYER_SPACE_BUNGEE,
        new ICEElementDesc("PLAYER_SPACE_BUNGEE", "Player Space Bungee", eICE_CHANNEL_MAIN, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_PLAYER_SPACE_LAG,
        new ICEElementDesc("PLAYER_SPACE_LAG", "Player Space Lag", eICE_CHANNEL_MAIN, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_PLAYER_SPACE_LOCK_TO_RENDER_OBJECT,
        new ICEElementDesc("PLAYER_SPACE_LOCK_TO_RENDER_OBJECT", "Lock To Render Object", eICE_CHANNEL_MAIN, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_CLIPPING_FAR,
        new ICEElementDesc("CLIPPING_FAR", "Far Clip", eICE_CHANNEL_LENS, eICE_KEY, eICE_FIXED, 12, 0.05f, 0.05f, 1e+02f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 2.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_CLIPPING_NEAR,
        new ICEElementDesc("CLIPPING_NEAR", "Near Clip", eICE_CHANNEL_LENS, eICE_KEY, eICE_FIXED, 12, 0.05f, 0.05f, 1e+02f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 2.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_AVOID_DYNAMIC_OBJECTS,
        new ICEElementDesc("AVOID_DYNAMIC_OBJECTS", "Avoid Dynamic Objects", eICE_CHANNEL_MAIN, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_AVOID_STATIC_OBJECTS,
        new ICEElementDesc("AVOID_STATIC_OBJECTS", "Avoid Static Objects", eICE_CHANNEL_MAIN, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_CONTAINS_SUBTAKE,
        new ICEElementDesc("CONTAINS_SUBTAKE", "Contains Subtake", eICE_CHANNEL_ASSEMBLY, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_CONTRAST_FAR,
        new ICEElementDesc("CONTRAST_FAR", "Contrast far", eICE_CHANNEL_CONTRAST, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 5e+01f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 1.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_CONTRAST_FAR_MIDPOINT,
        new ICEElementDesc("CONTRAST_FAR_MIDPOINT", "Contrast far midpoint", eICE_CHANNEL_CONTRAST, eICE_KEY, eICE_FIXED, 8, 0.5f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_RIGHT, ICE::ICE_ACTION_LEFTSTICK_LEFT, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_CONTRAST_NEAR,
        new ICEElementDesc("CONTRAST_NEAR", "Contrast near", eICE_CHANNEL_CONTRAST, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 5e+01f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 1.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_CONTRAST_NEAR_MIDPOINT,
        new ICEElementDesc("CONTRAST_NEAR_MIDPOINT", "Contrast near midpoint", eICE_CHANNEL_CONTRAST, eICE_KEY, eICE_FIXED, 8, 0.5f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_RIGHT, ICE::ICE_ACTION_RIGHTSTICK_LEFT, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_CUBIC_EYE,
        new ICEElementDesc("CUBIC_EYE", "Cubic Eye", eICE_CHANNEL_MAIN, eICE_INTERVAL, eICE_UINT, 1, 1, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_CUBIC_FOCUS,
        new ICEElementDesc("CUBIC_FOCUS", "Cubic Focus", eICE_CHANNEL_FOCUS, eICE_INTERVAL, eICE_UINT, 1, 1, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_CUBIC_LENS,
        new ICEElementDesc("CUBIC_LENS", "Cubic Lens", eICE_CHANNEL_LENS, eICE_INTERVAL, eICE_UINT, 1, 1, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_CUBIC_LOOK,
        new ICEElementDesc("CUBIC_LOOK", "Cubic Look", eICE_CHANNEL_MAIN, eICE_INTERVAL, eICE_UINT, 1, 1, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_CUBIC_RAWFOCUS,
        new ICEElementDesc("CUBIC_RAWFOCUS", "Cubic Focus", eICE_CHANNEL_RAWFOCUS, eICE_INTERVAL, eICE_UINT, 1, 1, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_DUTCH,
        new ICEElementDesc("DUTCH", "Dutch", eICE_CHANNEL_MAIN, eICE_KEY, eICE_FIXED, 10, 0.0f, -0.25f, 0.25f,
                           eICE_INTERVAL_CUBIC_EYE, eICE_KEY_TANGENT_EYE,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_LEFT, ICE::ICE_ACTION_RIGHT, 0.05f, 0.01f, 0.1f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_EVENT_TAG,
        new ICEElementDesc("EVENT_TAG", "Event Tag", eICE_CHANNEL_TAG, eICE_INTERVAL, eICE_HASH, 32, 0, 0, 268435455,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_DYNAMIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_EYE_X,
        new ICEElementDesc("EYE_X", "Eye X", eICE_CHANNEL_MAIN, eICE_KEY, eICE_FLOAT, 32, -4.7f, -1e+05f, 1e+05f,
                           eICE_INTERVAL_CUBIC_EYE, eICE_KEY_TANGENT_EYE,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_RIGHT, ICE::ICE_ACTION_LEFTSTICK_LEFT, 9e+01f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_EYE_Y,
        new ICEElementDesc("EYE_Y", "Eye Y", eICE_CHANNEL_MAIN, eICE_KEY, eICE_FLOAT, 32, 0.0f, -1e+05f, 1e+05f,
                           eICE_INTERVAL_CUBIC_EYE, eICE_KEY_TANGENT_EYE,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 9e+01f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_EYE_Z,
        new ICEElementDesc("EYE_Z", "Eye Z", eICE_CHANNEL_MAIN, eICE_KEY, eICE_FLOAT, 32, 1.6f, -1e+05f, 1e+05f,
                           eICE_INTERVAL_CUBIC_EYE, eICE_KEY_TANGENT_EYE,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_R1, ICE::ICE_ACTION_L1, 1.0f, 0.1f, 1.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_FADE,
        new ICEElementDesc("FADE", "Fade", eICE_CHANNEL_FADE, eICE_KEY, eICE_UINT, 7, 0, 0, 100,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_DISCREET, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 1e+01f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_FADE_TO_COLOR,
        new ICEElementDesc("FADE_TO_COLOR", "Fade to", eICE_CHANNEL_FADE, eICE_INTERVAL, eICE_UINT, 3, 0, 0, 5,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEFadeColorNames, eICE_NUM_FADE_COLORS, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_FAR_FOCUS,
        new ICEElementDesc("FAR_FOCUS", "Far Focus", eICE_CHANNEL_RAWFOCUS, eICE_KEY, eICE_FIXED, 16, 0.0f, 0.0f, 1e+04f,
                           eICE_INTERVAL_CUBIC_RAWFOCUS, eICE_KEY_TANGENT_RAWFOCUS,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 2e+01f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_FISHEYE_HORIZONTAL,
        new ICEElementDesc("FISHEYE_HORIZONTAL", "Fisheye Horizontal", eICE_CHANNEL_FISHEYE, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_FISHEYE_MULTIPLIER,
        new ICEElementDesc("FISHEYE_MULTIPLIER", "Fisheye multiplier", eICE_CHANNEL_FISHEYE, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_UP, ICE::ICE_ACTION_DOWN, 0.2f, 0.02f, 0.2f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_FISHEYE_VERTICAL,
        new ICEElementDesc("FISHEYE_VERTICAL", "Fisheye vertical", eICE_CHANNEL_FISHEYE, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_FOCAL_DISTANCE,
        new ICEElementDesc("FOCAL_DISTANCE", "Focal Distance", eICE_CHANNEL_FOCUS, eICE_KEY, eICE_FIXED, 16, 0.0f, 0.0f, 1e+04f,
                           eICE_INTERVAL_CUBIC_FOCUS, eICE_KEY_TANGENT_FOCUS,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 1e+01f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_FOG_COLOR_X,
        new ICEElementDesc("FOG_COLOR_X", "Fog color X", eICE_CHANNEL_FOG, eICE_KEY, eICE_FIXED, 8, 0.0f, -1.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_RIGHT, ICE::ICE_ACTION_RIGHTSTICK_LEFT, 1.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_FOG_COLOR_Y,
        new ICEElementDesc("FOG_COLOR_Y", "Fog color Y", eICE_CHANNEL_FOG, eICE_KEY, eICE_FIXED, 8, 0.0f, -1.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_DOWN, ICE::ICE_ACTION_RIGHTSTICK_UP, 1.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_FOG_COLOR_Z,
        new ICEElementDesc("FOG_COLOR_Z", "Fog color Z", eICE_CHANNEL_FOG, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_R1, ICE::ICE_ACTION_L1, 0.2f, 0.02f, 0.2f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_FOG_DISTANCE,
        new ICEElementDesc("FOG_DISTANCE", "Fog distance", eICE_CHANNEL_FOG, eICE_KEY, eICE_FLOAT, 32, 1e+02f, 0.0f, 1e+04f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_RIGHT, ICE::ICE_ACTION_LEFTSTICK_LEFT, 1e+02f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_FOG_MAX,
        new ICEElementDesc("FOG_MAX", "Fog max", eICE_CHANNEL_FOG, eICE_KEY, eICE_FIXED, 8, 0.9f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_UP, ICE::ICE_ACTION_DOWN, 0.2f, 0.02f, 0.2f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_FOG_START,
        new ICEElementDesc("FOG_START", "Fog start", eICE_CHANNEL_FOG, eICE_KEY, eICE_FLOAT, 32, 1e+02f, 0.0f, 1e+04f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 1.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_GREYSCALE_FAR,
        new ICEElementDesc("GREYSCALE_FAR", "Greyscale far", eICE_CHANNEL_GREYSCALE, eICE_KEY, eICE_FIXED, 8, 0.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_GREYSCALE_NEAR,
        new ICEElementDesc("GREYSCALE_NEAR", "Greyscale near", eICE_CHANNEL_GREYSCALE, eICE_KEY, eICE_FIXED, 8, 0.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_INTERPOLATION_FAR,
        new ICEElementDesc("INTERPOLATION_FAR", "interpolation far", eICE_CHANNEL_NEAR_FAR, eICE_KEY, eICE_FLOAT, 32, 1e+02f, 0.0f, 1e+04f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 1e+03f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_INTERPOLATION_NEAR,
        new ICEElementDesc("INTERPOLATION_NEAR", "interpolation near", eICE_CHANNEL_NEAR_FAR, eICE_KEY, eICE_FLOAT, 32, 1e+02f, 0.0f, 1e+04f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 1e+03f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_LENS_LENGTH,
        new ICEElementDesc("LENS_LENGTH", "Lens Length", eICE_CHANNEL_MAIN, eICE_KEY, eICE_FIXED, 9, 24.0f, 1e+01f, 5e+02f,
                           eICE_INTERVAL_CUBIC_EYE, eICE_KEY_TANGENT_EYE,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_UP, ICE::ICE_ACTION_DOWN, 1e+01f, 0.5f, 1.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_LENS_LENGTH_AUX,
        new ICEElementDesc("LENS_LENGTH_AUX", "Lens Length", eICE_CHANNEL_LENS, eICE_KEY, eICE_FIXED, 9, 24.0f, 1e+01f, 5e+02f,
                           eICE_INTERVAL_CUBIC_LENS, eICE_KEY_TANGENT_LENS,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_UP, ICE::ICE_ACTION_DOWN, 1e+01f, 0.5f, 1.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_LENS_OVERRIDE,
        new ICEElementDesc("LENS_OVERRIDE", "Override", eICE_CHANNEL_LENS, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_LETTERBOX,
        new ICEElementDesc("LETTERBOX", "Letterbox", eICE_CHANNEL_LETTERBOX, eICE_KEY, eICE_UINT, 7, 0, 0, 100,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_DISCREET, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 1e+01f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_LOOK_X,
        new ICEElementDesc("LOOK_X", "Look X", eICE_CHANNEL_MAIN, eICE_KEY, eICE_FLOAT, 32, 0.0f, -1e+05f, 1e+05f,
                           eICE_INTERVAL_CUBIC_LOOK, eICE_KEY_TANGENT_LOOK,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_RIGHT, ICE::ICE_ACTION_RIGHTSTICK_LEFT, 5e+01f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_LOOK_Y,
        new ICEElementDesc("LOOK_Y", "Look Y", eICE_CHANNEL_MAIN, eICE_KEY, eICE_FLOAT, 32, 0.0f, -1e+05f, 1e+05f,
                           eICE_INTERVAL_CUBIC_LOOK, eICE_KEY_TANGENT_LOOK,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 5e+01f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_LOOK_Z,
        new ICEElementDesc("LOOK_Z", "Look Z", eICE_CHANNEL_MAIN, eICE_KEY, eICE_FLOAT, 32, 0.0f, -1e+05f, 1e+05f,
                           eICE_INTERVAL_CUBIC_LOOK, eICE_KEY_TANGENT_LOOK,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_R1, ICE::ICE_ACTION_L1, 1.0f, 0.1f, 1.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_NEAR_FOCUS,
        new ICEElementDesc("NEAR_FOCUS", "Near Focus", eICE_CHANNEL_RAWFOCUS, eICE_KEY, eICE_FIXED, 16, 0.0f, 0.0f, 1e+04f,
                           eICE_INTERVAL_CUBIC_RAWFOCUS, eICE_KEY_TANGENT_RAWFOCUS,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 2e+01f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_OVERLAY,
        new ICEElementDesc("OVERLAY", "Overlay", eICE_CHANNEL_OVERLAY, eICE_INTERVAL, eICE_UINT, 16, 0, 0, 65535,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_DYNAMIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_RAWFOCUS_OVERRIDE,
        new ICEElementDesc("RAWFOCUS_OVERRIDE", "Override", eICE_CHANNEL_RAWFOCUS, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_SATURATE_FAR,
        new ICEElementDesc("SATURATE_FAR", "Saturate far", eICE_CHANNEL_SATURATE, eICE_KEY, eICE_FIXED, 8, 0.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_SATURATE_NEAR,
        new ICEElementDesc("SATURATE_NEAR", "Saturate near", eICE_CHANNEL_SATURATE, eICE_KEY, eICE_FIXED, 8, 0.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_SHAKE_AMPLITUDE,
        new ICEElementDesc("SHAKE_AMPLITUDE", "Shake Amplitude", eICE_CHANNEL_SHAKE, eICE_KEY, eICE_FIXED, 7, 0.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 0.2f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_SHAKE_FREQUENCY,
        new ICEElementDesc("SHAKE_FREQUENCY", "Shake Frequency", eICE_CHANNEL_SHAKE, eICE_KEY, eICE_FIXED, 7, 0.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 0.2f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_SHAKE_POS_X,
        new ICEElementDesc("SHAKE_POS_X", "SHAKE_POS_X", eICE_CHANNEL_SHAKE_DATA, eICE_KEY, eICE_FIXED, 16, 0.0f, -1.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_SHAKE_POS_Y,
        new ICEElementDesc("SHAKE_POS_Y", "SHAKE_POS_Y", eICE_CHANNEL_SHAKE_DATA, eICE_KEY, eICE_FIXED, 16, 0.0f, -1.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_SHAKE_POS_Z,
        new ICEElementDesc("SHAKE_POS_Z", "SHAKE_POS_Z", eICE_CHANNEL_SHAKE_DATA, eICE_KEY, eICE_FIXED, 16, 0.0f, -1.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_SHAKE_QUAT_X,
        new ICEElementDesc("SHAKE_QUAT_X", "SHAKE_QUAT_X", eICE_CHANNEL_SHAKE_DATA, eICE_KEY, eICE_FIXED, 16, 0.0f, -1.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_SHAKE_QUAT_Y,
        new ICEElementDesc("SHAKE_QUAT_Y", "SHAKE_QUAT_Y", eICE_CHANNEL_SHAKE_DATA, eICE_KEY, eICE_FIXED, 16, 0.0f, -1.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_SHAKE_QUAT_Z,
        new ICEElementDesc("SHAKE_QUAT_Z", "SHAKE_QUAT_Z", eICE_CHANNEL_SHAKE_DATA, eICE_KEY, eICE_FIXED, 16, 0.0f, -1.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_SHAKE_TYPE,
        new ICEElementDesc("SHAKE_TYPE", "Shake Type", eICE_CHANNEL_SHAKE, eICE_INTERVAL, eICE_UINT, 5, 0, 0, 5,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEShakeTypeNames, eICE_NUM_SHAKE_TYPES, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_SPACE_EYE,
        new ICEElementDesc("SPACE_EYE", "Eye Space", eICE_CHANNEL_MAIN, eICE_INTERVAL, eICE_UINT, 3, 0, 0, 4,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICESpaceNames, eICE_NUM_SPACES, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_SPACE_LOOK,
        new ICEElementDesc("SPACE_LOOK", "Look Space", eICE_CHANNEL_MAIN, eICE_INTERVAL, eICE_UINT, 3, 0, 0, 4,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICESpaceNames, eICE_NUM_SPACES, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_TAKE_NUMBER,
        new ICEElementDesc("TAKE_NUMBER", "Take Number", eICE_CHANNEL_ASSEMBLY, eICE_INTERVAL, eICE_UINT, 6, 0, 0, 63,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_TAKE_START,
        new ICEElementDesc("TAKE_START", "Take Start", eICE_CHANNEL_ASSEMBLY, eICE_INTERVAL, eICE_FIXED, 16, 0.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_TANGENT_EYE,
        new ICEElementDesc("TANGENT_EYE", "Tangent Eye", eICE_CHANNEL_MAIN, eICE_KEY, eICE_FIXED, 6, 1.0f, 0.0f, 8.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_TANGENT_FOCUS,
        new ICEElementDesc("TANGENT_FOCUS", "Tangent Focus", eICE_CHANNEL_FOCUS, eICE_KEY, eICE_FIXED, 6, 1.0f, 0.0f, 8.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_TANGENT_LENS,
        new ICEElementDesc("TANGENT_LENS", "Tangent Lens", eICE_CHANNEL_LENS, eICE_KEY, eICE_FIXED, 6, 1.0f, 0.0f, 8.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_TANGENT_LOOK,
        new ICEElementDesc("TANGENT_LOOK", "Tangent Look", eICE_CHANNEL_MAIN, eICE_KEY, eICE_FIXED, 6, 1.0f, 0.0f, 8.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_TANGENT_RAWFOCUS,
        new ICEElementDesc("TANGENT_RAWFOCUS", "Tangent Focus", eICE_CHANNEL_RAWFOCUS, eICE_KEY, eICE_FIXED, 6, 1.0f, 0.0f, 8.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_TIME_SCALE,
        new ICEElementDesc("TIME_SCALE", "Time Scale", eICE_CHANNEL_TIME, eICE_KEY, eICE_UINT, 7, 100, 0, 100,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_DISCREET, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 1e+01f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_TINT_NEAR_COLOR_X,
        new ICEElementDesc("TINT_NEAR_COLOR_X", "Tint near X", eICE_CHANNEL_TINT, eICE_KEY, eICE_FIXED, 8, 0.0f, -1.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_RIGHT, ICE::ICE_ACTION_RIGHTSTICK_LEFT, 1.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_TINT_NEAR_COLOR_Y,
        new ICEElementDesc("TINT_NEAR_COLOR_Y", "Tint near color Y", eICE_CHANNEL_TINT, eICE_KEY, eICE_FIXED, 8, 0.0f, -1.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_DOWN, ICE::ICE_ACTION_RIGHTSTICK_UP, 1.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_TINT_NEAR_COLOR_Z,
        new ICEElementDesc("TINT_NEAR_COLOR_Z", "Tint near color Z", eICE_CHANNEL_TINT, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_R1, ICE::ICE_ACTION_L1, 0.2f, 0.02f, 0.2f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_TINT_NEAR_NEGATIVE,
        new ICEElementDesc("TINT_NEAR_NEGATIVE", "Near negative", eICE_CHANNEL_TINT, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_TINT_FAR_COLOR_X,
        new ICEElementDesc("TINT_FAR_COLOR_X", "Tint far X", eICE_CHANNEL_TINT, eICE_KEY, eICE_FIXED, 8, 0.0f, -1.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_RIGHT, ICE::ICE_ACTION_LEFTSTICK_LEFT, 1.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_TINT_FAR_COLOR_Y,
        new ICEElementDesc("TINT_FAR_COLOR_Y", "Tint far color Y", eICE_CHANNEL_TINT, eICE_KEY, eICE_FIXED, 8, 0.0f, -1.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_DOWN, ICE::ICE_ACTION_LEFTSTICK_UP, 1.0f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_TINT_FAR_COLOR_Z,
        new ICEElementDesc("TINT_FAR_COLOR_Z", "Tint far color Z", eICE_CHANNEL_TINT, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_UP, ICE::ICE_ACTION_DOWN, 0.2f, 0.02f, 0.2f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_TINT_FAR_NEGATIVE,
        new ICEElementDesc("TINT_FAR_NEGATIVE", "Far negative", eICE_CHANNEL_TINT, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_AUDIO_EFFECT_CMD,
        new ICEElementDesc("AUDIO_EFFECT_CMD", "Cmd", eICE_CHANNEL_AUDIO_EFFECT, eICE_INTERVAL, eICE_UINT, 2, 0, 0, 3,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_DYNAMIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_AUDIO_EFFECT_ID,
        new ICEElementDesc("AUDIO_EFFECT_ID", "ID", eICE_CHANNEL_AUDIO_EFFECT, eICE_INTERVAL, eICE_UINT, 32, 0, 0, 65535,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_DYNAMIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_AUDIO_MUSIC_CMD,
        new ICEElementDesc("AUDIO_MUSIC_CMD", "Cmd", eICE_CHANNEL_AUDIO_MUSIC, eICE_INTERVAL, eICE_UINT, 2, 0, 0, 3,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_DYNAMIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_AUDIO_MUSIC_ID,
        new ICEElementDesc("AUDIO_MUSIC_ID", "ID", eICE_CHANNEL_AUDIO_MUSIC, eICE_INTERVAL, eICE_UINT, 32, 0, 0, 65535,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_DYNAMIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_AUDIO_SPEECH_CMD,
        new ICEElementDesc("AUDIO_SPEECH_CMD", "Cmd", eICE_CHANNEL_AUDIO_SPEECH, eICE_INTERVAL, eICE_UINT, 2, 0, 0, 3,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_DYNAMIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_AUDIO_SPEECH_ID,
        new ICEElementDesc("AUDIO_SPEECH_ID", "ID", eICE_CHANNEL_AUDIO_SPEECH, eICE_INTERVAL, eICE_UINT, 32, 5000, 5000, 65536,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_DYNAMIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_AUDIO_POST_CMD,
        new ICEElementDesc("AUDIO_POST_CMD", "Cmd", eICE_CHANNEL_AUDIO_POST, eICE_INTERVAL, eICE_UINT, 2, 0, 0, 3,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_DYNAMIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_AUDIO_POST_ID,
        new ICEElementDesc("AUDIO_POST_ID", "ID", eICE_CHANNEL_AUDIO_POST, eICE_INTERVAL, eICE_UINT, 32, 5000, 5000, 65536,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_DYNAMIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_BLOOM_OVERRIDE,
        new ICEElementDesc("BLOOM_OVERRIDE", "Override", eICE_CHANNEL_BLOOM, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_FISHEYE_OVERRIDE,
        new ICEElementDesc("FISHEYE_OVERRIDE", "Override", eICE_CHANNEL_FISHEYE, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_FOG_OVERRIDE,
        new ICEElementDesc("FOG_OVERRIDE", "Override", eICE_CHANNEL_FOG, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_NEAR_FAR_OVERRIDE,
        new ICEElementDesc("NEAR_FAR_OVERRIDE", "Override", eICE_CHANNEL_NEAR_FAR, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_BRIGHTNESS_OVERRIDE,
        new ICEElementDesc("BRIGHTNESS_OVERRIDE", "Override", eICE_CHANNEL_BRIGHTNESS, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_CONTRAST_OVERRIDE,
        new ICEElementDesc("CONTRAST_OVERRIDE", "Override", eICE_CHANNEL_CONTRAST, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_GREYSCALE_OVERRIDE,
        new ICEElementDesc("GREYSCALE_OVERRIDE", "Override", eICE_CHANNEL_GREYSCALE, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_SATURATE_OVERRIDE,
        new ICEElementDesc("SATURATE_OVERRIDE", "Override", eICE_CHANNEL_SATURATE, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_TINT_OVERRIDE,
        new ICEElementDesc("TINT_OVERRIDE", "Override", eICE_CHANNEL_TINT, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_AUDIO_SPEECH_CHARACTER,
        new ICEElementDesc("AUDIO_SPEECH_CHARACTER", "Character", eICE_CHANNEL_AUDIO_SPEECH, eICE_INTERVAL, eICE_UINT, 8, 0, 0, 255,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_DYNAMIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_POST_MODULATE_NEAR,
        new ICEElementDesc("POST_MODULATE_NEAR", "post modulate near", eICE_CHANNEL_POST_MODULATE, eICE_KEY, eICE_FIXED, 8, 0.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_POST_MODULATE_FAR,
        new ICEElementDesc("POST_MODULATE_FAR", "post modulate far", eICE_CHANNEL_POST_MODULATE, eICE_KEY, eICE_FIXED, 8, 0.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_POST_QUANTISE_NEAR,
        new ICEElementDesc("POST_QUANTISE_NEAR", "post quantise near", eICE_CHANNEL_POST_QUANTISE, eICE_KEY, eICE_FIXED, 8, 0.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_POST_QUANTISE_FAR,
        new ICEElementDesc("POST_QUANTISE_FAR", "post quantise far", eICE_CHANNEL_POST_QUANTISE, eICE_KEY, eICE_FIXED, 8, 0.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_POST_BRIGHTNESS_NEAR,
        new ICEElementDesc("POST_BRIGHTNESS_NEAR", "post brightness near", eICE_CHANNEL_POST_BRIGHTNESS, eICE_KEY, eICE_FIXED, 8, 0.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_POST_BRIGHTNESS_FAR,
        new ICEElementDesc("POST_BRIGHTNESS_FAR", "post brightness far", eICE_CHANNEL_POST_BRIGHTNESS, eICE_KEY, eICE_FIXED, 8, 0.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_FREEZE_CMD,
        new ICEElementDesc("FREEZE_CMD", "Freeze cmd", eICE_CHANNEL_FREEZE, eICE_INTERVAL, eICE_UINT, 4, 0, 0, 15,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_DYNAMIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_FREEZE_TIME,
        new ICEElementDesc("FREEZE_TIME", "Freeze frames", eICE_CHANNEL_FREEZE, eICE_INTERVAL, eICE_UINT, 16, 0, 0, 300,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_DYNAMIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_TONEMAP_VALUE,
        new ICEElementDesc("TONEMAP_VALUE", "Value", eICE_CHANNEL_TONEMAP, eICE_KEY, eICE_FIXED, 16, 0.0f, 0.0f, 4.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_CHARACTER_EFFECT_MASK_VALUE,
        new ICEElementDesc("CHARACTER_EFFECT_MASK_VALUE", "Value", eICE_CHANNEL_CHARACTER_EFFECT_MASK, eICE_KEY, eICE_FIXED, 8, 0.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_MOTION_BLUR_VALUE,
        new ICEElementDesc("MOTION_BLUR_VALUE", "Value", eICE_CHANNEL_MOTION_BLUR, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 1e+01f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 0.1f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_TONEMAP_OVERRIDE,
        new ICEElementDesc("TONEMAP_OVERRIDE", "Override", eICE_CHANNEL_TONEMAP, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_MOTION_BLUR_OVERRIDE,
        new ICEElementDesc("MOTION_BLUR_OVERRIDE", "Override", eICE_CHANNEL_MOTION_BLUR, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_CHARACTER_EFFECT_MASK_OVERRIDE,
        new ICEElementDesc("CHARACTER_EFFECT_MASK_OVERRIDE", "Override", eICE_CHANNEL_CHARACTER_EFFECT_MASK, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_NOISE_INTENSITY,
        new ICEElementDesc("NOISE_INTENSITY", "Intensity", eICE_CHANNEL_NOISE, eICE_KEY, eICE_FIXED, 8, 0.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_UP, ICE::ICE_ACTION_DOWN, 0.05f, 0.05f, 0.05f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_NOISE_SCALEX,
        new ICEElementDesc("NOISE_SCALEX", "ScaleX", eICE_CHANNEL_NOISE, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_RIGHT, ICE::ICE_ACTION_LEFTSTICK_LEFT, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_NOISE_SCALEY,
        new ICEElementDesc("NOISE_SCALEY", "ScaleY", eICE_CHANNEL_NOISE, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_NOISE_SCROLLRATE,
        new ICEElementDesc("NOISE_SCROLLRATE", "ScrollRate", eICE_CHANNEL_NOISE, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_RIGHT, ICE::ICE_ACTION_LEFT, 0.05f, 0.05f, 0.05f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_NOISE_SCROLLX,
        new ICEElementDesc("NOISE_SCROLLX", "ScrollX", eICE_CHANNEL_NOISE, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_RIGHT, ICE::ICE_ACTION_RIGHTSTICK_LEFT, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_NOISE_SCROLLY,
        new ICEElementDesc("NOISE_SCROLLY", "ScrollY", eICE_CHANNEL_NOISE, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 1.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 0.05f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_INTERVAL_MOTION_BLUR_OBJECTAPPLY,
        new ICEElementDesc("MOTION_BLUR_OBJECTAPPLY", "Object Apply", eICE_CHANNEL_MOTION_BLUR, eICE_INTERVAL, eICE_UINT, 1, 0, 0, 1,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_BOOL, ICE::ICE_NULL_ACTION, ICE::ICE_NULL_ACTION, 0.0f, 0.0f, 0.0f,
                           eICE_STATIC, ICEBoolNames, 2, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_LIGHT_RIG_DIR_U,
        new ICEElementDesc("LIGHT_RIG_DIR_U", "DirU", eICE_CHANNEL_LIGHT_RIG, eICE_KEY, eICE_FIXED, 8, 0.0f, 0.0f, 3.6e+02f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_RIGHT, ICE::ICE_ACTION_LEFTSTICK_LEFT, 9e+01f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_LIGHT_RIG_DIR_V,
        new ICEElementDesc("LIGHT_RIG_DIR_V", "DirV", eICE_CHANNEL_LIGHT_RIG, eICE_KEY, eICE_FIXED, 8, 0.0f, -9e+01f, 9e+01f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_UP, ICE::ICE_ACTION_LEFTSTICK_DOWN, 9e+01f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_LIGHT_RIG_KEY_INTENSITY,
        new ICEElementDesc("LIGHT_RIG_KEY_INTENSITY", "KeyIntensity", eICE_CHANNEL_LIGHT_RIG, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 2.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_UP, ICE::ICE_ACTION_RIGHTSTICK_DOWN, 0.2f, 0.0f, 0.0f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_LIGHT_RIG_SEC_INTENSITY,
        new ICEElementDesc("LIGHT_RIG_SEC_INTENSITY", "SecIntensity", eICE_CHANNEL_LIGHT_RIG, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 2.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_UP, ICE::ICE_ACTION_DOWN, 0.2f, 0.02f, 0.2f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_LIGHT_RIG_FILL_INTENSITY,
        new ICEElementDesc("LIGHT_RIG_FILL_INTENSITY", "FillIntensity", eICE_CHANNEL_LIGHT_RIG, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 2.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_L1, ICE::ICE_ACTION_L2, 0.2f, 0.02f, 0.2f,
                           eICE_STATIC, NULL, 0, false, false));
    TheICEElementManager.RegisterElementDesc(eICE_KEY_LIGHT_RIG_RIM_INTENSITY,
        new ICEElementDesc("LIGHT_RIG_RIM_INTENSITY", "RimIntensity", eICE_CHANNEL_LIGHT_RIG, eICE_KEY, eICE_FIXED, 8, 1.0f, 0.0f, 2.0f,
                           ICE_INVALID_ELEMENT, ICE_INVALID_ELEMENT,
                           eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_R1, ICE::ICE_ACTION_R2, 0.2f, 0.02f, 0.2f,
                           eICE_STATIC, NULL, 0, false, false));
}

} // namespace ICE
