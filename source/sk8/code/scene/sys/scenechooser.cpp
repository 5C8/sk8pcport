// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::SceneChooser: checks scene names and maps trick trigger names to the trickbook's
/// animations.

#include "scenechooser.h"

#include "scenebindirectory.h"
#include "scenemanagerimpl.h"
#include "ICE/runtime/common/icemath.h"
#include "scene/scenemanager.h"

/// Trick trigger names (the skater's trick names) and the trickbook animation each one plays, in
/// pairs: trigger, animation.
const char *gTrickStringConvert[204] = {
    "ollie", "Trickbook_Ollie_A01_0",
    "nollie", "Trickbook_Nollie_A01_0",
    "kickflip", "Trickbook_Kickflip_A01_0",
    "heelflip", "Trickbook_Heelflip_A01_0",
    "popshuvit", "Trickbook_Pop_Shuvit_A01_0",
    "fspopshuvit", "Trickbook_FS_Pop_Shuvit_A01_0",
    "n_kickflip", "Trickbook_Nol_Kickflip_A01_0",
    "n_heelflip", "Trickbook_Nol_Heelflip_A01_0",
    "n_popshuvit", "Trickbook_Nol_Pop_Shuvit_A01_0",
    "n_fspopshuvit", "Trickbook_Nol_FS_Pop_Shuvit_A01_0",
    "kickflip2", "Trickbook_Double_Kickflip_A01_0",
    "heelflip2", "Trickbook_Double_Heelflip_A01_0",
    "n_kickflip2", "Trickbook_Dbl_Nollie_Kickflip_A01_0",
    "n_heelflip2", "Trickbook_Dbl_Nollie_Heelflip_A01_0",
    "360popshuvit", "Trickbook_360_Pop_Shuvit_A01_0",
    "fs360popshuvit", "Trickbook_FS_360_Pop_Shuvit_A01_0",
    "n_360popshuvit", "Trickbook_Nol_360_Pop_Shuvit_A01_0",
    "n_fs360popshuvit", "Trickbook_Nol_FS_360_Popshuvt_A01_0",
    "LATEKICKFLIP", "Trickbook_Late_Kickflip_A01_0",
    "LATEHEELFLIP", "Trickbook_Late_Heelflip_A01_0",
    "LATEBACKFOOTKICKFLIP", "Trickbook_Backfoot_Kick_Flip_A01_0",
    "LATEBACKFOOTHEELFLIP", "Trickbook_Backfoot_Heel_Flip_A01_0",
    "LATEBSSHUV", "Trickbook_Late_Shuvit_A01_0",
    "LATEFSSHUV", "Trickbook_Late_FS_Shuvit_A01_0",
    "varialkickflip", "Trickbook_Varial_Kickflip_A01_0",
    "varialheelflip", "Trickbook_Varial_Heelflip_A01_0",
    "n_varialkickflip", "Trickbook_Nol_Varial_Kickflip_A01_0",
    "n_varialheelflip", "Trickbook_Nol_Varial_Heelflip_A01_0",
    "360flip", "Trickbook_360_Flip_A01_0",
    "laserflip", "Trickbook_Laser_Flip_A01_0",
    "n_360flip", "Trickbook_Nol_360_Flip_A01_0",
    "n_laserflip", "Trickbook_Nol_Laser_Flip_A01_0",
    "hardflip", "Trickbook_Hard_Flip_A01_0",
    "inwardheelflip", "Trickbook_Inward_Heelflip_A01_0",
    "n_hardflip", "Trickbook_Nol_Hardflip_A01_0",
    "n_inwardheelflip", "Trickbook_Nol_Inward_Heelflip_A01_0",
    "360hardflip", "Trickbook_360_Hardflip_A01_0",
    "360inwardheelflip", "Trickbook_360_Inward_Heelflip_A01_0",
    "n_360hardflip", "Trickbook_Nol_360_Hardflip_A01_0",
    "n_360inwardheelflip", "Trickbook_Nol_360_InwHeelflip_A01_0",
    "fsgrab", "Trickbook_FS_Grab_A01_0",
    "bsgrab", "Trickbook_BS_Grab_A01_0",
    "fsgrab_up", "Trickbook_Nosebone_A01_0",
    "fsgrab_left", "Trickbook_Stiffy_A01_0",
    "fsgrab_right", "Trickbook_Tuck_Knee_A01_0",
    "fsgrab_down", "Trickbook_Tailbone_A01_0",
    "bsgrab_up", "Trickbook_Melon_A01_0",
    "bsgrab_right", "Trickbook_Method_A01_0",
    "bsgrab_left", "Trickbook_Cross_Bone_A01_0",
    "bsgrab_down", "Trickbook_Japan_A01_0",
    "dblgrab", "Trickbook_Double_Grab_A01_0",
    "tailgrab", "Trickbook_Tail_Grab_A01_0",
    "nosegrab", "Trickbook_Nose_Grab_A01_0",
    "stalegrab", "Trickbook_Stale_Grab_A01_0",
    "mutegrab", "Trickbook_Mute_Grab_A01_0",
    "coffin", "Trickbook_Coffin_A01_0",
    "tailgrab_right", "Trickbook_FS_Shifty_Tail_Grab_A01_0",
    "tailgrab_left", "Trickbook_BS_Shifty_Tail_Grab_A01_0",
    "nosegrab_right", "Trickbook_FS_Shifty_Nose_Grab_A01_0",
    "nosegrab_left", "Trickbook_BS_Shifty_Nose_Grab_A01_0",
    "christ_air", "Trickbook_Christ_Air_A01_0",
    "nofoot_air", "Trickbook_No_Foot_Air_A01_0",
    "stalegrab_up", "Trickbook_Stale_Grab_Nosebone_A01_0",
    "stalegrab_left", "Trickbook_Stale_Grab_TuckKnee_A01_0",
    "stalegrab_down", "Trickbook_Stale_Grab_Tailbone_A01_0",
    "mutegrab_up", "Trickbook_Mute_Grab_Nosebone_A01_0",
    "mutegrab_left", "Trickbook_Mute_Grab_Tuck_Knee_A01_0",
    "mutegrab_down", "Trickbook_Mute_Grab_Tailbone_A01_0",
    "FS_50_50", "Trickbook_50_50_A01_0",
    "grind5_o", "Trickbook_5_0_A01_0",
    "rocketair", "Trickbook_Rocket_Air_A01_0",
    "FS_BOARD", "Trickbook_FS_Boardslide_A01_0",
    "BS_BOARD", "Trickbook_BS_Boardslide_A01_0",
    "FS_LIP", "Trickbook_FS_Lipslide_A01_0",
    "BS_LIP", "Trickbook_BS_Lipslide_A01_0",
    "BS_NOSEGRIND", "Trickbook_Nosegrind_A01_0",
    "FS_WILLY", "Trickbook_FS_Willy_A01_0",
    "BS_WILLY", "Trickbook_BS_Willy_A01_0",
    "FS_CROOK", "Trickbook_FS_Crooked_A01_0",
    "BS_CROOK", "Trickbook_BS_Crooked_A01_0",
    "FS_OVERCROOK", "Trickbook_FS_Overcrooks_A01_0",
    "BS_OVERCROOK", "Trickbook_BS_Overcrooks_A01_0",
    "FS_SALAD", "Trickbook_FS_Salad_A01_0",
    "BS_SALAD", "Trickbook_BS_Salad_A01_0",
    "FS_NOSESLIDE", "Trickbook_FS_Noseslide_A01_0",
    "BS_NOSESLIDE", "Trickbook_BS_Noseslide_A01_0",
    "FS_TAILSLIDE", "Trickbook_FS_Tailslide_A01_0",
    "BS_TAILSLIDE", "Trickbook_BS_Tailslide_A01_0",
    "FS_BLUNT", "Trickbook_FS_Bluntslide_A01_0",
    "BS_BLUNT", "Trickbook_BS_Bluntslide_A01_0",
    "FS_NOSEBLUNT", "Trickbook_FS_Nosebluntslide_A01_0",
    "BS_NOSEBLUNT", "Trickbook_BS_Nosebluntslide_A01_0",
    "FS_SMITH", "Trickbook_FS_Smith_A01_0",
    "BS_SMITH", "Trickbook_BS_Smith_A01_0",
    "FS_FEEBLE", "Trickbook_FS_Feeble_A01_0",
    "BS_FEEBLE", "Trickbook_BS_Feeble_A01_0",
    "fs_feeble_willie", "Trickbook_FS_Feeble_Willy_A01_0",
    "bs_feeble_willie", "Trickbook_BS_Feeble_Willy_A01_0",
    "slidetail", "Trickbook_FS_Tailslide_A01_0",
    "slidenose", "Trickbook_FS_Noseslide_A01_0",
    "slideboard", "Trickbook_FS_Boardslide_A01_0",
    "BS_5_O", "Trickbook_5_0_A01_0"
};

typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > SceneManagerSingleton;

namespace Sk8 {
namespace Scene {

enum
{
    /// Number of entries (two per trick) of gTrickStringConvert.
    kTrickStringConvertSize = sizeof(gTrickStringConvert) / sizeof(gTrickStringConvert[0])
};

/// Fills the trick map (Init).
// 0x82F7D8E8
SceneChooser::SceneChooser()
{
    Init();
}

// 0x82F6B280
SceneChooser::~SceneChooser()
{
}

/// Maps every trigger of gTrickStringConvert (pairs: trigger, animation) to its animation.
// 0x82F7C530
void SceneChooser::Init()
{
    for (int i = 0; i < kTrickStringConvertSize; i += 2)
    {
        AddTrickMapping(gTrickStringConvert[i], gTrickStringConvert[i + 1]);
    }
}

// 0x82F56CF8
void SceneChooser::Purge()
{
}

/// Maps a trigger name (ICE string hash) to an animation, unless the trigger is mapped already.
// 0x82F6DA48
void SceneChooser::AddTrickMapping(const char *triggerName, const char *animName)
{
    const unsigned int triggerHash = ::ICE::StringHash(eastl::basic_string<char, xcore::eastl_alloc<39> >(triggerName).c_str());
    if (mTrickAnimMap.find(triggerHash) == mTrickAnimMap.end())
    {
        mTrickAnimMap.insert(TrickAnimMap_t::value_type(triggerHash, animName));
    }
}

/// The scene hash of sceneName (sceneType is unused); an unknown name gives the default scene.
/// The scene player verifies every scene it is asked to play, so a missing scene plays the test
/// flythrough rather than nothing.
// 0x82F5CC68
unsigned int SceneChooser::VerifyScene(int sceneType, const char *sceneName)
{
    // A name the scene bin does not know falls back to this scene.
    const char *defaultScene = "TestFlythrough1";

    SceneBinDirectory *sceneDirectory = SceneManagerSingleton::Get().GetImpl()->Directory();
    unsigned int sceneHash = sceneDirectory->ConvertStringToSceneHash(sceneName);
    if (!sceneDirectory->IsSceneHashValid(sceneHash))
    {
        XCORE_PRINT("Scene", "[Scene] sceneName %s not valid, setting to default scene %s\n", sceneName, defaultScene);
        sceneHash = sceneDirectory->ConvertStringToSceneHash(defaultScene);
    }
    return sceneHash;
}

/// The trickbook animation of a trick trigger name ("" for an unknown trigger).
// 0x82F6DB38
const char *SceneChooser::ChooseTrick(const char *triggerName)
{
    static const char *emptyString = "";
    const char *animName = emptyString;
    const unsigned int triggerHash = ::ICE::StringHash(eastl::basic_string<char, xcore::eastl_alloc<39> >(triggerName).c_str());
    TrickAnimMap_t::iterator iter;
    iter = mTrickAnimMap.find(triggerHash);
    if (iter != mTrickAnimMap.end())
        animName = iter->second;
    XCORE_PRINT("Scene", "[Scene] ChooseTrick input %s output %s\n", triggerName, animName);
    return animName;
}

// 0x82F56D00
void SceneChooser::Dump()
{
}

} // namespace Scene
} // namespace Sk8
