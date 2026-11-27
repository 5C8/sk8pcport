// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GestureTrickMapping: the gesture name tables of each gesture group, the move-graph trick intents each
/// gesture starts, and the maps Init builds from them (gesture to trick intents, trick to held trick).

#include "gesturetrickmapping.h"

#include "debug/debugoverlay.h"
#include "entity/intents.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"

namespace Sk8 {
namespace Skater {

/// Show each gesture GetGestureIntents finds on the debug overlay.
static cVarBoolRef kGestureMappingDebug("Animation_Skater", "kGestureMappingDebug", "Gesture Mapping Debug", false, NULL);

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

/**
  \brief Builds the gesture and held trick maps (Init).
*/
// 0x82FE4BB8
GestureTrickMapping::GestureTrickMapping()
{
    Init();
}

/**
  \brief Empties the maps (DeInit).
*/
// 0x82FD8A38
GestureTrickMapping::~GestureTrickMapping()
{
    DeInit();
}

// The gesture names of each group, as the action graph names the recognised gestures: 15 tricks per stance
// (ollie and nollie variants, "N_" prefixed for nollie); the 90 and -90 degree groups first list their own
// rotated variants. Entry i of a gesture table maps to entry i of the group's trick table.

/// Square group: ollie gestures, then nollie gestures.
const char *kSquareGestureTable[30] =
{
    "Ollie",
    "PopShuvit",
    "FSPopShuvit",
    "VarialKickflip",
    "VarialHeelflip",
    "Hardflip",
    "InwardHeelflip",
    "360PopShuvit",
    "FS360PopShuvit",
    "360Flip",
    "Laserflip",
    "360Hardflip",
    "360InwardHeelflip",
    "Kickflip",
    "Heelflip",
    "Nollie",
    "N_PopShuvit",
    "N_FSPopShuvit",
    "N_VarialKickflip",
    "N_VarialHeelflip",
    "N_Hardflip",
    "N_InwardHeelflip",
    "N_360PopShuvit",
    "N_FS360PopShuvit",
    "N_360Flip",
    "N_Laserflip",
    "N_360Hardflip",
    "N_360InwardHeelflip",
    "N_Kickflip",
    "N_Heelflip"
};

/// Tail group: ollie gestures, then nollie gestures.
const char *kTailGestureTable[30] =
{
    "Ollie",
    "PopShuvit",
    "FSPopShuvit",
    "VarialKickflip",
    "VarialHeelflip",
    "Hardflip",
    "InwardHeelflip",
    "360PopShuvit",
    "FS360PopShuvit",
    "360Flip",
    "Laserflip",
    "360Hardflip",
    "360InwardHeelflip",
    "Kickflip",
    "Heelflip",
    "Nollie",
    "N_PopShuvit",
    "N_FSPopShuvit",
    "N_VarialKickflip",
    "N_VarialHeelflip",
    "N_Hardflip",
    "N_InwardHeelflip",
    "N_360PopShuvit",
    "N_FS360PopShuvit",
    "N_360Flip",
    "N_Laserflip",
    "N_360Hardflip",
    "N_360InwardHeelflip",
    "N_Kickflip",
    "N_Heelflip"
};

/// Nose group: nollie gestures, then ollie gestures.
const char *kNoseGestureTable[30] =
{
    "Nollie",
    "N_PopShuvit",
    "N_FSPopShuvit",
    "N_VarialKickflip",
    "N_VarialHeelflip",
    "N_Hardflip",
    "N_InwardHeelflip",
    "N_360PopShuvit",
    "N_FS360PopShuvit",
    "N_360Flip",
    "N_Laserflip",
    "N_360Hardflip",
    "N_360InwardHeelflip",
    "N_Kickflip",
    "N_Heelflip",
    "Ollie",
    "PopShuvit",
    "FSPopShuvit",
    "VarialKickflip",
    "VarialHeelflip",
    "Hardflip",
    "InwardHeelflip",
    "360PopShuvit",
    "FS360PopShuvit",
    "360Flip",
    "Laserflip",
    "360Hardflip",
    "360InwardHeelflip",
    "Kickflip",
    "Heelflip"
};

/// Tail at 90 degrees: the 90_ gestures, then ollie and nollie gestures.
const char *kTail90GestureTable[45] =
{
    "90_Ollie",
    "90_PopShuvit",
    "90_FSPopShuvit",
    "90_VarialKickflip",
    "90_VarialHeelflip",
    "90_Hardflip",
    "90_InwardHeelflip",
    "90_360PopShuvit",
    "90_FS360PopShuvit",
    "90_360Flip",
    "90_Laserflip",
    "90_360Hardflip",
    "90_360InwardHeelflip",
    "90_Kickflip",
    "90_Heelflip",
    "Ollie",
    "PopShuvit",
    "FSPopShuvit",
    "VarialKickflip",
    "VarialHeelflip",
    "Hardflip",
    "InwardHeelflip",
    "360PopShuvit",
    "FS360PopShuvit",
    "360Flip",
    "Laserflip",
    "360Hardflip",
    "360InwardHeelflip",
    "Kickflip",
    "Heelflip",
    "Nollie",
    "N_PopShuvit",
    "N_FSPopShuvit",
    "N_VarialKickflip",
    "N_VarialHeelflip",
    "N_Hardflip",
    "N_InwardHeelflip",
    "N_360PopShuvit",
    "N_FS360PopShuvit",
    "N_360Flip",
    "N_Laserflip",
    "N_360Hardflip",
    "N_360InwardHeelflip",
    "N_Kickflip",
    "N_Heelflip"
};

/// Tail at -90 degrees: the N90_ gestures, then ollie and nollie gestures.
const char *kTailN90GestureTable[45] =
{
    "N90_Ollie",
    "N90_PopShuvit",
    "N90_FSPopShuvit",
    "N90_VarialKickflip",
    "N90_VarialHeelflip",
    "N90_Hardflip",
    "N90_InwardHeelflip",
    "N90_360PopShuvit",
    "N90_FS360PopShuvit",
    "N90_360Flip",
    "N90_Laserflip",
    "N90_360Hardflip",
    "N90_360InwardHeelflip",
    "N90_Kickflip",
    "N90_Heelflip",
    "Ollie",
    "PopShuvit",
    "FSPopShuvit",
    "VarialKickflip",
    "VarialHeelflip",
    "Hardflip",
    "InwardHeelflip",
    "360PopShuvit",
    "FS360PopShuvit",
    "360Flip",
    "Laserflip",
    "360Hardflip",
    "360InwardHeelflip",
    "Kickflip",
    "Heelflip",
    "Nollie",
    "N_PopShuvit",
    "N_FSPopShuvit",
    "N_VarialKickflip",
    "N_VarialHeelflip",
    "N_Hardflip",
    "N_InwardHeelflip",
    "N_360PopShuvit",
    "N_FS360PopShuvit",
    "N_360Flip",
    "N_Laserflip",
    "N_360Hardflip",
    "N_360InwardHeelflip",
    "N_Kickflip",
    "N_Heelflip"
};

/// Nose at 90 degrees: the 90_N_ gestures, then nollie and ollie gestures.
const char *kNose90GestureTable[45] =
{
    "90_Nollie",
    "90_N_PopShuvit",
    "90_N_FSPopShuvit",
    "90_N_VarialKickflip",
    "90_N_VarialHeelflip",
    "90_N_Hardflip",
    "90_N_InwardHeelflip",
    "90_N_360PopShuvit",
    "90_N_FS360PopShuvit",
    "90_N_360Flip",
    "90_N_Laserflip",
    "90_N_360Hardflip",
    "90_N_360InwardHeelflip",
    "90_N_Kickflip",
    "90_N_Heelflip",
    "Nollie",
    "N_PopShuvit",
    "N_FSPopShuvit",
    "N_VarialKickflip",
    "N_VarialHeelflip",
    "N_Hardflip",
    "N_InwardHeelflip",
    "N_360PopShuvit",
    "N_FS360PopShuvit",
    "N_360Flip",
    "N_Laserflip",
    "N_360Hardflip",
    "N_360InwardHeelflip",
    "N_Kickflip",
    "N_Heelflip",
    "Ollie",
    "PopShuvit",
    "FSPopShuvit",
    "VarialKickflip",
    "VarialHeelflip",
    "Hardflip",
    "InwardHeelflip",
    "360PopShuvit",
    "FS360PopShuvit",
    "360Flip",
    "Laserflip",
    "360Hardflip",
    "360InwardHeelflip",
    "Kickflip",
    "Heelflip"
};

/// Nose at -90 degrees: the N90_N_ gestures, then nollie and ollie gestures.
const char *kNoseN90GestureTable[45] =
{
    "N90_Nollie",
    "N90_N_PopShuvit",
    "N90_N_FSPopShuvit",
    "N90_N_VarialKickflip",
    "N90_N_VarialHeelflip",
    "N90_N_Hardflip",
    "N90_N_InwardHeelflip",
    "N90_N_360PopShuvit",
    "N90_N_FS360PopShuvit",
    "N90_N_360Flip",
    "N90_N_Laserflip",
    "N90_N_360Hardflip",
    "N90_N_360InwardHeelflip",
    "N90_N_Kickflip",
    "N90_N_Heelflip",
    "Nollie",
    "N_PopShuvit",
    "N_FSPopShuvit",
    "N_VarialKickflip",
    "N_VarialHeelflip",
    "N_Hardflip",
    "N_InwardHeelflip",
    "N_360PopShuvit",
    "N_FS360PopShuvit",
    "N_360Flip",
    "N_Laserflip",
    "N_360Hardflip",
    "N_360InwardHeelflip",
    "N_Kickflip",
    "N_Heelflip",
    "Ollie",
    "PopShuvit",
    "FSPopShuvit",
    "VarialKickflip",
    "VarialHeelflip",
    "Hardflip",
    "InwardHeelflip",
    "360PopShuvit",
    "FS360PopShuvit",
    "360Flip",
    "Laserflip",
    "360Hardflip",
    "360InwardHeelflip",
    "Kickflip",
    "Heelflip"
};

// The trick intents of each gesture (same index as the gesture tables): the move-graph intent and the one
// used instead in the mirrored stance.
/// Trick intents of kSquareGestureTable.
// Dynamic initializer 0x841A6078.
static const GestureTrickMapping::tTrickIntents kSquareTrickTable[30] =
{
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("PopShuvit", "FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("FSPopShuvit", "PopShuvit"),
    GestureTrickMapping::tTrickIntents("VarialKickflip", "VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("VarialHeelflip", "VarialKickflip"),
    GestureTrickMapping::tTrickIntents("Hardflip", "InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("InwardHeelflip", "Hardflip"),
    GestureTrickMapping::tTrickIntents("360PopShuvit", "FS360PopShuvit"),
    GestureTrickMapping::tTrickIntents("FS360PopShuvit", "360PopShuvit"),
    GestureTrickMapping::tTrickIntents("360Flip", "Laserflip"),
    GestureTrickMapping::tTrickIntents("Laserflip", "360Flip"),
    GestureTrickMapping::tTrickIntents("360Hardflip", "360InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("360InwardHeelflip", "360Hardflip"),
    GestureTrickMapping::tTrickIntents("Kickflip", "Heelflip"),
    GestureTrickMapping::tTrickIntents("Heelflip", "Kickflip"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("N_PopShuvit", "N_FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FSPopShuvit", "N_PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_VarialKickflip", "N_VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("N_VarialHeelflip", "N_VarialKickflip"),
    GestureTrickMapping::tTrickIntents("N_Hardflip", "N_InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("N_InwardHeelflip", "N_Hardflip"),
    GestureTrickMapping::tTrickIntents("N_360PopShuvit", "N_FS360PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FS360PopShuvit", "N_360PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_360Flip", "N_Laserflip"),
    GestureTrickMapping::tTrickIntents("N_Laserflip", "N_360Flip"),
    GestureTrickMapping::tTrickIntents("N_360Hardflip", "N_360InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("N_360InwardHeelflip", "N_360Hardflip"),
    GestureTrickMapping::tTrickIntents("N_Kickflip", "N_Heelflip"),
    GestureTrickMapping::tTrickIntents("N_Heelflip", "N_Kickflip")
};

/// Trick intents of kTailGestureTable.
// Dynamic initializer 0x841A6320.
static const GestureTrickMapping::tTrickIntents kTailTrickTable[30] =
{
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("PopShuvit", "FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("FSPopShuvit", "PopShuvit"),
    GestureTrickMapping::tTrickIntents("VarialKickflip", "VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("VarialHeelflip", "VarialKickflip"),
    GestureTrickMapping::tTrickIntents("Hardflip", "InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("InwardHeelflip", "Hardflip"),
    GestureTrickMapping::tTrickIntents("360PopShuvit", "FS360PopShuvit"),
    GestureTrickMapping::tTrickIntents("FS360PopShuvit", "360PopShuvit"),
    GestureTrickMapping::tTrickIntents("360Flip", "Laserflip"),
    GestureTrickMapping::tTrickIntents("Laserflip", "360Flip"),
    GestureTrickMapping::tTrickIntents("360Hardflip", "360InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("360InwardHeelflip", "360Hardflip"),
    GestureTrickMapping::tTrickIntents("Kickflip", "Heelflip"),
    GestureTrickMapping::tTrickIntents("Heelflip", "Kickflip"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("PopShuvit", "FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("FSPopShuvit", "PopShuvit"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("PopShuvit", "FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("FSPopShuvit", "PopShuvit"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie")
};

/// Trick intents of kNoseGestureTable.
// Dynamic initializer 0x841A65C8.
static const GestureTrickMapping::tTrickIntents kNoseTrickTable[30] =
{
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("N_PopShuvit", "N_FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FSPopShuvit", "N_PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_VarialKickflip", "N_VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("N_VarialHeelflip", "N_VarialKickflip"),
    GestureTrickMapping::tTrickIntents("N_Hardflip", "N_InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("N_InwardHeelflip", "N_Hardflip"),
    GestureTrickMapping::tTrickIntents("N_360PopShuvit", "N_FS360PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FS360PopShuvit", "N_360PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_360Flip", "N_Laserflip"),
    GestureTrickMapping::tTrickIntents("N_Laserflip", "N_360Flip"),
    GestureTrickMapping::tTrickIntents("N_360Hardflip", "N_360InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("N_360InwardHeelflip", "N_360Hardflip"),
    GestureTrickMapping::tTrickIntents("N_Kickflip", "N_Heelflip"),
    GestureTrickMapping::tTrickIntents("N_Heelflip", "N_Kickflip"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("N_PopShuvit", "N_FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FSPopShuvit", "N_PopShuvit"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("N_PopShuvit", "N_FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FSPopShuvit", "N_PopShuvit"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie")
};

/// Trick intents of kTail90GestureTable.
// Dynamic initializer 0x841A6870.
static const GestureTrickMapping::tTrickIntents k90TailTrickTable[45] =
{
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("PopShuvit", "FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("FSPopShuvit", "PopShuvit"),
    GestureTrickMapping::tTrickIntents("VarialKickflip", "VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("VarialHeelflip", "VarialKickflip"),
    GestureTrickMapping::tTrickIntents("Hardflip", "InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("InwardHeelflip", "Hardflip"),
    GestureTrickMapping::tTrickIntents("360PopShuvit", "FS360PopShuvit"),
    GestureTrickMapping::tTrickIntents("FS360PopShuvit", "360PopShuvit"),
    GestureTrickMapping::tTrickIntents("360Flip", "Laserflip"),
    GestureTrickMapping::tTrickIntents("Laserflip", "360Flip"),
    GestureTrickMapping::tTrickIntents("360Hardflip", "360InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("360InwardHeelflip", "360Hardflip"),
    GestureTrickMapping::tTrickIntents("Kickflip", "Heelflip"),
    GestureTrickMapping::tTrickIntents("Heelflip", "Kickflip"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("PopShuvit", "FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("FSPopShuvit", "PopShuvit"),
    GestureTrickMapping::tTrickIntents("VarialKickflip", "VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("VarialHeelflip", "VarialKickflip"),
    GestureTrickMapping::tTrickIntents("Hardflip", "InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("InwardHeelflip", "Hardflip"),
    GestureTrickMapping::tTrickIntents("PopShuvit", "FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("FSPopShuvit", "PopShuvit"),
    GestureTrickMapping::tTrickIntents("VarialKickflip", "VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("VarialHeelflip", "VarialKickflip"),
    GestureTrickMapping::tTrickIntents("Hardflip", "InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("InwardHeelflip", "Hardflip"),
    GestureTrickMapping::tTrickIntents("Kickflip", "Heelflip"),
    GestureTrickMapping::tTrickIntents("Heelflip", "Kickflip"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("PopShuvit", "FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("FSPopShuvit", "PopShuvit"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("PopShuvit", "FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("FSPopShuvit", "PopShuvit"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie")
};

/// Trick intents of kTailN90GestureTable.
// Dynamic initializer 0x841A6C40.
static const GestureTrickMapping::tTrickIntents kN90TailTrickTable[45] =
{
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("PopShuvit", "FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("FSPopShuvit", "PopShuvit"),
    GestureTrickMapping::tTrickIntents("VarialKickflip", "VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("VarialHeelflip", "VarialKickflip"),
    GestureTrickMapping::tTrickIntents("Hardflip", "InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("InwardHeelflip", "Hardflip"),
    GestureTrickMapping::tTrickIntents("360PopShuvit", "FS360PopShuvit"),
    GestureTrickMapping::tTrickIntents("FS360PopShuvit", "360PopShuvit"),
    GestureTrickMapping::tTrickIntents("360Flip", "Laserflip"),
    GestureTrickMapping::tTrickIntents("Laserflip", "360Flip"),
    GestureTrickMapping::tTrickIntents("360Hardflip", "360InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("360InwardHeelflip", "360Hardflip"),
    GestureTrickMapping::tTrickIntents("Kickflip", "Heelflip"),
    GestureTrickMapping::tTrickIntents("Heelflip", "Kickflip"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("PopShuvit", "FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("FSPopShuvit", "PopShuvit"),
    GestureTrickMapping::tTrickIntents("VarialKickflip", "VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("VarialHeelflip", "VarialKickflip"),
    GestureTrickMapping::tTrickIntents("Hardflip", "InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("InwardHeelflip", "Hardflip"),
    GestureTrickMapping::tTrickIntents("PopShuvit", "FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("FSPopShuvit", "PopShuvit"),
    GestureTrickMapping::tTrickIntents("VarialKickflip", "VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("VarialHeelflip", "VarialKickflip"),
    GestureTrickMapping::tTrickIntents("Hardflip", "InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("InwardHeelflip", "Hardflip"),
    GestureTrickMapping::tTrickIntents("Kickflip", "Heelflip"),
    GestureTrickMapping::tTrickIntents("Heelflip", "Kickflip"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("PopShuvit", "FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("FSPopShuvit", "PopShuvit"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("PopShuvit", "FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("FSPopShuvit", "PopShuvit"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie"),
    GestureTrickMapping::tTrickIntents("Ollie", "Ollie")
};

/// Trick intents of kNose90GestureTable.
// Dynamic initializer 0x841A7010.
static const GestureTrickMapping::tTrickIntents k90NoseTrickTable[45] =
{
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("N_PopShuvit", "N_FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FSPopShuvit", "N_PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_VarialKickflip", "N_VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("N_VarialHeelflip", "N_VarialKickflip"),
    GestureTrickMapping::tTrickIntents("N_Hardflip", "N_InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("N_InwardHeelflip", "N_Hardflip"),
    GestureTrickMapping::tTrickIntents("N_360PopShuvit", "N_FS360PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FS360PopShuvit", "N_360PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_360Flip", "N_Laserflip"),
    GestureTrickMapping::tTrickIntents("N_Laserflip", "N_360Flip"),
    GestureTrickMapping::tTrickIntents("N_360Hardflip", "N_360InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("N_360InwardHeelflip", "N_360Hardflip"),
    GestureTrickMapping::tTrickIntents("N_Kickflip", "N_Heelflip"),
    GestureTrickMapping::tTrickIntents("N_Heelflip", "N_Kickflip"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("N_PopShuvit", "N_FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FSPopShuvit", "N_PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_VarialKickflip", "N_VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("N_VarialHeelflip", "N_VarialKickflip"),
    GestureTrickMapping::tTrickIntents("N_Hardflip", "N_InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("N_InwardHeelflip", "N_Hardflip"),
    GestureTrickMapping::tTrickIntents("N_PopShuvit", "N_FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FSPopShuvit", "N_PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_VarialKickflip", "N_VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("N_VarialHeelflip", "N_VarialKickflip"),
    GestureTrickMapping::tTrickIntents("N_Hardflip", "N_InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("N_InwardHeelflip", "N_Hardflip"),
    GestureTrickMapping::tTrickIntents("N_Kickflip", "N_Heelflip"),
    GestureTrickMapping::tTrickIntents("N_Heelflip", "N_Kickflip"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("N_PopShuvit", "N_FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FSPopShuvit", "N_PopShuvit"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("N_PopShuvit", "N_FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FSPopShuvit", "N_PopShuvit"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie")
};

/// Trick intents of kNoseN90GestureTable.
// Dynamic initializer 0x841A73E0.
static const GestureTrickMapping::tTrickIntents kN90NoseTrickTable[45] =
{
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("N_PopShuvit", "N_FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FSPopShuvit", "N_PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_VarialKickflip", "N_VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("N_VarialHeelflip", "N_VarialKickflip"),
    GestureTrickMapping::tTrickIntents("N_Hardflip", "N_InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("N_InwardHeelflip", "N_Hardflip"),
    GestureTrickMapping::tTrickIntents("N_360PopShuvit", "N_FS360PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FS360PopShuvit", "N_360PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_360Flip", "N_Laserflip"),
    GestureTrickMapping::tTrickIntents("N_Laserflip", "N_360Flip"),
    GestureTrickMapping::tTrickIntents("N_360Hardflip", "N_360InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("N_360InwardHeelflip", "N_360Hardflip"),
    GestureTrickMapping::tTrickIntents("N_Kickflip", "N_Heelflip"),
    GestureTrickMapping::tTrickIntents("N_Heelflip", "N_Kickflip"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("N_PopShuvit", "N_FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FSPopShuvit", "N_PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_VarialKickflip", "N_VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("N_VarialHeelflip", "N_VarialKickflip"),
    GestureTrickMapping::tTrickIntents("N_Hardflip", "N_InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("N_InwardHeelflip", "N_Hardflip"),
    GestureTrickMapping::tTrickIntents("N_PopShuvit", "N_FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FSPopShuvit", "N_PopShuvit"),
    GestureTrickMapping::tTrickIntents("N_VarialKickflip", "N_VarialHeelflip"),
    GestureTrickMapping::tTrickIntents("N_VarialHeelflip", "N_VarialKickflip"),
    GestureTrickMapping::tTrickIntents("N_Hardflip", "N_InwardHeelflip"),
    GestureTrickMapping::tTrickIntents("N_InwardHeelflip", "N_Hardflip"),
    GestureTrickMapping::tTrickIntents("N_Kickflip", "N_Heelflip"),
    GestureTrickMapping::tTrickIntents("N_Heelflip", "N_Kickflip"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("N_PopShuvit", "N_FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FSPopShuvit", "N_PopShuvit"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("N_PopShuvit", "N_FSPopShuvit"),
    GestureTrickMapping::tTrickIntents("N_FSPopShuvit", "N_PopShuvit"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie"),
    GestureTrickMapping::tTrickIntents("Nollie", "Nollie")
};

/**
  \brief Fills the gesture maps of the seven groups from the gesture and trick tables (gesture name to its
         trick intents), and the held trick map (flip to its held version).
*/
// 0x82FDBF68
void GestureTrickMapping::Init()
{
    for (int i = 0; i < kNumGesturesPerGroup * 2; ++i)
    {
        kSquareGestureMap.insert(eastl::make_pair(Util::FastString<36>(kSquareGestureTable[i]), &kSquareTrickTable[i]));
        kTailGestureMap.insert(eastl::make_pair(Util::FastString<36>(kTailGestureTable[i]), &kTailTrickTable[i]));
        kNoseGestureMap.insert(eastl::make_pair(Util::FastString<36>(kNoseGestureTable[i]), &kNoseTrickTable[i]));
    }

    for (int i = 0; i < kNumGesturesPerGroup * 3; ++i)
    {
        k90TailGestureMap.insert(eastl::make_pair(Util::FastString<36>(kTail90GestureTable[i]), &k90TailTrickTable[i]));
        kN90TailGestureMap.insert(eastl::make_pair(Util::FastString<36>(kTailN90GestureTable[i]), &kN90TailTrickTable[i]));
        k90NoseGestureMap.insert(eastl::make_pair(Util::FastString<36>(kNose90GestureTable[i]), &k90NoseTrickTable[i]));
        kN90NoseGestureMap.insert(eastl::make_pair(Util::FastString<36>(kNoseN90GestureTable[i]), &kN90NoseTrickTable[i]));
    }

    kHeldGestureMap.insert(eastl::make_pair(Util::FastString<36>("Kickflip"), Util::FastString<36>("KickflipHold")));
    kHeldGestureMap.insert(eastl::make_pair(Util::FastString<36>("Heelflip"), Util::FastString<36>("HeelflipHold")));
    kHeldGestureMap.insert(eastl::make_pair(Util::FastString<36>("N_Kickflip"), Util::FastString<36>("N_KickflipHold")));
    kHeldGestureMap.insert(eastl::make_pair(Util::FastString<36>("N_Heelflip"), Util::FastString<36>("N_HeelflipHold")));
}

/**
  \brief Empties all the maps.
*/
// 0x82FD62F0
void GestureTrickMapping::DeInit()
{
    kSquareGestureMap.clear();
    kNoseGestureMap.clear();
    kTailGestureMap.clear();
    k90NoseGestureMap.clear();
    k90TailGestureMap.clear();
    kN90NoseGestureMap.clear();
    kN90TailGestureMap.clear();
    kHeldGestureMap.clear();
}

/**
  \brief Finds the first gesture of a group the action graph intents hold.
  \param actionGraphIntents  The action graph's intents.
  \param group               The gesture group to look in.
  \param mgIntents           Receives the gesture's trick intents (may be NULL).
  \return                    Whether a gesture of the group was found.
*/
// 0x82FDAE80
bool GestureTrickMapping::GetGestureIntents(const Sk8::Intents &actionGraphIntents, GestureTrickMapping::eGestureGroup group, GestureTrickMapping::tTrickIntents *mgIntents) const
{
    GestureMappingGroup::const_iterator it;
    GestureMappingGroup::const_iterator itEnd;
    const char *groupName;
    switch (group)
    {
        case eGestureGroup_Square:
            it = kSquareGestureMap.begin();
            itEnd = kSquareGestureMap.end();
            groupName = "Square";
            break;
        case eGestureGroup_Nose:
            it = kNoseGestureMap.begin();
            itEnd = kNoseGestureMap.end();
            groupName = "Nose";
            break;
        case eGestureGroup_Tail:
            it = kTailGestureMap.begin();
            itEnd = kTailGestureMap.end();
            groupName = "Tail";
            break;
        case eGestureGroup_90Nose:
            it = k90NoseGestureMap.begin();
            itEnd = k90NoseGestureMap.end();
            groupName = "90Nose";
            break;
        case eGestureGroup_90Tail:
            it = k90TailGestureMap.begin();
            itEnd = k90TailGestureMap.end();
            groupName = "90Tail";
            break;
        case eGestureGroup_N90Nose:
            it = kN90NoseGestureMap.begin();
            itEnd = kN90NoseGestureMap.end();
            groupName = "N90Nose";
            break;
        case eGestureGroup_N90Tail:
            it = kN90TailGestureMap.begin();
            itEnd = kN90TailGestureMap.end();
            groupName = "N90Tail";
            break;
        default:
            return false;
    }

    for (; it != itEnd; ++it)
    {
        if (actionGraphIntents.HasIntent(it->first))
        {
            if (mgIntents != NULL)
                *mgIntents = *it->second;

            if (kGestureMappingDebug)
            {
                char gestureName[Util::FastString<36>::MAX_SIZE];
                char mgIntent[Util::FastString<36>::MAX_SIZE];
                char mirroredMGIntent[Util::FastString<36>::MAX_SIZE];
                it->first.ToUpperString(gestureName);
                it->second->mMGIntent.ToUpperString(mgIntent);
                it->second->mMirroredMGIntent.ToUpperString(mirroredMGIntent);
                TheDebugOverlay::Get().DrawText2DPersistent(700, 400, xcore::tRGBA::kRed, false, 4, "(%s) Gesture Found: %s - %s, %s",
                                                            groupName, gestureName, mgIntent, mirroredMGIntent);
            }
            return true;
        }
    }
    return false;
}

/**
  \brief Whether the action graph intents hold a gesture of a group.
  \param actionGraphIntents  The action graph's intents.
  \param group               The gesture group to look in.
  \return                    Whether a gesture of the group was found.
*/
// 0x82FDBC90
bool GestureTrickMapping::HasTrickGesture(const Sk8::Intents &actionGraphIntents, GestureTrickMapping::eGestureGroup group) const
{
    return GetGestureIntents(actionGraphIntents, group, NULL);
}

/**
  \brief Looks up the held version of a trick (KickflipHold for Kickflip, ...).
  \param trickIntent  The trick intent.
  \param heldIntent   Receives the held trick intent when there is one.
  \return             Whether the trick has a held version.
*/
// 0x82FDBCA0
bool GestureTrickMapping::GetHeldTrickIntent(const Util::FastString<36> &trickIntent, Util::FastString<36> *heldIntent) const
{
    HeldMappingGroup::const_iterator it = kHeldGestureMap.find(trickIntent);
    if (it != kHeldGestureMap.end())
    {
        *heldIntent = it->second;
        return true;
    }
    return false;
}

} // namespace Skater
} // namespace Sk8
