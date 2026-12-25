// (c) Electronic Arts. All Rights Reserved.
/// \file PresentationObjects.cpp
/// The simulation, audio, camera and debug overlay presentation objects: what each submits of its
/// simulation source every frame, and how the presentation side restores (and blends) it.

#include "PresentationObjects.h"

#include "ai/skater/output/data/aiout.h"
#include "ai/skater/output/data/aiout_audio.h"
#include "assets/gameassetmanager.h"
#include "audio/audiosystem.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "be/be_profile.h"
#include "be/missions/be_missionmanager.h"
#include "camera/basiccamera.h"
#include "camera/cameramanager.h"
#include "camera/controllers/game/shoteditor.h"
#include "debug/debugshapes.h"
#include "EASTL/internal/smart_ptr.h"
#include "entity/actor.h"
#include "entity/iskatermotiongraph.h"
#include "ghost/ghost.h"
#include "input/inputsk8.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld/entity/pedestrian/pedstateout.h"
#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld/entity/vehicle/vehiclestateout.h"
#include "livingworld/livingworldmanager.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/sk8appman.h"
#include "physics/iphysical.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_audio.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_intents.h"
#include "physics/output/data/physout_scoring2.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/output/data/physout_trick.h"
#include "render/font/font.h"
#include "render/graphicsman.h"
#include "render/renderman.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "scaffold/core/input/inputpad.h"
#include "sim/sim.h"
#include "util/ptrutil.h"
#include "util/WorldPainter/layerman.h"

#include <string.h>
#if !defined(EA_PLATFORM_XENON)
#include "sk8pc/options.h"   // GetDebugOverlays (PC)
#endif

/// Attrib key of the "default" collection of an attribute class.
#define PRESOBJECTS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

/// No camera chosen yet (mCurrent before the first restore, and while there are no cameras).
#define PRESOBJECTS_NO_CURRENT_CAMERA 0xFFFFFFFFu

namespace Sk8 {

/// The audio character of each marquee skater recipe (indexed by Schema::eMarqueeRecipe).

Audio::eSk8Characters AudioPresentation::mSk8CharacterMap[45] = {
    Audio::eSk8Character_Player,
    Audio::eSk8Character_Chalmers,
    Audio::eSk8Character_Boulala,
    Audio::eSk8Character_TeenMale1,
    Audio::eSk8Character_Boykin,
    Audio::eSk8Character_Cole,
    Audio::eSk8Character_Haslam,
    Audio::eSk8Character_Mackay,
    Audio::eSk8Character_Way,
    Audio::eSk8Character_TeenFemale3,
    Audio::eSk8Character_Busenitz,
    Audio::eSk8Character_Dill,
    Audio::eSk8Character_Hsu,
    Audio::eSk8Character_Rattray,
    Audio::eSk8Character_Gonzales,
    Audio::eSk8Character_Caroll,
    Audio::eSk8Character_Duffy,
    Audio::eSk8Character_Rodriquez,
    Audio::eSk8Character_Ladd,
    Audio::eSk8Character_Gallant,
    Audio::eSk8Character_Dyrdek,
    Audio::eSk8Character_Smith,
    Audio::eSk8Character_Kennedy,
    Audio::eSk8Character_Eric,
    Audio::eSk8Character_Fabio,
    Audio::eSk8Character_Freeway,
    Audio::eSk8Character_Joel,
    Audio::eSk8Character_MikeHawk,
    Audio::eSk8Character_Sammy,
    Audio::eSk8Character_Shingo,
    Audio::eSk8Character_Slappy,
    Audio::eSk8Character_TeenMale1,
    Audio::eSk8Character_TeenMale1,
    Audio::eSk8Character_TeenMale2,
    Audio::eSk8Character_TeenMale3,
    Audio::eSk8Character_TeenMale1,
    Audio::eSk8Character_TeenMale2,
    Audio::eSk8Character_TeenMale3,
    Audio::eSk8Character_TeenMale1,
    Audio::eSk8Character_TeenMale3,
    Audio::eSk8Character_TeenMale2,
    Audio::eSk8Character_TeenMale3,
    Audio::eSk8Character_TeenFemale1,
    Audio::eSk8Character_TeenFemale2,
    Audio::eSk8Character_Max
};

} // namespace Sk8

/// The reverb region keys the audio knows (TestGlobalData keeps only global data with one of
/// them, or none).
unsigned __int64 verbhash[24] = {
    0xa2782d75a971cc8cull,
    0x407afa1d6c7cead8ull,
    0x676210d762d14388ull,
    0x9572128efda5c188ull,
    0x68a9e6020df2076dull,
    0x2c230a8614c360ebull,
    0xf84aca4e713dbcaeull,
    0x40109dd42ca2ff94ull,
    0x138da6eb38a4f705ull,
    0x51decb0978657bd2ull,
    0xbeefc8e3de04fbaeull,
    0xa40cd7a77e6c6572ull,
    0xd2659bde9978cc0bull,
    0x47ca971217c8a2e5ull,
    0xd91803a45ed11e5eull,
    0xc1b2248f0522a937ull,
    0x9339f7b7e0fe2167ull,
    0xeeff7316bf288e8ull,
    0xa8a5222e887419fcull,
    0x5f6f54244bf057f2ull,
    0xdd0b4df2d9681029ull,
    0x8e7b8d05e04c7bdfull,
    0x5754cd40481a8eb4ull,
    0xe0255966a05deed2ull
};
namespace Sk8 {

enum
{
    /// The simulation runs 60 ticks a second.
    kTicksPerMinute = 60 * 60,
    kTicksPerHour = 60 * kTicksPerMinute,

    /// The most vehicles and pedestrians near the camera the audio presentation submits.
    kMaxAudioVehicles = 10,
    kMaxAudioPedestrians = 30,

    /// The wheel landing impact levels ConvertToImpactLevelFromForce returns.
    kImpactLevel_L1 = 0,
    kImpactLevel_L2 = 1,
    kImpactLevel_L3 = 2,
};

/// Ranges (metres) around the camera of the vehicles and pedestrians the audio hears.
#define PRESOBJECTS_AUDIO_VEHICLE_RANGE 40.0f
#define PRESOBJECTS_AUDIO_PEDESTRIAN_RANGE 30.0f

typedef SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > > PresObjectsSimulation;
typedef SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> > PresObjectsAudioSystem;

/**
  \brief Starts with no data: one physics update per tick until the first restore.
*/
// 0x82E48760
#line 105
SimPresentation::SimPresentation()
    : mData(NULL),
      mDebugStringTime("Time: ")
{
}

/**
  \brief Submits the simulation's visual tick and its current update rate.
  \param provider  The data provider of this presentation object.
  \param obj_      The simulation.
*/
// 0x82E4BC98
#line 112
void SimPresentation::DoSubmit(DataSystem::DataProvider *provider, const Simulation *obj_) const
{


    XCORE_ASSERT(obj_);
    Data data;
    data.mTick = obj_->GetVisualGameTick();
    data.mLastKnownSimRate = obj_->GetCurrentUpdateRate();
    provider->SubmitValue(data);
}

/**
  \brief Restores the recorded tick and rate and shows them on the debug "Time:" line.
  \param restoredata  The recorded frames.
  \param percent      Unused: the tick is not blended.
*/
// 0x82E52688
#line 126
void SimPresentation::DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent)
{
    const void *frameData = restoredata.mRestoreDataContainer[0].pdata;
    mData = PtrUtil::GetPtr<Data>(frameData, 1);
    XCORE_ASSERT(mData);
    mPresentationStateData = *mData;

    // "(tick rate) hours:minutes:seconds" of the visual game time.
    char text[64];
    const unsigned int tick = mPresentationStateData.mTick;
    rw::core::stdc::Snprintf(text, sizeof(text), "(%u %0.4f) %02dh:%02dm:%02.2fs", tick, mPresentationStateData.mLastKnownSimRate,
                             tick / kTicksPerHour, (tick % kTicksPerHour) / kTicksPerMinute, (float)(tick % kTicksPerMinute) * kUpdateTime);
    mDebugStringTime.SetValue(text);
}

/**
  \brief Starts with no skaters, vehicles, pedestrians or global data, at normal game speed.
*/
// 0x82E4BD30
#line 164
AudioPresentation::AudioPresentation()
    : mGameSpeed(1.0f),
      mSkater(NULL),
      mLocal(NULL),
      mCount(0),
      mContactsAttrib(PRESOBJECTS_COLLECTION_DEFAULT, 0),
      mVehicle(NULL),
      mVehicleCount(0),
      mPedestrian(NULL),
      mPedestrianCount(0),
      mGlobalData(NULL),
      mValidGlobalData(false)
{
}

/**
  \brief The impact level of a wheel landing.
  \param value  The landing's impact strength.
  \return       kImpactLevel_L3 from the L3 minimum up, kImpactLevel_L2 from the L2 minimum up, else
                kImpactLevel_L1.
*/
// 0x82E487D8
#line 171
int AudioPresentation::ConvertToImpactLevelFromForce(float value) const
{
    if (value >= mContactsAttrib.Land_MinValueForL3_Impact())
        return kImpactLevel_L3;
    return value >= mContactsAttrib.Land_MinValueForL2_Impact() ? kImpactLevel_L2 : kImpactLevel_L1;
}

/**
  \brief Whether a trick scrapes the board (the shove-its and 360 flips, nollie or not).
  \param name  The trick's name.
  \return      true for one of those tricks.
*/
// 0x82E5E4D0
#line 180
bool AudioPresentation::TrickWithScrape(const Util::FastString<36> name) const
{
    static const Util::FastString<36> trick[] =
    {
        "PopShuvit", "FSPopShuvit", "360PopShuvit", "FS360PopShuvit",
        "N_PopShuvit", "N_FSPopShuvit", "N_360PopShuvit", "N_FS360PopShuvit",
        "360Flip", "N_360Flip",
    };

    for (unsigned int i = 0; i < sizeof(trick) / sizeof(trick[0]); ++i)
    {
        if (name == trick[i])
            return true;
    }
    return false;
}

/**
  \brief The trick type the audio plays for a trick: its index in the trick table, where the late,
         variant and numbered flips map to the trick they sound like.
  \param name  The trick's name.
  \return      The trick type, or -1 for a trick not in the table.
*/
// 0x82E64098
#line 203
int AudioPresentation::GetTrickType(const Util::FastString<36> name) const
{
    static const Util::FastString<36> trick[48] =
    {
        "Kickflip", "Heelflip", "PopShuvit", "FSPopShuvit", "VarialKickflip", "VarialHeelflip",
        "Hardflip", "InwardHeelflip", "360PopShuvit", "FS360PopShuvit", "360Flip", "Laserflip",
        "360Hardflip", "360InwardHeelflip",
        "N_Kickflip", "N_Heelflip", "N_PopShuvit", "N_FSPopShuvit", "N_VarialKickflip", "N_VarialHeelflip",
        "N_Hardflip", "N_InwardHeelflip", "N_360PopShuvit", "N_FS360PopShuvit", "N_360Flip", "N_Laserflip",
        "N_360Hardflip", "N_360InwardHeelflip",
        "Ollie", "Nollie",
        "latebackfootheelflip", "latebackfootkickflip", "latebsshuv", "latefsshuv", "lateheelflip", "latekickflip",
        "kickflip2", "kickflip3", "heelflip2", "heelflip3", "n_heelflip2", "n_heelflip3",
        "n_kickflip2", "n_kickflip3", "kickflip4", "heelflip4", "n_heelflip4", "n_kickflip4",
    };

    int type;
    for (type = 0; type < 48; ++type)
    {
        if (name == trick[type])
            break;
    }
    if (type == 48)
        type = -1;

    // The late and numbered flips play the sound of the trick they are based on.
    switch (type)
    {
    case 30: case 40: case 41: case 46:
        return 15;      // N_Heelflip
    case 31: case 42: case 43: case 47:
        return 14;      // N_Kickflip
    case 32: case 33:
        // The late shove-its map to latebackfootheelflip (30), itself a late trick: the shipped table
        // has no shove-it entry here (kept as the binary has it).
        return 30;
    case 34: case 38: case 39: case 45:
        return 1;       // Heelflip
    case 35: case 36: case 37: case 44:
        return 0;       // Kickflip
    }
    return type;
}

/**
  \brief Submits the audio state of the frame: the global data (sound region keys around the local
         skater, challenge, ranks, game mode), every skater's board, body, contact, trick, score and
         AI state, and the vehicles and pedestrians near the game camera.
  \param provider  The data provider of this presentation object.
  \param obj_      The skater manager.
*/
// 0x82E80B58
#line 364
void AudioPresentation::DoSubmit(DataSystem::DataProvider *provider, const SkaterManager *obj_) const
{
    PROFILE_SCOPE(Sk8_AudioPresentation_Submit);

    XCORE_ASSERT(obj_);


    unsigned int count = obj_->GetCount();
    XCORE_ASSERT(count <= PLAYER_COUNT);

    SkaterData skaterData[PLAYER_COUNT];
    rw::core::stdc::MemClear(skaterData, sizeof(skaterData));

    VehicleData vehicleData[kMaxAudioVehicles];
    rw::core::stdc::MemClear(vehicleData, sizeof(vehicleData));

    PedestrianData pedestrianData[kMaxAudioPedestrians];
    rw::core::stdc::MemClear(pedestrianData, sizeof(pedestrianData));

    // What the global data takes from the local skater and the back end.
    rw::math::vpu::Vector3 hipsPos(0.0f, 0.0f, 0.0f);
    bool isprovidinginput = false;
    BE::ProfileBackEnd::eProgressionRank herorank = BE::ProfileBackEnd::eProgressionRank_Unknown;
    BE::ProfileBackEnd::eProgressionRank antiherorank = BE::ProfileBackEnd::eProgressionRank_Unknown;
    BE::CommonBackEnd::GameMode mode = BE::CommonBackEnd::GM_TotalModes;
    bool isnetworkgame = false;
    if (BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME) != NULL)
    {
        BE::CommonBackEnd::GameInfo &gameInfo = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo();
        isnetworkgame = gameInfo.isNetworkGame;
        mode = gameInfo.gameMode;
    }

    for (unsigned int i = 0; i < count; ++i)
    {
        SkaterData &data = skaterData[i];
        const Actor *actor = obj_->GetActor(i);
        const Physics::IPhysical *physical = UCOM::QueryInterface<Physics::IPhysical>(actor);
        const Physics::PhysOut *physOut = physical->GetPhysOut();

        data.playerIndex = i;
        data.local = actor->GetPlayerID() == obj_->GetLocalIndex();
        data.ghosted = false;
        if (obj_->GetGhost() != NULL && actor->GetPlayerID() == obj_->GetGhost()->GetSimPlayerID())
            data.ghosted = true;

        if (data.local)
        {
            BE::ProfileBackEnd *profile = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
            hipsPos = GetPhysOutVar(physical->GetPhysOut(), Skeleton, SkeletonHipsPos);
            isprovidinginput = GetPhysOutVar(physOut, Intents, IsPlayerProvidingInput);
            if (profile != NULL)
            {
                herorank = profile->GetHeroRank();
                antiherorank = profile->GetAntiHeroRank();
            }
        }

        // Offline the skater's voice follows the marquee skater the player picked.
        data.character = Audio::eSk8Character_Player;
        if (!isnetworkgame)
        {
            BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
            if (players != NULL)
                data.character = PresAudioCharacter(players->GetPlayerCharacter(actor->GetPlayerID()));
        }

        const Physics::PhysOut_SkateboardReckoning *reckoning = physOut->GetSkateboardReckoning();
        const Physics::PhysOut_SkateboardMotion *motion = physOut->GetSkateboardMotion();
        const Physics::PhysOut_Air *air = physOut->GetAir();
        const Physics::PhysOut_Skeleton *skeleton = physOut->GetSkeleton();
        const Physics::PhysOut_Collision *collision = physOut->GetCollision();
        const Physics::PhysOut_State *state = physOut->GetState();
        const Physics::PhysOut_Ground *ground = physOut->GetGround();
        const Physics::PhysOut_SystemReckoning *systemReckoning = physOut->GetSystemReckoning();
        const Physics::PhysOut_Audio *audio = physOut->GetAudio();
        const Physics::PhysOut_Trick *trick = physOut->GetTrick();
        const Physics::PhysOut_Scoring2 *scoring = physOut->GetScoring2();

        data.skaterPos = skeleton->GetSkeletonHipsPos();
        data.skaterLook = skeleton->GetSkeletonHipsLook();
        data.skaterVel = systemReckoning->GetCentreOfMassVelocity();
        data.boardPos = reckoning->GetDeckPosition();
        data.boardLook = reckoning->GetDeckNoseDir();
        data.boardVel = motion->GetDeckVelocity();
        data.numWheelsOnGround = collision->GetNumWheelsInContact();
        data.isPushing = state->GetIsPhysicallyPushing();
        data.isGenerallyPushing = state->GetIsGenerallyPushing();
        data.boardSpeed = motion->GetSkateboardSurfaceSpeed();
        data.playerSpeed = rw::math::vpu::Abs(rw::math::vpu::Magnitude(systemReckoning->GetCentreOfMassVelocity()));
        data.deckTilt = motion->GetDeckTilt();
        data.turn = ground->GetTurn();
        data.inAir = air->GetIsSkateboardAirborne();
        data.footBreaking = state->GetIsFootBraking();
        data.manualBreaking = state->GetIsManualBraking();
        data.isManual = state->GetIsManual();
        data.isRailGrind = audio->GetIsGrinding();
        data.grindType = audio->GetGrindType();
        data.grindImpact = audio->GetGrindImpactSpeed();
        data.wheelSlide = audio->GetWheelSlide();
        data.timeInAir = air->GetTimeInKnownAir();
        data.timeToLand = air->GetTrajCollisionTime();
        data.jumpHeight = air->GetJumpHeight();
        data.playerAngularVel = rw::math::vpu::Magnitude(skeleton->GetSkeletonTorsoAngularVel());

        data.isPerformingTrick = trick->GetCurrentTrickName() != Physics::AnimOutTrickData::kInvalidTrick;
        if (data.isPerformingTrick)
        {
            data.isTrickWithScrape = TrickWithScrape(trick->GetCurrentTrickName());
            data.trickType = GetTrickType(trick->GetCurrentTrickName());
        }

        for (int wheel = 0; wheel < Physics::WHEEL_NUM; ++wheel)
            data.wheelPos[wheel] = reckoning->GetWheelPos((Physics::eWheelIndex)wheel);

        // Each wheel that landed this frame, with the level of its impact.
        const Physics::tWheelLanding &landing = audio->GetWheelLanding();
        data.flLanded = landing.mLanded[Physics::WHEEL_FRONT_LEFT];
        if (data.flLanded)
            data.flLevel = ConvertToImpactLevelFromForce(landing.mImpactStrength[Physics::WHEEL_FRONT_LEFT]);
        data.frLanded = landing.mLanded[Physics::WHEEL_FRONT_RIGHT];
        if (data.frLanded)
            data.frLevel = ConvertToImpactLevelFromForce(landing.mImpactStrength[Physics::WHEEL_FRONT_RIGHT]);
        data.rlLanded = landing.mLanded[Physics::WHEEL_REAR_LEFT];
        if (data.rlLanded)
            data.rlLevel = ConvertToImpactLevelFromForce(landing.mImpactStrength[Physics::WHEEL_REAR_LEFT]);
        data.rrLanded = landing.mLanded[Physics::WHEEL_REAR_RIGHT];
        if (data.rrLanded)
            data.rrLevel = ConvertToImpactLevelFromForce(landing.mImpactStrength[Physics::WHEEL_REAR_RIGHT]);

        // -1 except while the skater starts a jump.
        data.jumpFraction = -1.0f;
        if (air->GetIsStartingToJump())
            data.jumpFraction = audio->GetJumpFraction();

        data.deckLocalXYZAngularSpeed = audio->GetDeckLocalXYZAngularSpeed();
        data.skeletonCollisionInfo = audio->GetAveragedSkeletonCollisionInfo();
        data.isWipingOut = state->GetIsWipingOut();
        data.isWipeOutOver = skeleton->GetIsWipeoutOver();
        data.frontTruckInContact = collision->GetIsFrontTruckInContact();
        data.backTruckInContact = collision->GetIsBackTruckInContact();
        data.deckInContact = collision->GetIsDeckInContact();

        for (unsigned int wheel = 0; wheel < Physics::WHEEL_NUM; ++wheel)
        {
            data.wheelMaterial[wheel] = PresObjectsAudioSystem::Get().GetAudioMaterial(collision->GetWheelAudioSurfaceType((Physics::eWheelIndex)wheel));
            data.surfacePattern[wheel] = collision->GetWheelSurfacePattern((Physics::eWheelIndex)wheel);
        }
        data.frontTruckMaterial = PresObjectsAudioSystem::Get().GetAudioMaterial(collision->GetFrontTruckAudioSurfaceType());
        data.backTruckMaterial = PresObjectsAudioSystem::Get().GetAudioMaterial(collision->GetBackTruckAudioSurfaceType());
        data.deckMaterial = PresObjectsAudioSystem::Get().GetAudioMaterial(collision->GetDeckAudioSurfaceType());
        data.grindMaterial = PresObjectsAudioSystem::Get().GetAudioMaterial(audio->GetGrindAudioSurfaceType());
        data.deckSlideSpeed = collision->GetDeckSlideSpeed();
        data.deckContactForce = audio->GetAveragedDeckContactForce();
        data.leftFootOnDeck = skeleton->GetIsLeftFootOnDeck();
        data.rightFootOnDeck = skeleton->GetIsRightFootOnDeck();

        // The feet's speeds in deck space: up/down, and the larger of the two horizontal ones.
        const rw::math::vpu::Vector3 &leftFootVel = skeleton->GetSkeletonFootLVelDeckSpace();
        const rw::math::vpu::Vector3 &rightFootVel = skeleton->GetSkeletonFootRVelDeckSpace();
        data.leftFootYSpeed = fabsf(leftFootVel.GetY());
        data.rightFootYSpeed = fabsf(rightFootVel.GetY());
        data.leftFootAngularSpeed = rw::math::fpu::Max(fabsf(leftFootVel.GetX()), fabsf(leftFootVel.GetZ()));
        data.rightFootAngularSpeed = rw::math::fpu::Max(fabsf(rightFootVel.GetX()), fabsf(rightFootVel.GetZ()));
        data.boardUp = reckoning->GetEffectiveTransform().GetY();
        data.wheelHardness = motion->GetWheelHardness() < 0.5f;
        data.isGrabbingLeft = skeleton->GetIsGrabbingLeft();
        data.isGrabbingRight = skeleton->GetIsGrabbingRight();
        data.isReverting = state->GetIsReverting();

        const int bankedPointChange = scoring->GetBankedPointChangeThisFrame();
        if (bankedPointChange > 0)
            data.score = bankedPointChange;
        data.announcerscore = scoring->GetAudioBankedPointChange();
        data.linescore = scoring->GetLineScore();
        data.wipedoutTrickScore = scoring->GetWipedoutTrickScore();
        const bool justWipedOut = scoring->GetJustWipedOut();
#line 621
        if (bankedPointChange > 0 || justWipedOut || data.wipedoutTrickScore > 0)
            XCORE_PRINT("Audio", "[AUDIOSIM] skaterID=%d, bankedPointChange=%d, justWipedOut=%d, wipedoutTrickScore=%d\n", actor->GetPlayerID(), bankedPointChange, justWipedOut, data.wipedoutTrickScore);

        // What the AI skater does and saw happen to the local skater.
        const Actor *skater = obj_->GetActor(i);
        const Actor *localSkater = obj_->GetLocal();
        const AI::AIOut *aiOut = skater->GetAIOut();
        const int localIndex = obj_->GetLocalIndex();
        data.isAvoidingByBraking = false;
        data.isAvoidingByTurning = false;
        data.isCelebrating = false;
        data.wipeoutSeen = false;
        data.respawnSeen = false;
        data.bigTrickSeen = false;
        data.bigTrickCompleted = false;
        data.canSeePlayer = false;
        if (skater != localSkater && localSkater != NULL)
            data.canSeePlayer = skater->CanSeeSkater(localSkater);

        data.absorptionCompression = skeleton->GetAbsorptionCompression();
        if (aiOut != NULL)
        {
            const AI::AIOut_Audio *aiAudio = aiOut->GetAudio();
            data.isAvoidingByBraking = aiAudio->GetIsAvoidingByBraking();
            data.isAvoidingByTurning = aiAudio->GetIsAvoidingByTurning();
            data.isCelebrating = aiAudio->GetIsCelebrating();
            if (aiAudio->GetWipeoutSeen() && aiAudio->GetWipeoutSeenActorIndex() == localIndex)
                data.wipeoutSeen = true;
            if (aiAudio->GetRespawnSeen() && aiAudio->GetRespawnSeenActorIndex() == localIndex)
                data.respawnSeen = true;
            if (aiAudio->GetBigTrickSeen() && aiAudio->GetBigTrickSeenActorIndex() == localIndex)
                data.bigTrickSeen = true;
            data.bigTrickCompleted = aiAudio->GetBigTrickCompleted();
        }
    }

    // The sound regions (emitters, ambience, reverb) the world painter has at the local skater.
    SK8_ONLINE(Sk8Online::WatchedAudioHips(reinterpret_cast<float *>(&hipsPos));)   // online: a watched player's
    GlobalData globalData;
    globalData.globalStamp = mGlobalStamp;
    const rw::math::vpu::Vector2 xzPos(hipsPos.X(), hipsPos.Z());
    globalData.emitterKey = PresObjectsSimulation::Get().GetWorldPainter().GetAttribData(WorldPainter::eAudio_Emitters, xzPos, NULL);
    globalData.ambienceKey = PresObjectsSimulation::Get().GetWorldPainter().GetAttribData(WorldPainter::eAudio_Ambience, xzPos, NULL);
    globalData.reverbKey = PresObjectsSimulation::Get().GetWorldPainter().GetAttribData(WorldPainter::eAudio_Reverb, xzPos, NULL);
    globalData.challengeType = BE::MissionBackEndManager::GetActiveMissionType();
    globalData.isPlayerProvidingInput = isprovidinginput;
    globalData.heroRank = herorank;
    globalData.antiHeroRank = antiherorank;
    globalData.isInOnlineGame = isnetworkgame;
    globalData.gameMode = mode;
    provider->SubmitValue(globalData);

    SK8_ONLINE(count = Sk8Online::AddRemoteAudio(skaterData, count);)
    provider->SubmitValue(count);
    if (count != 0)
        provider->SubmitArray(skaterData, count);

    // The vehicleData and pedestrianData the audio hears: those near the game camera.
    LivingWorld::Manager &livingWorld = PresObjectsSimulation::Get().GetLivingWorldManager();
    const rw::math::vpu::Vector3 cameraPos3D = PresObjectsSimulation::Get().GetCameraManager().GetCamera(Camera::CameraManager::eCameraID_Game)->GetPosition();
    const rw::math::vpu::Vector2 cameraPos2D(cameraPos3D.X(), cameraPos3D.Z());

    ILivingEntity *vehicleList[kMaxAudioVehicles];
    float vehicleDistanceToCameraList[kMaxAudioVehicles];
    unsigned int numVehiclesAround = 0;
    count = 0;
    livingWorld.GetVehiclesWithinRange(cameraPos2D, PRESOBJECTS_AUDIO_VEHICLE_RANGE, kMaxAudioVehicles, vehicleList, vehicleDistanceToCameraList, numVehiclesAround);
    if (numVehiclesAround != 0 && vehicleList[0] != NULL)
    {
        count = numVehiclesAround;
        for (unsigned int i = 0; i < count; ++i)
        {
            const tVehicleStateOut state = static_cast<Vehicle *>(vehicleList[i])->GetVehicleState();
            const float distance = vehicleDistanceToCameraList[i];
            VehicleData &data = vehicleData[i];
            data.vehicleStamp = mVehicleStamp;
            data.acceleration = state.mAcceleration;
            data.speed = state.mSpeed;
            data.distanceToCamera = distance;
            data.hornState = state.mHornState;
            data.vehicleID = state.GetID();
            data.isSkidding = state.mIsSkidding;
            data.engineKey = state.GetEngineKey();
        }
    }
    provider->SubmitValue(count);
    if (count != 0)
        provider->SubmitArray(vehicleData, count);

    ILivingEntity *pedestrianList[kMaxAudioPedestrians];
    float pedestrainDistanceList[kMaxAudioPedestrians];
    unsigned int numPedestriansAround = 0;
    count = 0;
    livingWorld.GetPedestriansWithinRange(cameraPos2D, PRESOBJECTS_AUDIO_PEDESTRIAN_RANGE, kMaxAudioPedestrians, pedestrianList, pedestrainDistanceList, numPedestriansAround);
    if (numPedestriansAround != 0 && pedestrianList[0] != NULL)
    {
        count = numPedestriansAround;
        for (unsigned int i = 0; i < count; ++i)
        {
            ILivingEntity *entity = pedestrianList[i];
            if (entity != NULL)
            {
                const PedStateOut state = static_cast<Pedestrian *>(entity)->GetStateOut();
                const float distance = pedestrainDistanceList[i];
                PedestrianData &data = pedestrianData[i];
                data.pedestrianStamp = mPedestrianStamp;
                data.distance = distance;
                data.isStopped = state.bIsStopped;
                data.isLeftFootInContact = state.bLeftFootDown;
                data.isRightFootInContact = state.bRightFootDown;
#line 791
                data.pedestrianID = state.GetEntityID();
                XCORE_ASSERT(data.pedestrianID != 0);
                data.speed = rw::math::vpu::Magnitude(state.GetVelocity());
                data.pedestrianKey = state.GetPedestrianKey();
                const Audio::ePedestrianAudioState audioState = state.GetAudioState();
                data.state = audioState;

                // Running, fleeing and chasing (or chased by) security count as jogging.
                data.isJog = audioState == Audio::ePedestrianAudioState_PedestrianRunFromHonker ||
                             audioState == Audio::ePedestrianAudioState_PedestrianRunFastDefault ||
                             audioState == Audio::ePedestrianAudioState_PedestrianRunMedDefault ||
                             audioState == Audio::ePedestrianAudioState_PedestrianRunDefault ||
                             audioState == Audio::ePedestrianAudioState_PedestrianFleeDefault ||
                             audioState == Audio::ePedestrianAudioState_SecurityChaseStarted ||
                             audioState == Audio::ePedestrianAudioState_SecurityAttemptTakeDown ||
                             audioState == Audio::ePedestrianAudioState_SecurityAlmostCaught ||
                             audioState == Audio::ePedestrianAudioState_SecurityReturnToGuardArea;
                data.wasPlayerCollision = state.mbWasPlayerCollision;
            }
        }
    }
    provider->SubmitValue(count);
    if (count != 0)
        provider->SubmitArray(pedestrianData, count);
}

/**
  \brief Restores the recorded frame: global data (kept while it is valid), skaterData (and the local
         one), vehicleData and pedestrianData; the skaterData' wheel positions are blended with the previous
         recorded frame's.
  \param restoredata  The recorded frames: [0] this frame, [1] the previous one.
  \param percent      How far playback is from the previous frame to this one.
*/
// 0x82E52800
#line 821
void AudioPresentation::DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent)
{
    mGameSpeed = restoredata.GetRestoreRate();
    mIsRewinding = restoredata.IsRewinding();

    // The frame as DoSubmit wrote it: global data, then each count and its array.
    const void *frameData = restoredata.mRestoreDataContainer[0].pdata;
    mGlobalData = PtrUtil::GetPtr<GlobalData>(frameData, 1);
    XCORE_ASSERT(mGlobalData->globalStamp == mGlobalStamp);
    TestGlobalData();

    mCount = *PtrUtil::GetPtr<unsigned int>(frameData, 1);
    mSkater = mCount != 0 ? PtrUtil::GetPtr<SkaterData>(frameData, mCount) : NULL;
    mLocal = NULL;
    for (unsigned int i = 0; i < mCount; ++i)
    {
        if (mSkater[i].local)
        {
            mLocal = &mSkater[i];
            break;
        }
    }

    mVehicleCount = *PtrUtil::GetPtr<unsigned int>(frameData, 1);
    mVehicle = mVehicleCount != 0 ? PtrUtil::GetPtr<VehicleData>(frameData, mVehicleCount) : NULL;
    for (unsigned int i = 0; i < mVehicleCount; ++i)
    {
#line 850
        XCORE_ASSERT(mVehicle[i].vehicleStamp == mVehicleStamp);
    }

    mPedestrianCount = *PtrUtil::GetPtr<unsigned int>(frameData, 1);
    mPedestrian = mPedestrianCount != 0 ? PtrUtil::GetPtr<PedestrianData>(frameData, mPedestrianCount) : NULL;
    for (unsigned int i = 0; i < mPedestrianCount; ++i)
    {
#line 857
        XCORE_ASSERT(mPedestrian[i].pedestrianStamp == mPedestrianStamp);
    }

    // The skaters of the previous frame, past its global data.
    const void *prevFrameData = restoredata.mRestoreDataContainer[1].pdata;
    PtrUtil::GetPtr<GlobalData>(prevFrameData, 1);
    const int prevCount = *PtrUtil::GetPtr<int>(prevFrameData, 1);
    const SkaterData *prevSkaters = prevCount != 0 ? PtrUtil::GetPtr<SkaterData>(prevFrameData, prevCount) : NULL;

    for (unsigned int i = 0; i < mCount; ++i)
    {
        const SkaterData &skater = GetSkater(i);
        mInterpolatedSkater[i] = skater;
        for (int j = 0; j < prevCount; ++j)
        {
            const SkaterData prevSkater = prevSkaters[j];
            if (skater.playerIndex == prevSkater.playerIndex)
            {
                for (unsigned int wheel = 0; wheel < 4; ++wheel)
                    mInterpolatedSkater[i].wheelPos[wheel] = rw::math::vpu::Lerp(prevSkater.wheelPos[wheel], skater.wheelPos[wheel], percent);
            }
        }
    }
}

/**
  \brief Keeps a copy of the restored global data when its reverb key is a known one (or none).
*/
// 0x82E48EC0
#line 915
void AudioPresentation::TestGlobalData()
{
    bool isKnownReverb = false;
    for (int i = 0; i < 24; ++i)
    {
        if (mGlobalData->reverbKey == verbhash[i])
            isKnownReverb = true;
    }
    if (mGlobalData->reverbKey == 0)
        isKnownReverb = true;

    if (!isKnownReverb)
    {
#line 931
        XCORE_ASSERT(0);
        return;
    }
    mGlobalDataBackup = *mGlobalData;
    mValidGlobalData = true;
}

/**
  \brief Creates the shot editor's camera and registers the camera with the scene graph (for its
         debug drawing); no camera is current until the first restore.
*/
// 0x82E52C88
#line 949
CameraPresentation::CameraPresentation()
    : mManualCamMutex(NULL, true),
      mCount(0),
      mRenderAttribs(PRESOBJECTS_COLLECTION_DEFAULT, 0),
      mDebugAttribs(PRESOBJECTS_COLLECTION_DEFAULT, 0),
      mCurrent(PRESOBJECTS_NO_CURRENT_CAMERA),
      mManualCamEnabled(false),
      mShotCamEnabled(false),
      mEnableObserverCam(false)
{
    mShotEditorCamera.reset(new (kMemCategory_Camera, "BasicCamera", EA::Allocator::MEM_PERM) Camera::BasicCamera);

    mICECameraActive = false;
    mICEFirstFrame = false;
    mICEMatrix = rw::math::vpu::GetMatrix44Affine_Identity();
    mICEMatrixPrevious = rw::math::vpu::GetMatrix44Affine_Identity();
    mICEFOV = 30.0f;
    mICENearPlane = 0.2f;
    mICELetterBoxHeight = 0.0f;
    mICEDOFDepth = 0.0f;
    mICEDOFFocalDistance = 0.0f;
    mICEDOFBlurFalloff = 0.0f;
    mICEDOFBlurIntensity = 0.0f;
    camLetterBoxHeight = 0.0f;
    camDOFDepth = 0.0f;
    camDOFFocalDistance = 0.0f;
    camDOFBlurFalloff = 0.0f;
    camDOFBlurIntensity = 0.0f;

    Render::RenderMan::Get()->TemporaryGetSceneGraph().Add(this);
}

/**
  \brief Unregisters the camera from the scene graph.
*/
// 0x82E52F00
#line 981
CameraPresentation::~CameraPresentation()
{
    Render::RenderMan::Get()->TemporaryGetSceneGraph().Remove(this);
}

/**
  \brief Submits the frames of the active cameras, each with the manager's camera index override.
  \param provider  The data provider of this presentation object.
  \param obj_      The camera manager.
*/
// 0x82E56ED8
#line 988
void CameraPresentation::DoSubmit(DataSystem::DataProvider *provider, const Camera::CameraManager *obj_) const
{
    PROFILE_SCOPE(Sk8_CameraPresentation_Submit);

    XCORE_ASSERT(obj_);

    unsigned int count = obj_->GetNumActiveCameras();
    Camera::CameraFrame frame[MAX_CAMERAS];
    for (unsigned int i = 0; i < count; ++i)
    {
        frame[i] = obj_->GetCameraFrame(i);
        frame[i].SetCameraIndexOverride(obj_->GetCameraIndexOverride());
    }
    SK8_ONLINE(Sk8Online::SubmitCameraFrames(frame, count);)

#line 1003
    XCORE_ASSERT(count <= MAX_CAMERAS);
    provider->SubmitValue(count);
    provider->SubmitArray(frame, count);
}

} // namespace Sk8

#line 1009
static cVarBoolRef kSmoothDebugRendering("Physics_Debug", "kSmoothDebugRendering", "Smooth Debug Rendering", false, NULL);

namespace Sk8 {

/**
  \brief Restores the camera frames, blended between this recorded frame and the previous one (hard cuts
         are not blended), keeps the current camera index in range and, while the manual camera is
         off, has it follow the current camera.
  \param restoredata  The recorded frames: [0] this frame, [1] the previous one.
  \param percent      How far playback is from the previous frame to this one.
*/
// 0x82E52FD8
#line 1013
void CameraPresentation::DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent)
{
    const void *frameData = restoredata.mRestoreDataContainer[0].pdata;
    mCount = *PtrUtil::GetPtr<unsigned int>(frameData, 1);
    const Camera::CameraFrame *frames = mCount != 0 ? PtrUtil::GetPtr<Camera::CameraFrame>(frameData, mCount) : NULL;

    const void *prevFrameData = restoredata.mRestoreDataContainer[1].pdata;
    mCount = *PtrUtil::GetPtr<unsigned int>(prevFrameData, 1);
    const Camera::CameraFrame *prevFrames = mCount != 0 ? PtrUtil::GetPtr<Camera::CameraFrame>(prevFrameData, mCount) : NULL;

    if (prevFrames != NULL && frames != NULL)
    {
        if (!kSmoothDebugRendering)
        {
            for (unsigned int i = 0; i < mCount; ++i)
            {
                // A hard cut takes the frame on the side playback moves to as it is.
                float interpolation;
                if (frames[i].GetHardCut())
                    interpolation = restoredata.IsRewinding() ? 0.0f : 1.0f;
                else
                    interpolation = percent;
                mInterpolatedData[i] = Camera::CameraFrame(prevFrames[i], frames[i], interpolation);
            }
        }
        else
        {
            // The console variable turns the blending off: the recorded frames are shown as they are.
            for (unsigned int i = 0; i < mCount; ++i)
                mInterpolatedData[i] = frames[i];
        }
    }

    if (mCount != 0)
    {
        mCurrent = mCurrent == PRESOBJECTS_NO_CURRENT_CAMERA ? 0 : mCurrent % mCount;
        if (!mManualCamEnabled && mCount > 1)
            mManualCam = mInterpolatedData[mCurrent];
    }
    else
    {
        mCurrent = PRESOBJECTS_NO_CURRENT_CAMERA;
    }
}

/**
  \brief Turns the shot editor camera on (creating the shot editor on the game camera controller and
         turning the manual camera off) or off (deleting the shot editor).
  \param bEnable  Whether the shot editor camera is on.
  \param sim      The simulation (needed to turn it on).
*/
// 0x82E53368
#line 1083
void CameraPresentation::SetShotEditorCamMode(bool bEnable, const Simulation *sim)
{
    if (bEnable == mShotCamEnabled)
        return;

    if (bEnable)
    {
#line 1092
        XCORE_ASSERT(sim);
        mShotEditor.reset(new (kMemCategory_Camera, "ShotEditor", EA::Allocator::MEM_PERM) Camera::ShotEditor(mShotEditorCamera.get(), sim->GetCameraManager().GetPrimaryGameCameraController()));
        mShotEditor->CreateShotGroupMenuItems();
        mShotEditor->ResetControls();
        SetManualCamMode(false);
    }
    else
    {
        mShotEditor.reset(NULL);
    }
    mShotCamEnabled = bEnable;
}

/**
  \brief Turns the manual (debug) camera on or off.
  \param bEnable  Whether the manual camera is on.
*/
// 0x82E49018
#line 1111
void CameraPresentation::SetManualCamMode(bool bEnable)
{
    if (bEnable && !mManualCamEnabled)
    {
        mManualCamMutex.Lock();
        mManualCamEnabled = true;
        mManualCamMutex.Unlock();
    }
    else if (!bEnable && mManualCamEnabled)
    {
        mManualCamEnabled = false;
    }
}

/**
  \brief Handles the camera input: the shot editor or the manual camera when on, else (outside
         replays) the observer camera's next/previous camera buttons.
  \param input          The presentation input.
  \param inReplay       Whether a replay plays.
  \param allowTeleport  Whether the manual camera may teleport the skater.
  \param sim            The simulation.
*/
// 0x82E82F58
#line 1125
void CameraPresentation::Input(Input::InputSK8 *input, bool inReplay, bool allowTeleport, const Simulation *sim)
{
    if (mShotCamEnabled)
    {
        mShotEditor->Update(kUpdateTime, input);
        mShotCam.SetFOV(mShotEditorCamera->GetFOVY());
        mShotCam.SetMatrix(mShotEditorCamera->GetMatrix());
    }
    else if (mManualCamEnabled)
    {
        UpdateManualCam(input, sim, !inReplay && allowTeleport);
    }
    else if (mCount != 0 && !inReplay)
    {
        if (mEnableObserverCam && mCount > 1)
        {
            if (input->getManualReplayNextCamState())
                NextCamera();
            if (input->getManualReplayPrevCamState())
                PrevCamera();
        }
        else
        {
            SetCurrentCameraToGame();
        }
    }
}

} // namespace Sk8

#line 1169
static cVarBoolRef kbInvertManualCameraControls("Camera", "kbInvertManualCameraControls", "Invert Manual Camera Controls", false, NULL);

namespace Sk8 {

/**
  \brief Flies the manual camera: left stick moves (forward/back, strafe), right stick pitches and
         yaws, the D-pad moves up and down, zoom changes the field of view; the teleport button
         moves the skater to the camera.
  \param input             The presentation input.
  \param sim               The simulation, or NULL.
  \param bTeleportAllowed  Whether the teleport button works.
*/
// 0x82E82520
#line 1173
void CameraPresentation::UpdateManualCam(Input::InputSK8 *input, const Simulation *sim, bool bTeleportAllowed)
{
    mManualCamMutex.Lock();
    mManualCam.SetMatrixPrevious(mManualCam.GetMatrix());

    rw::math::vpu::Vector3 at = mManualCam.GetMatrix().GetZ();
    rw::math::vpu::Vector3 up = mManualCam.GetMatrix().GetY();
    rw::math::vpu::Vector3 CamPos = mManualCam.GetMatrix().GetW();

    const float speed = input->getManualCamSpeedValue() * mDebugAttribs.speedmultiplier();
    const float fov = mManualCam.GetFOV();
    mManualCam.SetFOV(input->getManualCamZoomValue() * mManualCam.GetFOV() * 0.01f + fov);

    // The stick inputs are used past a dead zone; the turn and strafe ones cubed, for fine control
    // near the centre.
    const float forward = input->getLeftAnalogStickUDValue();
    if (fabsf(forward) > mDebugAttribs.minimumsensitivity())
    {
        float move = forward * speed;
        move += mDebugAttribs.camerasensitivity() * forward;
        CamPos += at * move;
    }

    float strafe = input->getLeftAnalogStickLRValue();
    strafe = strafe * strafe * strafe;
    if (fabsf(strafe) > mDebugAttribs.minimumsensitivity())
    {
        float move = strafe * speed;
        move += mDebugAttribs.camerasensitivity() * strafe;
        CamPos += rw::math::vpu::Cross(at, up) * move;
    }

    rw::math::vpu::Matrix44Affine mtx = mManualCam.GetMatrix();
    mtx.SetX(rw::math::vpu::Cross(up, at));
    mtx.SetY(up);
    mtx.SetZ(at);
    mtx.SetW(CamPos);
    mManualCam.SetMatrix(mtx);

    float pitch = -input->getRightAnalogStickUDValue();
    pitch = pitch * pitch * pitch;
    if (fabsf(pitch) > mDebugAttribs.minimumsensitivity())
    {
        float PiRatio = mDebugAttribs.camerasensitivity() * pitch * (float)rw::math::vpu::DegToRad(mDebugAttribs.maxtilt());
        if (kbInvertManualCameraControls)
            PiRatio *= -1.0f;
        mManualCam.SetMatrix(rw::math::vpu::RotateAroundXAxis(mManualCam.GetMatrix(), PiRatio));
    }

    float yaw = -input->getRightAnalogStickLRValue();
    yaw = yaw * yaw * yaw;
    if (fabsf(yaw) > mDebugAttribs.minimumsensitivity())
    {
        const float PiRatio = mDebugAttribs.camerasensitivity() * yaw * (float)rw::math::vpu::DegToRad(mDebugAttribs.maxtilt());
        rw::math::vpu::Matrix44Affine rotmat;
        rotmat.SetIdentity();
        rotmat = rw::math::vpu::RotateAroundYAxis(rotmat, PiRatio);

        // Yaw about the world up axis: the orientation without the position is rotated, then the
        // position put back.
        rw::math::vpu::Matrix44Affine cammat = mManualCam.GetMatrix();
        cammat.SetW(rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f));
        const rw::math::vpu::Matrix44Affine cammat_rot = rw::math::vpu::Mult(cammat, rotmat);
        mManualCam.SetMatrix(rw::math::vpu::Matrix44Affine(cammat_rot.GetX(), cammat_rot.GetY(), cammat_rot.GetZ(), CamPos));
    }

    const float rise = input->getDPadUDValue();
    CamPos.SetY(CamPos.GetY() + rise * (speed + 0.025f));
    const rw::math::vpu::Matrix44Affine &matrix = mManualCam.GetMatrix();
    mManualCam.SetMatrix(rw::math::vpu::Matrix44Affine(matrix.GetX(), matrix.GetY(), matrix.GetZ(), CamPos));

    if (sim != NULL && bTeleportAllowed && input->getManualCamTelportState())
        SK8App->GetFlowMan().SendMessage(new (kMemCategory_System, "Flow::Teleport", 0) Flow::StateMessage_TeleportToPosition(mManualCam.GetMatrix(), Skater::FOOTFORWARD_RIGHT));

    mManualCamMutex.Unlock();
}

} // namespace Sk8

#line 1280
static cVarBoolRef kbCameraDrawDebugPosition("Camera", "kbCameraDrawDebugPosition", "Draw Manual Camera Info", true, NULL);
static cVarBoolRef kbCameraDrawCurrentInfo("Camera", "kbCameraDrawCurrentInfo", "Draw Current Camera Info", false, NULL);

namespace Sk8 {

/**
  \brief Draws a camera's position, direction and field of view, and the streaming focus cell.
  \param currentMatrix  The camera matrix.
  \param currentFOV     The camera's field of view.
*/
// 0x82E57118
#line 1283
void CameraPresentation::DrawCameraInfo(rw::math::vpu::Matrix44Affine &currentMatrix, float &currentFOV)
{
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);
    Render::cFont *font = Render::GfxMan->fontMan->GetDebugFont();
    font->SetColor(xcore::tRGBA::kOrange);
    font->SetDrawShadow(true);

    const float x = (float)(Render::GfxMan->GetScreenWidth() / 3);
    font->Printf(x, 40.0f, "pos: {%0.3f, %0.3f, %0.3f}", (float)currentMatrix.GetW().GetX(), (float)currentMatrix.GetW().GetY(), (float)currentMatrix.GetW().GetZ());
    font->Printf(x, 60.0f, "dir: {%0.3f, %0.3f, %0.3f}", (float)currentMatrix.GetZ().GetX(), (float)currentMatrix.GetZ().GetY(), (float)currentMatrix.GetZ().GetZ());
    font->Printf(x, 80.0f, "fov: %0.2f", currentFOV);

    int ix;
    int iz;
    if (SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetStreamFocusCell(ix, iz))
        font->Printf(x, 100.0f, "cell: {%d, %d}", ix, iz);
    else
        font->Printf(x, 100.0f, "cell: unknown");

    font->SetDrawShadow(false);
}

/**
  \brief Draws the manual camera's info, or the current camera's when that console variable is on.
*/
// 0x82E573F8
#line 1328
void CameraPresentation::Draw()
{
    if (mManualCamEnabled && kbCameraDrawDebugPosition)
    {
        mManualCamMutex.Lock();
        float currentFOV = mManualCam.GetFOV();
        rw::math::vpu::Matrix44Affine currentMatrix = mManualCam.GetMatrix();
        mManualCamMutex.Unlock();
        DrawCameraInfo(currentMatrix, currentFOV);
    }
    else if (kbCameraDrawCurrentInfo)
    {
        rw::math::vpu::Matrix44Affine currentMatrix = GetMatrix();
        float currentFOV = GetFOVY();
        DrawCameraInfo(currentMatrix, currentFOV);
    }
}

/**
  \brief The viewport width: the front buffer's.
*/
// 0x82E4BE00
#line 1356
float CameraPresentation::GetViewportWidth() const
{
    return (float)Render::GfxMan->GetScreenWidth();
}

/**
  \brief The viewport height: the front buffer's.
*/
// 0x82E4BE28
#line 1363
float CameraPresentation::GetViewportHeight() const
{
    return (float)Render::GfxMan->GetScreenHeight();
}

/**
  \brief The vertical field of view: ICE's, the tweaked one of the rendering attributes, or the
         current camera frame's.
*/
// 0x82E4BE50
#line 1370
float CameraPresentation::GetFOVY() const
{
    if (mICECameraActive)
        return mICEFOV;
    if (mRenderAttribs.CameraTweakingEnabled())
        return mRenderAttribs.CameraFOV();
    return GetCurrentData().GetFOV();
}

/**
  \brief The near plane: ICE's or the rendering attributes'.
*/
// 0x82E4BED8
#line 1387
float CameraPresentation::GetNearPlane() const
{
    if (mICECameraActive)
        return mICENearPlane;
    return mRenderAttribs.CameraNearPlane();
}

/**
  \brief The far plane of the rendering attributes.
*/
// 0x82E4BF00
#line 1399
float CameraPresentation::GetFarPlane() const
{
    return mRenderAttribs.CameraFarPlane();
}

/**
  \brief The letter box height: ICE's or the camera's.
*/
// 0x82E490C8
#line 1404
float CameraPresentation::GetLetterBoxHeight() const
{
    if (mICECameraActive)
        return mICELetterBoxHeight;
    else
        return camLetterBoxHeight;
}

/**
  \brief The depth of field depth: ICE's or the camera's.
*/
// 0x82E490F0
#line 1416
float CameraPresentation::GetDOFDepth() const
{
    if (mICECameraActive)
        return mICEDOFDepth;
    else
        return camDOFDepth;
}

/**
  \brief The depth of field focal distance: ICE's or the camera's.
*/
// 0x82E49118
#line 1428
float CameraPresentation::GetDOFFocalDistance() const
{
    if (mICECameraActive)
        return mICEDOFFocalDistance;
    else
        return camDOFFocalDistance;
}

/**
  \brief The depth of field blur falloff: ICE's or the camera's.
*/
// 0x82E49140
#line 1440
float CameraPresentation::GetDOFBlurFalloff() const
{
    if (mICECameraActive)
        return mICEDOFBlurFalloff;
    else
        return camDOFBlurFalloff;
}

/**
  \brief The depth of field blur intensity: ICE's or the camera's.
*/
// 0x82E49168
#line 1452
float CameraPresentation::GetDOFBlurIntensity() const
{
    if (mICECameraActive)
        return mICEDOFBlurIntensity;
    else
        return camDOFBlurIntensity;
}

/**
  \brief Places the manual camera at pos looking along dir (kept level: right is horizontal).
  \param pos  The camera position.
  \param dir  The view direction.
  \param fov  The field of view.
*/
// 0x82E4BF10
#line 1466
void CameraPresentation::SetManualCameraData(rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 dir, float fov)
{
    const rw::math::vpu::Vector3 at = rw::math::vpu::Normalize(dir);
    const rw::math::vpu::Vector3 right = rw::math::vpu::Normalize(rw::math::vpu::Cross(rw::math::vpu::GetVector3_YAxis(), at));
    const rw::math::vpu::Vector3 up = rw::math::vpu::Cross(at, right);
    const rw::math::vpu::Matrix44Affine manualCamMatrix(right, up, at, pos);

    mManualCamMutex.Lock();
    mManualCam.SetMatrix(manualCamMatrix);
    mManualCam.SetFOV(fov);
    mManualCamMutex.Unlock();
}

/**
  \brief Sets the manual camera's matrix.
  \param manualCamMatrix  The camera matrix.
*/
// 0x82E4C0A0
#line 1481
void CameraPresentation::SetManualCameraData(rw::math::vpu::Matrix44Affine manualCamMatrix)
{
    mManualCamMutex.Lock();
    mManualCam.SetMatrix(manualCamMatrix);
    mManualCamMutex.Unlock();
}

/**
  \brief Sets the manual camera from Juice: its axes, position and field of view.
  \param pos      The camera position.
  \param dir      The x axis.
  \param up       The y axis.
  \param heading  The z axis.
  \param fov      The field of view.
*/
// 0x82E4C128
#line 1489
void CameraPresentation::JuiceSetManualCameraData(rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 dir, rw::math::vpu::Vector3 up, rw::math::vpu::Vector3 heading, float fov)
{
    const rw::math::vpu::Matrix44Affine manualCamMatrix(dir, up, heading, pos);

    mManualCamMutex.Lock();
    mManualCam.SetMatrix(manualCamMatrix);
    mManualCam.SetFOV(fov);
    mManualCamMutex.Unlock();
}

/**
  \brief Turns the manual camera info display on or off (from Juice).
  \param enabled  Whether it is drawn.
*/
// 0x82E49190
#line 1500
void CameraPresentation::JuiceSetCameraDrawDebugPosition(bool enabled)
{
    kbCameraDrawDebugPosition.Set(enabled);
}

/**
  \brief Places the manual camera at pos looking along dir (kept level; looking straight up or down
         uses the x axis as right and the z axis as up).
  \param pos  The camera position.
  \param dir  The view direction.
*/
// 0x82E4C1F0
#line 1509
void CameraPresentation::SetManualCameraPos(rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 dir)
{
    const rw::math::vpu::Vector3 at = rw::math::vpu::Normalize(dir);
    rw::math::vpu::Vector3 xaxis;
    rw::math::vpu::Vector3 yaxis;
    if (dir == rw::math::vpu::GetVector3_YAxis() || dir == rw::math::vpu::GetVector3_YAxis() * -1.0f)
    {
        // The cross product with the world up axis is zero.
        xaxis = rw::math::vpu::Vector3(1.0f, 0.0f, 0.0f);
        yaxis = rw::math::vpu::Vector3(0.0f, 0.0f, 1.0f);
    }
    else
    {
        xaxis = rw::math::vpu::Normalize(rw::math::vpu::Cross(rw::math::vpu::GetVector3_YAxis(), at));
        yaxis = rw::math::vpu::Cross(at, xaxis);
    }

    mManualCamMutex.Lock();
    mManualCam.SetMatrix(rw::math::vpu::Matrix44Affine(xaxis, yaxis, at, pos));
    mManualCamMutex.Unlock();
}

/**
  \brief Starts enabled with no data, and registers the overlay with the scene graph.
*/
// 0x82E4C490
#line 1544
DebugOverlayPresentation::DebugOverlayPresentation()
    : mRenderAttribs(PRESOBJECTS_COLLECTION_DEFAULT, 0),
      mData(NULL),
      mSize(0),
      mEnabled(true),
      mDebugBandwidth("Debug Object Bandwidth: ")
{
    Render::RenderMan::Get()->TemporaryGetSceneGraph().Add(this);
}

/**
  \brief Unregisters the overlay from the scene graph.
*/
// 0x82E491A0
#line 1551
DebugOverlayPresentation::~DebugOverlayPresentation()
{
    Render::RenderMan::Get()->TemporaryGetSceneGraph().Remove(this);
}

/**
  \brief Draws the restored debug shapes (when enabled and the rendering attributes ask for the
         overlay), then drops them.
*/
// 0x82E4C5E8
#line 1558
void DebugOverlayPresentation::Draw()
{
#if !defined(EA_PLATFORM_XENON)
    // PC: the debug overlays are off unless enabled (sk8pc::GetDebugOverlays).
    if (mEnabled && mData != NULL && mSize != 0 && mRenderAttribs.DrawDebugOverlay() && sk8pc::GetDebugOverlays())
#else
    if (mEnabled && mData != NULL && mSize != 0 && mRenderAttribs.DrawDebugOverlay())
#endif
        Debug::Shape::DrawAll(mData, static_cast<const char *>(mData) + mSize);
#if !defined(EA_PLATFORM_XENON)
    else if (mEnabled && mData != NULL && mSize != 0 && mRenderAttribs.DrawDebugOverlay())
    {
        // Overlays off: DrawAll's side effect stays. Its 2D shapes leave the screen-space camera current,
        // and the front end drawn after relies on it: without it the "No storage device" choice did not
        // follow Down (the menu was drawn and read through another camera).
        Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);
    }
#endif
    mData = NULL;
    mSize = 0;
}

/**
  \brief Submits the debug overlay's shapes.
  \param provider  The data provider of this presentation object.
  \param obj_      The debug overlay.
*/
// 0x82E57538
#line 1576
void DebugOverlayPresentation::DoSubmit(DataSystem::DataProvider *provider, const Debug::DebugOverlay *obj_) const
{
    PROFILE_SCOPE(Sk8_DebugOverlayPresentation_Submit);

    XCORE_ASSERT(obj_);
    obj_->Serialize(provider);
}

/**
  \brief Takes the recorded shapes for the next Draw and shows their bandwidth.
  \param restoredata  The recorded frames.
  \param percent      Unused.
*/
// 0x82E4C688
#line 1586
void DebugOverlayPresentation::DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent)
{
    mData = restoredata.mRestoreDataContainer[0].pdata;
    mSize = restoredata.mRestoreDataContainer[0].datasize;

    // Bytes per frame at 60 frames a second, in KB/s.
    mDebugBandwidth.SetValue((float)(mSize * 60) / 1024.0f, 1, "KB/s");
}

} // namespace Sk8
