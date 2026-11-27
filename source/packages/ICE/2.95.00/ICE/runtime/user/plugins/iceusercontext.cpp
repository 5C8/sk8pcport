// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE user context: the game's ICE contexts, the names of the ICE channels and the editor's input table.

#include "iceusercontext.h"

#include "iceuserinputdesc.h"
#include "ICE/runtime/common/icecontextmanager.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/icemath.h"

// Channel names, indexed by ICEChannels.
const char *ICEChannelNames[eICE_NUM_CHANNELS] = {
    "MAIN",
    "LENS",
    "FOCUS",
    "RAWFOCUS",
    "SHAKE",
    "TIME",
    "TAG",
    "OVERLAY",
    "LETTERBOX",
    "FADE",
    "LIGHT_RIG",
    "TONEMAP",
    "MOTION_BLUR",
    "BLOOM",
    "NOISE",
    "FISHEYE",
    "FOG",
    "NEAR_FAR",
    "BRIGHTNESS",
    "CONTRAST",
    "GREYSCALE",
    "SATURATE",
    "TINT",
    "POST_MODULATE",
    "POST_QUANTISE",
    "POST_BRIGHTNESS",
    "CHARACTER_EFFECT_MASK",
    "AUDIO_EFFECT",
    "AUDIO_MUSIC",
    "AUDIO_SPEECH",
    "AUDIO_POST",
    "FREEZE",
    "ASSEMBLY",
    "SHAKE_DATA"
};

// Editor input actions, indexed by ICEInputAction: input type, the joypad actions that increase and
// decrease the value, and the speed, acceleration and deceleration of the change.
ICEInputDescription ICEInputDescriptions[eICE_NUM_INPUT_ACTIONS] = {
    // eICE_INPUT_BUBBLE_SIZE
    { eICE_INPUT_ACCELERATED, ICE::ICE_ACTION_L2, ICE::ICE_ACTION_R2, 50.0f, 0.1f, 1.0f },
    // eICE_INPUT_SNAP
    { eICE_INPUT_DISCREET, ICE::ICE_ACTION_L2, ICE::ICE_NULL_ACTION, 1.0f, 0.0f, 0.0f },
    // eICE_INPUT_TIMELINE_MOVE
    { eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_RIGHT, ICE::ICE_ACTION_RIGHTSTICK_LEFT, 1.0f, 0.0f, 0.0f },
    // eICE_INPUT_TIMELINE_ZOOM
    { eICE_INPUT_ANALOG, ICE::ICE_ACTION_RIGHTSTICK_DOWN, ICE::ICE_ACTION_RIGHTSTICK_UP, 1.0f, 0.0f, 0.0f },
    // eICE_INPUT_TIMELINE_SPEED
    { eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_RIGHT, ICE::ICE_ACTION_LEFTSTICK_LEFT, 3.0f, 0.0f, 0.0f },
    // eICE_INPUT_TANGENT_SCALE
    { eICE_INPUT_ANALOG, ICE::ICE_ACTION_LEFTSTICK_RIGHT, ICE::ICE_ACTION_LEFTSTICK_LEFT, 0.75f, 0.0f, 0.0f },
};

namespace ICE {

/**
  \brief Creates the game's ICE contexts and registers them with TheICEContextManager.

  Each context gets its id, its name, the id of its chunk in the ICE camera data (a nested chunk, high bit
  set, numbered from 3 in context order) and its flags (internal, scene based, scene proxy). Only the
  Generic context is not scene based; it gets the one fixed camera group "Debug".
*/
// 0x83953210
void RegisterContext()
{
    ICEContext *fmv = new ICEContext(eICE_FMV, "FMV", 0x80000003, false, true, false);
    ICEContext *marketing = new ICEContext(eICE_MARKETING, "Marketing", 0x80000004, false, true, false);
    ICEContext *generic = new ICEContext(eICE_GENERIC, "Generic", 0x80000005, false, false, false);
    generic->AddCameraGroup(StringHash("Debug"));
    ICEContext *nisFlythrough = new ICEContext(eICE_NIS_FLYTHROUGH, "NIS_Flythrough", 0x80000006, false, true, false);
    ICEContext *nisChallenge = new ICEContext(eICE_NIS_CHALLENGE, "NIS_Challenge", 0x80000007, false, true, false);
    ICEContext *nisSkate = new ICEContext(eICE_NIS_SKATE, "NIS_Skate", 0x80000008, false, true, false);
    ICEContext *nisSpot = new ICEContext(eICE_NIS_SPOT, "NIS_Spot", 0x80000009, false, true, false);
    ICEContext *nisProIntro = new ICEContext(eICE_NIS_PRO_INTRO, "NIS_ProIntro", 0x8000000A, false, true, false);
    ICEContext *nisProChallenge =
        new ICEContext(eICE_NIS_PRO_CHALLENGE, "NIS_ProChallenge", 0x8000000B, false, true, false);
    ICEContext *nisRightOfPassage =
        new ICEContext(eICE_NIS_RIGHT_OF_PASSAGE, "NIS_RightOfPassage", 0x8000000C, false, true, false);
    ICEContext *nisTutorial = new ICEContext(eICE_NIS_TUTORIAL, "NIS_Tutorial", 0x8000000D, false, true, false);
    ICEContext *nisExtras = new ICEContext(eICE_NIS_EXTRAS, "NIS_Extras", 0x8000000E, false, true, false);

    TheICEContextManager.RegisterContext(fmv);
    TheICEContextManager.RegisterContext(marketing);
    TheICEContextManager.RegisterContext(generic);
    TheICEContextManager.RegisterContext(nisFlythrough);
    TheICEContextManager.RegisterContext(nisChallenge);
    TheICEContextManager.RegisterContext(nisSkate);
    TheICEContextManager.RegisterContext(nisSpot);
    TheICEContextManager.RegisterContext(nisProIntro);
    TheICEContextManager.RegisterContext(nisProChallenge);
    TheICEContextManager.RegisterContext(nisRightOfPassage);
    TheICEContextManager.RegisterContext(nisTutorial);
    TheICEContextManager.RegisterContext(nisExtras);
}

} // namespace ICE
