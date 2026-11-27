// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Actor: a skater entity of the simulation. Creates and owns its action graph, motion graph,
/// animation, physics, bread crumbs and AI controller, runs them each frame (animation set-up and
/// dispatch, physics input, action graph intents), teleports and respawns the skater and fades it
/// in and out.

#include "actor.h"

#include "actiongraph.h"
#include "breadcrumbmanager.h"
#include "intents.h"
#include "skatermotiongraph.h"
#include "ai/skater/aicontroller.h"
#include "ai/skater/aiskatermanager.h"
#include "anim/animcmd/animsys.h"
#include "anim/animcsmanager.h"
#include "anim/animtree/attribute.h"
#include "anim/animtree/blendposebuffer.h"
#include "anim/animtree/clip.h"
#include "anim/playbackdata.h"
#include "anim/skateranim.h"
#include "anim/skaternames.h"
#include "be/be.h"
#include "be/be_players.h"
#include "camera/cameramanager.h"
#include "camera/controllers/game/shotparameterdefinitions.h"
#include "debug/debugoverlay.h"
#include "debug/tracermanager.h"
#include "input/gameinputman.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_state.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/physicalplayer.h"
#include "physics/physicsworld.h"
#include "physics/skateboard/physicsskateboard.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/math.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/util/FastString.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "state/content/skaterintentnames.h"
#include "state/statehierarchicalcontroller.h"
#include "state/StateState.h"
#include "util/synclog.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/colour.h"
#include "xcore/impl/print.h"

#include <stdio.h>

#line 65

// (The functions sit on the lines of the original file: the asserts, prints and profile scopes
// report those lines.)

/// Debug display of the hands and face blend pose streams (SetUpBlendPoseStream): draws the tokens
/// of the stream cv_PoseStreamIndex.











static cVarBoolRef cv_DrawBlendPoses("Animation", "cv_DrawBlendPoses", "Draw Blend Poses buffers", false, NULL);
static cVarIntRef cv_PoseStreamIndex("Animation", "cv_PoseStreamIndex", "Draw stream Index", 0, 0, 5, NULL);

/// How long the skater takes to fade in after a teleport and to fade out (UpdateSkaterOpacity).
static cVarFloatRef kSkaterFadeInTime("Render_Skaters", "kSkaterFadeInTime", "Fade-in time (seconds)", 1.0, 0.0, 5.0, NULL);
static cVarFloatRef kSkaterFadeOutTime("Render_Skaters", "kSkaterFadeOutTime", "Fade-out time (seconds)", 1.0, 0.0, 5.0, NULL);
static cVarIntRef cv_HandsCommandsClamp("Animation", "cv_HandsCommandsClamp", "Nb Commands Clamping", 12, 0, 200, NULL);

namespace Sk8 {

/**
  \brief Creates the skater's action graph, motion graph, animation (body, hands and face), physics,
         bread crumbs, tracers and the buffers it hands to the physics.
  \param pos       Spawn transform.
  \param playerID  Player index (PLAYER_0 to PLAYER_COUNT - 1).
  \param flags     Simulation flags of the entity.
*/
// 0x82A5C8E8
Actor::Actor(const rw::math::vpu::Matrix44Affine &pos, int playerID, SimulationFlags flags)
    : ICollidable(this)
    , IActor(this)
    , mPlayerID(playerID)
    , mFlags(flags)
    , mActionGraphInputListener(this, playerID)
    , mpActionGraph(NULL)
    , mSkaterMotionGraph(NULL)
    , mSkaterAnim(NULL)
    , mpBreadCrumbs(NULL)
    , mAIController(NULL)
    , mSetTransformCount(0)
    , mTeleportCount(0)
    , mTimeSinceFadeInStarted(0.0f)
    , mTimeSinceFadeOutStarted(rw::math::MAX_FLOAT)
    , mLastSetFootForward(Skater::FOOTFORWARD_RIGHT)








{
    mManualWipeOut = mLivingWorldImpulseActive = mExternalPlayerResetActive = mPreventManualRespawn = mAIPhysicsInputActive = mForceBrake = 0;
    XCORE_ASSERT(playerID >= Sk8::PLAYER_0 && playerID < Sk8::PLAYER_COUNT);
    XCORE_ASSERT(Math::IsValid(pos));
    XCORE_ASSERT(Math::Magnitude(pos.GetW()) < 100000.0f);

    // The state graphs: the action graph turns the input (or the AI) into intents, the motion
    // graph turns those into animation.


    mpActionGraph = new (kMemCategory_Sim, "ActionGraph", EA::Allocator::MEM_TEMP) ActionGraph(this, StateGraph::DEBUG_NONE, StateGraph::DEBUG_NO_BUFFER);
    mSkaterMotionGraph = new (kMemCategory_Sim, "SkaterMotionGraph", EA::Allocator::MEM_TEMP) Skater::SkaterMotionGraph(this, StateGraph::DEBUG_NONE, StateGraph::DEBUG_NO_BUFFER);


    mExternalPlayerReset = new (kMemCategory_Sim, "ExternalPlayerReset", EA::Allocator::MEM_TEMP) Physics::ExternalPlayerReset;


    mSkaterAnim = new (kMemCategory_Sim, "SkaterAnim", EA::Allocator::MEM_TEMP) Skater::SkaterAnim(this, Anim::TRANSIENT);
    mSkaterAnim->Init(TheSimulation::Get().GetPlaybackDataManager().GetPlaybackData(Skater::Names::szSkaterPlaybackData, playerID));

    // The hands and face share one playback data each.
    Anim::PlaybackData *handsFacePbd = TheSimulation::Get().GetPlaybackDataManager().GetPlaybackData(Skater::Names::szSkaterLeftHandPlaybackData, 0);
    mSkaterAnim->InitLeftHand(handsFacePbd);

    handsFacePbd = TheSimulation::Get().GetPlaybackDataManager().GetPlaybackData(Skater::Names::szSkaterRightHandPlaybackData, 0);
    mSkaterAnim->InitRightHand(handsFacePbd);

    handsFacePbd = TheSimulation::Get().GetPlaybackDataManager().GetPlaybackData(Skater::Names::szSkaterFacePlaybackData, 0);
    mSkaterAnim->InitFace(handsFacePbd);

    mAnimOutPhysIn = new (kMemCategory_Sim, "AnimOutPhysIn", EA::Allocator::MEM_TEMP) Physics::AnimOutPhysIn(mSkaterAnim->GetNumBones());


    Physics::Init_IPhysical physicsData;
    mSkaterAnim->GetPhysInitData(physicsData.animPhysicsData);

    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    const Schema::eHatType hatType = players->GetHatType(mPlayerID);

    mPhysical = new (kMemCategory_Sim, "PhysicalPlayerHiLOD", EA::Allocator::MEM_TEMP) Physics::PhysicalPlayerHiLOD(this, physicsData, pos, hatType);

    mpBreadCrumbs = new (kMemCategory_Sim, "BreadCrumbs", EA::Allocator::MEM_TEMP) Skater::BreadCrumbManager(this, pos);


    mpTracerManager = new (kMemCategory_Sim, "TracerManager", EA::Allocator::MEM_TEMP) Debug::TracerManager(this);

    // Left uninitialised: written before they are read.

    mCamPlayerData = new (kMemCategory_Sim, "CamPlayerData", EA::Allocator::MEM_TEMP) Camera::CamPlayerData;
    mLivingWorldImpulse = new (kMemCategory_Sim, "ExternalPlayerImpulse", EA::Allocator::MEM_TEMP) Physics::ExternalPlayerImpulse;

    mAIPhysicsInput = new (kMemCategory_Sim, "AIPhysicsInput", EA::Allocator::MEM_TEMP) Physics::AIPhysicsInput;
}

/**
  \brief Deletes everything the constructor created and the AI controller.
*/
// 0x82A5AA40
Actor::~Actor()
#line 181
{
    delete mAIPhysicsInput; mAIPhysicsInput = NULL;
    delete mLivingWorldImpulse; mLivingWorldImpulse = NULL;
    delete mExternalPlayerReset; mExternalPlayerReset = NULL;
    delete mpActionGraph; mpActionGraph = NULL;
    delete mSkaterMotionGraph; mSkaterMotionGraph = NULL;


    delete mpTracerManager; mpTracerManager = NULL;


    delete mpBreadCrumbs; mpBreadCrumbs = NULL;
    delete mAnimOutPhysIn; mAnimOutPhysIn = NULL;
    delete mSkaterAnim; mSkaterAnim = NULL;
    delete mPhysical; mPhysical = NULL;
    delete mCamPlayerData; mCamPlayerData = NULL;
    delete mAIController; mAIController = NULL;
}

/// Below this squared speed the skater respawns facing the way the skateboard faces; above it,
/// facing the way it moves (CalcRespawnTransform).
static cVarFloatRef kfInsignificantSquareVelocity("BreadCrumbs", "kfInsignificantSquareVelocity", "Insignificant Square Velocity", 0.25, 0.0, 10.0, NULL);

/**
  \brief The transform to respawn the skater at: the skateboard's, raised 20 cm, and, when the
         skateboard moves, turned upright to face the horizontal direction of travel.
  \return The respawn transform.
*/
// 0x82A406C0
rw::math::vpu::Matrix44Affine Actor::CalcRespawnTransform() const
#line 206
{
    rw::math::vpu::Matrix44Affine respawnTransform = GetEffectiveTransform();

    const rw::math::vpu::Vector3 respawnPosition = respawnTransform.GetW() + rw::math::vpu::Vector3(0.0f, 0.2f, 0.0f);
    respawnTransform.SetW(respawnPosition);
    const Physics::PhysOut *physOut = GetPhysOut();

    const rw::math::vpu::Vector3 vel = physOut->GetSkateboardMotion()->GetDeckVelocity();
    if (rw::math::vpu::MagnitudeSquared(vel) > static_cast<float>(kfInsignificantSquareVelocity))
    {
        const rw::math::vpu::Vector3 up = rw::math::vpu::GetVector3_YAxis();
        const rw::math::vpu::Vector3 direction = Math::NormalizeSafe(vel);
        // An upright frame around the direction of travel: its side, the world up and the forward.
        const rw::math::vpu::Vector3 side = rw::math::vpu::Cross(up, direction);
        const rw::math::vpu::Vector3 forward = rw::math::vpu::Cross(side, up);

        // A direction close to vertical gives no usable frame: keep the skateboard's.
        if (rw::math::vpu::MagnitudeSquared(forward) > 0.9f)
        {
            respawnTransform.SetX(side);
            respawnTransform.SetY(up);
            respawnTransform.SetZ(forward);
        }
    }

    return respawnTransform;
}

/**
  \brief A random number from the motion graph's generator (synchronised between the machines).
*/
// 0x82A3B3B0
unsigned int Actor::GetRandomInt()
#line 233
{
    return mSkaterMotionGraph->GetRandomInt();
}

/**
  \brief Hands the skater to the AI: replaces the AI controller with a new one.
  \param clientType         What the AI uses the skater for.
  \param skaterProfileName  The AI skater profile.
*/
// 0x82A438F0
void Actor::CreateAiController(AI::AIClientType clientType, const char *skaterProfileName)
#line 238
{
    if (mAIController != NULL)
    {
        delete mAIController; mAIController = NULL;
    }
    mAIController = new (kMemCategory_AI, "AIController", EA::Allocator::MEM_TEMP) AI::AIController(this, clientType, skaterProfileName);
}

/**
  \brief Deletes the AI controller (the skater goes back to its player's input).
*/
// 0x82A408C8
void Actor::DestroyAiController()
#line 247
{
    delete mAIController;
    mAIController = NULL;
}

/**
  \brief The AI controller's output.
  \return The output, or NULL when no AI controls the skater.
*/
// 0x82A3B438
const AI::AIOut *Actor::GetAIOut() const
#line 253
{
    if (mAIController != NULL)
    {
        return mAIController->GetAIOut();
    }

    return NULL;
}

/**
  \brief Whether the skater is the one the local machine controls.
*/
// 0x82A439A0
bool Actor::IsLocalPlayer() const
#line 264
{
    return TheSimulation::Get().GetSkaterManager().GetLocalIndex() == GetPlayerID();
}

/**
  \brief Restarts the animation from the reloaded skater playback data.
*/
// 0x82A4D7A8
void Actor::Reload()
#line 270
{
    mSkaterAnim->Init(TheSimulation::Get().GetPlaybackDataManager().GetPlaybackData("skater", 0));
}

/**
  \brief Knocks the skater over from something of the living world (a car, a pedestrian): the
         physics gets an impulse away from the source.
  \param source  Where the hit came from.
*/
// 0x82A40938
void Actor::LivingWorldWipeOut(const rw::math::vpu::Vector3 &source)
#line 276
{

    mLivingWorldImpulse->mDirection = Math::NormalizeSafe(GetPosition() - source);
    mLivingWorldImpulseActive = 1;
}

/**
  \brief Moves the skater to the bread crumb the bread crumb system suggests. An ambient AI
         skater is unspawned instead of being moved (the teleport still happens).
*/
// 0x82A4DA30
void Actor::TeleportSomewhereAppropriate()
#line 283
{


    if (GetAIController() != NULL && GetAIController()->GetClientType() == AI::AC_AMBIENT)
    {
        BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));

        if (players->GetPlayerType(GetPlayerID()) == BE::PT_AI_Ambient)
        {
            AI::TheAISkaterManager::Get().UnspawnAISkater(GetPlayerID());
        }
    }


    const Skater::BreadCrumbManager::tBreadCrumb crumb = mpBreadCrumbs->GetSuggestedBreadCrumb();
    SpawnFootForwardStance(crumb.footforward);
    Teleport(crumb.transform);
}

/**
  \brief Moves the skater: the physics resets it to the transform on its next update, and it fades
         in again.
  \param transform  Where to.
*/
// 0x82A43A60
void Actor::Teleport(const rw::math::vpu::Matrix44Affine &transform)
#line 306
{
    ++mTeleportCount;
    XCORE_SPAM("Actor::Teleport %d (%f,%f,%f)\n", mPlayerID, transform.GetW().GetX().GetFloat(), transform.GetW().GetY().GetFloat(), transform.GetW().GetZ().GetFloat());

    mExternalPlayerReset->mTransform = transform;
    mTimeSinceFadeInStarted = 0.0f; mExternalPlayerResetActive = 1;
}

/**
  \brief Stops the player respawning the skater by hand for the next physics update.
*/
// 0x82A3B458
void Actor::PreventManualRespawn()
#line 315
{
    mPreventManualRespawn = 1;
}

/**
  \brief Gives the physics the AI's input for the next update.
  \param aipi  The AI input.
*/
// 0x82A43B78
void Actor::ApplyAIPhysicsInput(const Physics::AIPhysicsInput &aipi)
#line 320
{
    *mAIPhysicsInput = aipi;
    mAIPhysicsInputActive = 1;
}

/**
  \brief Copies the camera data of the skater out.
  \param camPlayerData_outArg  Receives the data.
*/
// 0x82A3B470
void Actor::WriteCamPlayerDataTo(Camera::CamPlayerData &camPlayerData_outArg) const
#line 327
{
    camPlayerData_outArg = *mCamPlayerData;
}

/**
  \brief Position of the skateboard (the physics output).
*/
// 0x82A3B488
rw::math::vpu::Vector3 Actor::GetPosition() const
#line 332
{
    return SK8_MOD_offboard(::Mods::OffBoard::OffBoardActorTransform(*this, false) ? ::Mods::OffBoard::OffBoardActorTransform(*this, false)->GetW() :) GetPhysOut()->GetSkateboardReckoning()->GetTransform().GetW();  // MOD(offboard) H50: off board the skater's root (retail)


}

/**
  \brief Velocity of the skater's centre of mass, damped (the physics output).
*/
// 0x82A3B4F8
rw::math::vpu::Vector3 Actor::GetVelocity() const
#line 339
{
    return GetPhysOut()->GetSystemReckoning()->GetDampedCentreOfMassVelocity();

}

/**
  \brief Sets the skateboard's velocity directly (no checks against the physics state).
  \param vel  The new velocity.
*/
// 0x82A3B560
void Actor::SetVelocityUnsafe(rw::math::vpu::Vector3 vel)
#line 347
{
    mPhysical->GetSkateboard()->SetVelocity(vel);
}

/**
  \brief Lets the fading-out skater collide with the world only.
*/
// 0x82A3B5B8
void Actor::DisableNonWorldCollisionsForFadeout()
#line 354
{
    static_cast<Physics::PhysicalPlayerHiLOD *>(mPhysical)->DisableNonWorldCollisionsForFadeout();
}

/**
  \brief Transform of the skateboard (the physics output).
*/
// 0x82A3B5C8
rw::math::vpu::Matrix44Affine Actor::GetTransform() const
#line 360
{
    return SK8_MOD_offboard(::Mods::OffBoard::OffBoardActorTransform(*this, true) ? *::Mods::OffBoard::OffBoardActorTransform(*this, true) :) GetPhysOut()->GetSkateboardReckoning()->GetTransform();  // MOD(offboard) H50: off board the skater's effective root (retail)


}

/**
  \brief Effective transform of the skateboard (the physics output).
*/
// 0x82A3B660
rw::math::vpu::Matrix44Affine Actor::GetEffectiveTransform() const
#line 367
{
    return GetPhysOut()->GetSkateboardReckoning()->GetEffectiveTransform();



}

/**
  \brief The skater's natural stance (regular or goofy).
*/
// 0x82A3B6F8
Skater::NaturalStance Actor::GetNaturalStance() const
#line 375
{
    return mSkaterAnim->GetNaturalStance();
}

/**
  \brief The skater's stance relative to its natural one.
*/
// 0x82A3B718
Skater::RelativeStance Actor::GetRelativeStance() const
#line 380
{
    return mSkaterAnim->GetRelativeStance();
}

/**
  \brief The foot forward, swapped while the skater rides fakie.
*/
// 0x82A3B738
Skater::FootForward Actor::GetFootForwardWithFakie() const

{

    const Skater::FootForward footForward = mSkaterAnim->GetFootForward();
    return !mSkaterAnim->GetIsRidingFakie() ? footForward : (footForward == Skater::FOOTFORWARD_LEFT ? Skater::FOOTFORWARD_RIGHT : Skater::FOOTFORWARD_LEFT);
}

/**
  \brief Sets the relative stance the skater spawns in.
  \param stance  The stance.
*/
// 0x82A3B7E8
void Actor::SpawnRelativeStance(Skater::RelativeStance stance)
#line 397
{
    mSkaterAnim->SetSpawnRelativeStance(stance);
}

/**
  \brief Sets the foot forward the skater spawns with.
  \param footForward  The foot forward.
*/
// 0x82A3B808
void Actor::SpawnFootForwardStance(Skater::FootForward footForward)
#line 402
{
    mSkaterAnim->SetSpawnFootForwardStance(footForward);
    mLastSetFootForward = footForward;
}

/**
  \brief Moves the skater (counted apart from the teleports).
  \param transform  Where to.
*/
// 0x82A3B868
void Actor::SetTransform(const rw::math::vpu::Matrix44Affine &transform)
#line 409
{
    ++mSetTransformCount; Teleport(transform);
}

/**
  \brief Builds the command stream of one part (a hand or the face) from its blend pose buffer
         stream: sets the poses, blends them as the tokens say, adds the bind pose when asked, and
         extracts the result into the pose buffer. With cv_DrawBlendPoses on, the tokens of stream
         cv_PoseStreamIndex are drawn.
  \param buffer       The blend pose buffer the animation evaluated into.
  \param pbdName      Playback data of the part.
  \param clip         The part's pose clip (unused).
  \param partName     Name of the part's stream.
  \param posebuffer   Receives the part's pose.
  \param clamp        Once more poses than this were set and at most one is left to blend, the
                      rest of the stream is skipped.
  \param addbindpose  Fetches the bind pose (rig_TPose) and adds the stream's result to it.
*/
// 0x82A4DB58
void Actor::SetUpBlendPoseStream(Anim::AnimTree::BlendPoseBuffer &buffer, const Util::FastString<36> &pbdName, Anim::AnimTree::Clip *clip, const Util::FastString<36> &partName, AnimCmdSys::SQTExt *posebuffer, int clamp, bool addbindpose)
#line 414
{
    // Where the token debug text goes on screen.
    Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();
    int x = 40;
    int y = 40;





    const Anim::PlaybackData *pbd = TheSimulation::Get().GetPlaybackDataManager().GetPlaybackData(pbdName, 0);

    AnimCmdSys::AnimCommandSystem *acs = pbd->GetAnimCommandSystem();
    acs->BeginCommands();

    int totalNbClips = 0;
    const int streamIndex = buffer.GetStreamIndex(partName);
    if (streamIndex >= 0)
    {
        char streamName[37];

        partName.ToUpperString(streamName);
        if (cv_DrawBlendPoses && cv_PoseStreamIndex == streamIndex)
        {
            debugOverlay.DrawText2DOutlined(40, 1, xcore::tRGBA(0.5f, 0.2f, 0.1f, 1.0f), xcore::tRGBA(0.0f, 0.0f, 0.0f, 1.0f), streamName);
        }


        const unsigned int *ptoken = buffer.GetStream(streamIndex);
        const int nbTokens = buffer.GetNbTokens(streamIndex);

        // A key token sets a pose, coefficient tokens collect the blend weights and a blend token
        // blends the last poses with them.
        float blendcoefs[8];
        unsigned int nbBlendCoefs = 0;
        unsigned int nbKeys = 0;
        int nbClips = 0;
        bool clamped = false;






        for (int tokenIndex = 0; !clamped && tokenIndex < nbTokens; ++tokenIndex, ++ptoken)
        {

            const Anim::AnimTree::BlendPoseBuffer::TokenType type = Anim::AnimTree::BlendPoseBuffer::GET_TYPE(*ptoken);
            switch (type)
            {
                case Anim::AnimTree::BlendPoseBuffer::KEY:
                {
                    const int poseId = Anim::AnimTree::BlendPoseBuffer::GET_POSE(*ptoken);

                    acs->SetSQTById(poseId);
                    ++totalNbClips;
                    ++nbClips;
                    ++nbKeys;


                    if (cv_DrawBlendPoses && cv_PoseStreamIndex == streamIndex)
                    {
                        char text[8];
                        sprintf(text, "P[%d]", poseId);
                        debugOverlay.DrawText2DOutlined(x, y, xcore::tRGBA(0.5f, 0.2f, 0.1f, 1.0f), xcore::tRGBA(0.0f, 0.0f, 0.0f, 1.0f), text);
                        y += 10;



                        if (y > 600) { y = 40; x += 100; }
                    }
                    break;
                }

                case Anim::AnimTree::BlendPoseBuffer::BLENDCOEF:
                {


                    blendcoefs[nbBlendCoefs++] = Anim::AnimTree::BlendPoseBuffer::GET_COEF(*ptoken);

                    if (cv_DrawBlendPoses && cv_PoseStreamIndex == streamIndex)
                    {
                        char text[16];
                        sprintf(text, "C[%f]", Anim::AnimTree::BlendPoseBuffer::GET_COEF(*ptoken));
                        debugOverlay.DrawText2DOutlined(x, y, xcore::tRGBA(0.5f, 0.2f, 0.1f, 1.0f), xcore::tRGBA(0.0f, 0.0f, 0.0f, 1.0f), text);
                        y += 10;
                        if (y > 600)
                        {
                            y = 40;
                            x += 100;
                        }
                    }


                    break;
                }

                default:
                {
                    if (cv_DrawBlendPoses && cv_PoseStreamIndex == streamIndex)
                    {
                        char text[8];
                        sprintf(text, "B[%d]", Anim::AnimTree::BlendPoseBuffer::GET_NBLEND(*ptoken));
                        debugOverlay.DrawText2DOutlined(x, y, xcore::tRGBA(0.5f, 0.2f, 0.1f, 1.0f), xcore::tRGBA(0.0f, 0.0f, 0.0f, 1.0f), text);
                        y += 10;
                        if (y > 600)
                        {
                            y = 40;
                            x += 100;
                        }
                    }

                    if (nbKeys > 1 && nbBlendCoefs == 1)
                    {
                        XCORE_ASSERT(nbBlendCoefs == Anim::AnimTree::BlendPoseBuffer::GET_NBLEND(*ptoken) - 1);

                        acs->Blend(blendcoefs[0]);
                        --nbKeys;
                    }
                    else if (nbBlendCoefs > 1)
                    {
                        XCORE_ASSERT(nbBlendCoefs == Anim::AnimTree::BlendPoseBuffer::GET_NBLEND(*ptoken));
                        {

                            PROFILE_SCOPE(acs_NBlend);
                            acs->NBlend(blendcoefs, nbBlendCoefs);
                        }
                        nbKeys = nbKeys - nbBlendCoefs + 1;
                    }
                    else
                    {
                        XCORE_ASSERT_MSG(false, "Anim::Blend pose buffer is miscontructed\n");
                    }
                    nbBlendCoefs = 0;

                    if (nbClips > clamp && nbKeys < 2)
                        clamped = true;

                    break;
                }
            }
        }
    }

    if (addbindpose)
    {
        const Anim::DataHeaderSt *pose = pbd->GetPose("rig_TPose");
        XCORE_ASSERT(pose);
        acs->FetchPose(pbd->GetFetchSys()->GetPoseGuid(pose));

        if (totalNbClips != 0)
        {
            acs->AddSQT(true);
        }

    }
    // Nothing was set: the part takes the identity pose.
    else if (streamIndex < 0 || totalNbClips == 0)
    {
        const Anim::DataHeaderSt *pose = pbd->GetPose("IdentityPose");
        XCORE_ASSERT(pose);
        acs->FetchPose(pbd->GetFetchSys()->GetPoseGuid(pose));
    }


    acs->ExtractSQT(posebuffer);
    acs->EndCommands();











}

/**
  \brief Runs the action graph and the motion graph, then the animation's attributes and time.
  \param dT  Frame time.
*/
// 0x82A4A620
void Actor::SetUpAnimation(const float dT)
#line 596
{
    PROFILE_FUNCTION();

    UpdateSkaterOpacity(dT);




    if (mpActionGraph != NULL)
    {
        PROFILE_SCOPE(ActionGraph);
        mpActionGraph->GetController()->Update(dT);
    }




    if (mSkaterMotionGraph != NULL && mSkaterAnim != NULL)
    {
        PROFILE_SCOPE(MotionGraph);



        mSkaterMotionGraph->ClearMgAttributes();

        {
            PROFILE_SCOPE(GetController_Update);
            mSkaterMotionGraph->GetController()->Update(dT);
        }
    }


    XCORE_ASSERT(mSkaterAnim && mPhysical);

    {
        PROFILE_SCOPE(AttributeManagement);
        {
            PROFILE_SCOPE(SetAttributes);
            mSkaterAnim->SetAttributes();
        }

        {
            PROFILE_SCOPE(AddTime);



            mSkaterAnim->AddTime(dT);
        }

        {
            PROFILE_SCOPE(ProcessAttr);

            mSkaterAnim->ProcessTreeAttrs();
        }
    }


    mSkaterAnim->ToggleSkaterStates();


}

/**
  \brief Evaluates the body animation into the skater's animation command set.
  \param dT  Frame time.
*/
// 0x82A4A938
void Actor::DispatchBodyAnim(const float dT)
#line 659
{
    PROFILE_SCOPE(AnimEval);
    AnimCmdSys::AnimCommandSystem *acs = TheSimulation::Get().GetACSManager().GetACS(Skater::Names::szSkaterPlaybackData, mPlayerID);

    {
        PROFILE_SCOPE(BeginCommandSet);
        acs->BeginCommandSet();
    }
    {
        PROFILE_SCOPE(EvalCurrAnim);
        mSkaterAnim->EvalCurrAnim();
    }
    {
        PROFILE_SCOPE(EndCommandSet);
        acs->EndCommandSet();
    }
}

/**
  \brief Evaluates the blend poses of the hands and face, as far as the level of detail allows,
         and sets up their command streams. Hands not set up take the skateboard trucks stream.
  \param dT   Frame time.
  \param lod  Level of detail of the skater (0 the highest).
*/
// 0x82A4F328
void Actor::DispatchHandsFaceAnim(const float dT, int lod)


{
    Anim::AnimTree::BlendPoseBuffer::Reset();
    Anim::AnimTree::BlendPoseBuffer buffer(Anim::AnimTree::BlendPoseBuffer::E_MAINBUFFER);
    buffer.Init();

    int clamp = 10000;
    mSkaterAnim->SetInitLeftHand(false);
    mSkaterAnim->SetInitRightHand(false);
    mSkaterAnim->SetInitFace(false);

    const bool isLocalPlayer = IsLocalPlayer();
    if (lod < 6)
    {
        if (isLocalPlayer || lod < 3)
        {

            PROFILE_SCOPE(DispatchHandsFaceAnim_EvalBlendPose);
            mSkaterAnim->EvalBlendPose(buffer);
        }

        if ((isLocalPlayer && lod < 4) || lod == 0)
        {
            PROFILE_SCOPE(DispatchHandsFaceAnim_SetUpBlendPoseStream_Face);
            SetUpBlendPoseStream(buffer, Skater::Names::szSkaterFacePlaybackData, mSkaterAnim->GetFacePoseClip(), Skater::Skeleton::szFace, mSkaterAnim->GetFaceLocalPoseBuffer().GetBuffer(), clamp, false);
            mSkaterAnim->SetInitFace(true);
        }
        // The lowest level of detail with hands clamps their command streams.
        if (isLocalPlayer || lod < 3)
        {
            if ((isLocalPlayer && lod == 5) || (!isLocalPlayer && lod == 2))
                clamp = cv_HandsCommandsClamp;

            {
                PROFILE_SCOPE(DispatchHandsFaceAnim_SetUpBlendPoseStream_LeftHand);
                SetUpBlendPoseStream(buffer, Skater::Names::szSkaterLeftHandPlaybackData, mSkaterAnim->GetLeftHandPoseClip(), Skater::Skeleton::szLeftHand, mSkaterAnim->GetLeftHandLocalPoseBuffer().GetBuffer(), clamp, true);
                mSkaterAnim->SetInitLeftHand(true);
            }

            {
                PROFILE_SCOPE(DispatchHandsFaceAnim_SetUpBlendPoseStream_RightHand);
                SetUpBlendPoseStream(buffer, Skater::Names::szSkaterRightHandPlaybackData, mSkaterAnim->GetRightHandPoseClip(), Skater::Skeleton::szRightHand, mSkaterAnim->GetRightHandLocalPoseBuffer().GetBuffer(), clamp, true);
                mSkaterAnim->SetInitRightHand(true);
            }
        }
    }



    if (!mSkaterAnim->IsInitLeftHand())
    {
        SetUpBlendPoseStream(buffer, Skater::Names::szSkaterLeftHandPlaybackData, mSkaterAnim->GetLeftHandPoseClip(), Skater::Skeleton::szSkateboard_Trucks, mSkaterAnim->GetLeftHandLocalPoseBuffer().GetBuffer(), clamp, true);
        mSkaterAnim->SetInitLeftHand(true);
    }
    if (!mSkaterAnim->IsInitRightHand())
    {
        SetUpBlendPoseStream(buffer, Skater::Names::szSkaterRightHandPlaybackData, mSkaterAnim->GetRightHandPoseClip(), Skater::Skeleton::szSkateboard_Trucks, mSkaterAnim->GetRightHandLocalPoseBuffer().GetBuffer(), clamp, true);
        mSkaterAnim->SetInitRightHand(true);
    }

    Anim::AnimTree::BlendPoseBuffer::Reset();
}

/// Debug display of the motion graph intents, the filtered intents and the animation attributes (DebugDraw).
#line 749
static cVarBoolRef kDisplaySkaterMotionDebug("Animation_Skater", "kDisplaySkaterMotionDebug", "Display Intents and Attributes", false, NULL);

/**
  \brief Draws the current action and motion graph states, the animation, motion graph and physics
         debug output and, with kDisplaySkaterMotionDebug on, the intents and animation attributes.
*/
// 0x82A4F758
void Actor::DebugDraw() const
#line 751
{

    Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();




    const StateGraph::State *actionState = mpActionGraph->GetController()->GetCurrentState();
    if (actionState != NULL)
    {
        debugOverlay.DrawText2D(40, 140, xcore::tRGBA::kRed, true, "%s", actionState->GetPath());
    }

    const StateGraph::State *motionState = mSkaterMotionGraph->GetController()->GetCurrentState();
    if (motionState != NULL)
    {
        debugOverlay.DrawText2D(40, 160, xcore::tRGBA::kRed, true, "%s", motionState->GetPath());
    }


    mSkaterAnim->DebugDraw(40, 560);


    mSkaterMotionGraph->DebugDraw(40, 560);


    if (mPhysical != NULL)
        mPhysical->DebugDraw();

    if (kDisplaySkaterMotionDebug)
    {
        int y = 200;


        Intents &intents = mSkaterMotionGraph->GetMotionGraphIntents();




        for (Intents::iterator iter = intents.begin(); iter != intents.end(); ++iter)
        {
            char str[37];
            iter->first.ToUpperString(str);
            debugOverlay.DrawText2D(40, y, xcore::tRGBA::kGreen, true, "Intent: %s = %+.3f", str, iter->second);
            y += 25;
        }



        Intents &filteredIntents = mSkaterMotionGraph->GetFilteredMotionGraphIntents();



        for (Intents::iterator iter = filteredIntents.begin(); iter != filteredIntents.end(); ++iter)
        {
            char str[37];
            iter->first.ToUpperString(str);
            debugOverlay.DrawText2D(40, y, xcore::tRGBA::kRed, true, "Filtered Intent: %s = %+.3f", str, iter->second);
            y += 25;
        }


        const Anim::AnimTree::Attributes &attributes = mSkaterAnim->GetTreeAttrs();
        Anim::AnimTree::Attributes::const_iterator iter = attributes.begin();
        const Anim::AnimTree::Attributes::const_iterator iterEnd = attributes.end();

        for (; iter != iterEnd; ++iter)
        {
            // Only the float attributes.
            if (iter->GetType() == Anim::AnimTree::ATT_REAL)
            {
                char str[31];
                iter->GetName().ToUpperString(str);
                debugOverlay.DrawText2D(60, y, xcore::tRGBA::kBlue, true, "Anim Att: %s = %+.3f", str, iter->AsReal());
                y += 25;
            }
        }
    }

}

/**
  \brief Hands the physics its input for the next update: the animation and motion graph data,
         the intents, the attributes, the living world impulse, the AI input, the reset transform,
         the respawn and brake flags and the board settings; then updates the tracers and the AI.
  \param dT  Frame time.
*/
// 0x82A5D240
void Actor::SetUpPhysics(const float dT)
#line 833
{
    PROFILE_FUNCTION();



    mSkaterAnim->UpdateTrajectoryNode();




    XCORE_ASSERT(mAnimOutPhysIn);

    {
        PROFILE_SCOPE(GetPhysUpdateData);

        mSkaterAnim->GetPhysUpdateData(*mAnimOutPhysIn, dT);
        mSkaterMotionGraph->GetPhysUpdateData(*mAnimOutPhysIn, dT);
    }

    {
        PROFILE_SCOPE(GetMotionGraphIntents);

        mAnimOutPhysIn->motionGraphIntents = mSkaterMotionGraph->GetMotionGraphIntents();
    }

    {
        PROFILE_SCOPE(animation_attributes);

        mAnimOutPhysIn->attributes.clear();
        mAnimOutPhysIn->attributes.AddAttrs(mSkaterMotionGraph->GetMgAttributes());
        mAnimOutPhysIn->attributes.AddAttrs(mSkaterAnim->GetTreeAttrs());
    }



    mAnimOutPhysIn->mLivingWorldImpulseActive = mLivingWorldImpulseActive != 0; mAnimOutPhysIn->mLivingWorldImpulse = *mLivingWorldImpulse;
    mAnimOutPhysIn->mAIPhysicsInput = *mAIPhysicsInput;
    mAnimOutPhysIn->mAIPhysicsInputActive = mAIPhysicsInputActive != 0;
    mAnimOutPhysIn->mExternalPlayerReset = *mExternalPlayerReset;
    mAnimOutPhysIn->mExternalPlayerResetActive = mExternalPlayerResetActive != 0;
    mAnimOutPhysIn->mPreventManualRespawn = mPreventManualRespawn != 0;
    mAnimOutPhysIn->mIsForceBraking = mForceBrake != 0;
    mPreventManualRespawn = 0;
    // The players' board settings; the AI skaters ride the default ones.
    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    if (GetAIController() == NULL)
    {
        mAnimOutPhysIn->mTruckTightness = players->GetPhysicsSetting(mPlayerID, BE::ePhysicsSetting_TruckTightness);
        mAnimOutPhysIn->mWheelHardness = players->GetPhysicsSetting(mPlayerID, BE::ePhysicsSetting_WheelStiffness);
    }
    else
    {

        mAnimOutPhysIn->mTruckTightness = 0.3f;
        mAnimOutPhysIn->mWheelHardness = kWheelStiffnessDefault;
    }



    mPhysical->SetPhysUpdateData(mAnimOutPhysIn);



    if (mpTracerManager != NULL)
        mpTracerManager->Update();


    if (mAIController != NULL)
    {

        PROFILE_SCOPE(mAIController_Update);
        mAIController->Update(dT);
    }

    // The one-shot inputs were handed over.
    mLivingWorldImpulseActive = 0;
    mExternalPlayerResetActive = 0;

    mAIPhysicsInputActive = 0;
}

/**
  \brief Updates the bread crumbs of a player's skater (the AI skaters leave none).
*/
// 0x82A4BF40
void Actor::PostPhysicsUpdate()
{

    if (GetAIController() == NULL)
    {
        PROFILE_SCOPE(BreadCrumbSystem_Update);
        mpBreadCrumbs->Update();
    }
}

/**
  \brief Collision with another entity: only printed.
  \param contactInfo  The contact.
  \return false (the collision is not handled).
*/
// 0x82A3B8E0
bool Actor::OnEntityCollision(const Physics::ContactInfo &contactInfo)
#line 929
{
    XCORE_PRINT("Physics", "Actor Collided");
    return false;
}

/**
  \brief The input of the skater's player.
  \return The input, or NULL when the AI controls the skater.
*/
// 0x82A43BC8
Input::InputSK8 *Actor::GetInput()
#line 935
{
    if (GetAIController() != NULL)
    {
        return NULL;
    }


    return TheSimulation::Get().GetInputManager().GetInput(mPlayerID);

}

/**
  \brief Logs the skater for the synchronisation check: the player, transform and brake always;
         at the medium level the animation, physics and bread crumbs; at the high level also the
         counters, flags, the physics input, the action and motion graphs and, for an entity log,
         the physics world.
  \param log  The log.
*/
// 0x82A56640
void Actor::GetSyncLog(SyncLog &log) const
#line 947
{
    log.AddToken(MakeTableToken(log, "Actor", TableSyncToken::PUSH));

    log.AddToken(MakeValueToken(log, "mPlayerID", mPlayerID));
    DoCRC(log, GetTransform()); SyncToken *transformToken = MakeValueToken(log, "mTransform", GetTransform());
    log.AddToken(transformToken); DoCRC(log, mForceBrake); log.AddToken(MakeValueToken(log, "mForceBrake", mForceBrake));


    TheSimulation::Get().GetInputManager().GetInput(mPlayerID)->GetSyncLog(log);

    switch (log.GetSyncLevel())
    {
        case SyncLog::SL_High:
        {
            DoCRC(log, mSetTransformCount); log.AddToken(MakeValueToken(log, "mSetTransformCount", mSetTransformCount));
            DoCRC(log, mTeleportCount); log.AddToken(MakeValueToken(log, "mTeleportCount", mTeleportCount));
            DoCRC(log, mExternalPlayerResetActive); log.AddToken(MakeValueToken(log, "mExternalPlayerResetActive", mExternalPlayerResetActive));
            DoCRC(log, mManualWipeOut); log.AddToken(MakeValueToken(log, "mManualWipeOut", mManualWipeOut));
            DoCRC(log, mLivingWorldImpulseActive); log.AddToken(MakeValueToken(log, "mLivingWorldImpulseActive", mLivingWorldImpulseActive));
            DoCRC(log, mForceBrake); log.AddToken(MakeValueToken(log, "mForceBrake", mForceBrake));
            DoCRC(log, (int)mLastSetFootForward); log.AddToken(MakeValueToken(log, "mLastSetFootForward", (int)mLastSetFootForward));

            log.AddToken(MakeTableToken(log, "AnimOutPhysIn", TableSyncToken::PUSH));
            // At most the first 30 bones.
            for (unsigned int bone = 0; bone < eastl::min_alt(30u, (unsigned int)mAnimOutPhysIn->mSize); ++bone) { DoCRC(log, mAnimOutPhysIn->poseBuffer[bone]); log.AddToken(MakeValueArrayToken(log, "PoseBuffer", mAnimOutPhysIn->poseBuffer[bone], bone)); }
            DoCRC(log, mAnimOutPhysIn->mBoardIsFlipped); log.AddToken(MakeValueToken(log, "mBoardIsFlipped", mAnimOutPhysIn->mBoardIsFlipped));
            DoCRC(log, mAnimOutPhysIn->mTimeDelta); log.AddToken(MakeValueToken(log, "mTimeDelta", mAnimOutPhysIn->mTimeDelta));
            DoCRC(log, mAnimOutPhysIn->mCompression); log.AddToken(MakeValueToken(log, "mCompression", mAnimOutPhysIn->mCompression));

            log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));

            log.AddToken(MakeTableToken(log, "ActionGraph", TableSyncToken::PUSH));

            mpActionGraph->GetActionGraphIntents().GetSyncLog(log);
            mpActionGraph->GetController()->GetSyncLog(log);

            log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));

            log.AddToken(MakeTableToken(log, "MotionGraph", TableSyncToken::PUSH));

            mSkaterMotionGraph->GetSyncLog(log);
            mSkaterMotionGraph->GetMotionGraphIntents().GetSyncLog(log);
            mSkaterMotionGraph->GetController()->GetSyncLog(log);

            log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));

            if (log.GetSyncScope() == SyncLog::SS_Entity)
            {

                TheSimulation::Get().GetPhysicsWorld().GetSyncLog(log);
            }
        }
        // Fall through: the high level logs everything the medium level does.
        case SyncLog::SL_Med:
        {
            mSkaterAnim->GetSyncLog(log);
            mPhysical->GetSyncLog(log);
            mpBreadCrumbs->GetSyncLog(log);
            break;
        }
        default:
            break;
    }

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

/**
  \brief Fills the action graph intents for this frame: from the AI controller, or from the
         player's input; adds the manual wipe-out and forced brake requests.
*/
// 0x82A5AD08
void Actor::GenerateActionGraphIntents()
#line 1016
{
    PROFILE_FUNCTION();

    Intents &actionGraphIntents = mpActionGraph->GetActionGraphIntents();
    actionGraphIntents.clear();

    if (mAIController != NULL)
    {
        mAIController->GenerateActionGraphIntents(&actionGraphIntents);
    }
    else
    {
        mActionGraphInputListener.Fill(actionGraphIntents);
        mActionGraphInputListener.Clear();
    }

    // A wipe-out asked for by hand, unless the skater is wiping out already.
    if (mManualWipeOut && !GetPhysOut()->GetState()->GetIsWipingOut())
    {
        actionGraphIntents[Skater::WipeOutRequestIntent] = 1.0f;
    }
    mManualWipeOut = 0;


    if (mForceBrake)
    {
        actionGraphIntents[Skater::ForceBrakeIntent] = 1.0f;
    }

    AI::AIController::DebugDisplayIntents(this, actionGraphIntents);
}

/**
  \brief Whether another skater is within 10 metres.
  \param actor  The other skater.
*/
// 0x82A3B940
bool Actor::CanSeeSkater(const Actor *actor) const
#line 1049
{



    return rw::math::vpu::MagnitudeSquared(GetPosition() - actor->GetPosition()) < 100.0f;
}

/**
  \brief The action graph's crouch intent.
  \param outIntentValue  Receives the intent's value when there is one.
  \return Whether the action graph has the intent.
*/
// 0x82A57430
bool Actor::GetCrouchIntent(float &outIntentValue) const
#line 1058
{
    const Intents &actionGraphIntents = mpActionGraph->GetActionGraphIntents();
    return actionGraphIntents.HasIntent(Skater::CrouchIntent, outIntentValue);
}

/**
  \brief Sets the skater's opacity.
  \param opacity         0 (invisible) to 1.
  \param mainCameraOnly  Whether it applies to the main camera only.
*/
// 0x82A3BA18
void Actor::SetOpacity(float opacity, bool mainCameraOnly)
#line 1064
{
    mSkaterAnim->SetOpacity(opacity, mainCameraOnly);
}

/**
  \brief The skater's opacity.
*/
// 0x82A3BA38
float Actor::GetOpacity() const
#line 1069
{
    return mSkaterAnim->GetOpacity();
}

/**
  \brief Fades the skater in after a teleport and out when asked; otherwise uses the camera's
         opacity for the skater it follows.
  \param dT  Frame time.
*/
// 0x82A43C88
void Actor::UpdateSkaterOpacity(const float dT)
#line 1074
{
    // Fading in.
    const float fadeInTime = kSkaterFadeInTime;
    if (mTimeSinceFadeInStarted < fadeInTime)
    {
        // A skater that still collides with the world only stays half faded in.
        if (GetPhysOut()->GetState()->GetCollideWithWorldOnly()

            && mTimeSinceFadeInStarted > fadeInTime * 0.5f)
        {
            mTimeSinceFadeInStarted -= dT;
        }

        mSkaterAnim->SetOpacity(rw::math::vpu::Clamp(mTimeSinceFadeInStarted / kSkaterFadeInTime, 0.0f, 1.0f), false);
    }

    else if (mTimeSinceFadeOutStarted < kSkaterFadeOutTime)
    {
        mSkaterAnim->SetOpacity(1.0f - rw::math::vpu::Clamp(mTimeSinceFadeOutStarted / kSkaterFadeOutTime, 0.0f, 1.0f), false);
    }
    else
    {
        Camera::CameraManager &cameraManager = TheSimulation::Get().GetCameraManager();

        if (cameraManager.GetCameraSkater() == this)
        {
            const float cameraOpacity = cameraManager.GetCameraSkaterOpacity();
            mSkaterAnim->SetOpacity(cameraOpacity, true);
        }
        else
        {
            mSkaterAnim->SetOpacity(1.0f, false);
        }
    }

    mTimeSinceFadeInStarted += dT; mTimeSinceFadeOutStarted += dT;
}

/**
  \brief How long the skater takes to fade out.
*/
// 0x82A3BA58
float Actor::GetFadeOutTime() const
#line 1113
{
    return kSkaterFadeOutTime;
}

/**
  \brief Starts fading the skater out (unless it is fading out already) or stops the fade-out.
  \param fade  Whether to fade out.
*/
// 0x82A3BA78
void Actor::SetFadingOut(bool fade)
#line 1118
{
    if (fade)
    {
        if (mTimeSinceFadeOutStarted > kSkaterFadeOutTime)
        {
            mTimeSinceFadeOutStarted = 0.0f;
        }
    }
    else
    {
        mTimeSinceFadeOutStarted = rw::math::MAX_FLOAT;
    }
}

/**
  \brief Whether the skater is fading in.
*/
// 0x82A3BAD8
bool Actor::IsFadingIn() const
#line 1133
{
    return mTimeSinceFadeInStarted < kSkaterFadeInTime;
}

} // namespace Sk8
