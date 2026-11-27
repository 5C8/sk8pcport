// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Living world pedestrian: construction, navigation rig tests, intents, collision response, animation and debug drawing.

#include "Pedestrian.h"

#include "be/be_game.h"
#include "be/be_profile.h"
#include "livingworld/model/lwpedestrianmodel.h"
#include "generated/attribsys/classes/livingworld_entities.h"
#include "generated/attribsys/classes/livingworld_entity_animation_debuginfo.h"
#include "generated/attribsys/classes/livingworld_entitycategories.h"
#include "generated/attribsys/classes/livingworld_models.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/aigraph.h"
#include "entity/SkaterManager.h"
#include "interfaces/ivehicle.h"
#include "livingworld/collision/livingworldcollisionbody.h"
#include "livingworld/collision/lwpedestriancollision.h"
#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld/headtracking/livingworldheadtracking.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/livingworldorientationoperations.h"
#include "livingworld/postadjust/livingworldpostadjust.h"
#include "livingworld/spatialadjust/livingworldspatialadjust.h"
#include "livingworld/util/geotests.h"
#include "livingworld_ai/intent/intentgen.h"
#include "livingworld_ai/pathogen/meshstore.h"
#include "livingworld_ai/pathogen/navrig.h"
#include "livingworld_ai/pathogen/navrigvalidator.h"
#include "livingworld_ai/pathogen/targetprovider.h"
#include "livingworld_ai/state/pedestrianaistate.h"
#include "livingworld_ai/waypoint/waypointgroup.h"
#include "physics/collision/customcollision.h"
#include "physics/output/data/physout.h"
#include "rw/math/vpu/detail/matrix44affine_type_inline.h"
#include "rw/physics/assembly.h"
#include "rw/physics/part.h"
#include "rw/physics/rigidbodymethods.h"
#include "scaffold/attrib/attribsysutils.h"
#include "scaffold/core/math/math.h"
#include "sim/sim.h"
#include "state/statehierarchicalcontroller.h"
#include "state/StateState.h"

#include <xboxmath.h>

namespace Sk8 {

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;

static cVarBoolRef kDisplayPedestrianEntityIds("AI", "kDisplayPedestrianEntityIds", "Display Pedestrian Entity IDs", false, NULL);
static cVarBoolRef kShowPedTargets("AI_Navigation", "kShowPedTargets", "0. Show Pedestrian Targets", false, NULL);
static cVarBoolRef kShowTrajectoryPosition("Animation_Debug", "kShowTrajectoryPosition", "Show Trajectory Position", false, NULL);
static cVarBoolRef kShowPacketNavTarget("Animation_Debug", "kShowPacketNavTarget", "Show Packet Nav Target", false, NULL);
static cVarBoolRef kShowSpeedVector("Animation_Debug", "kShowSpeedVector", "Show Speed Vector", false, NULL);
static cVarBoolRef kShowHeadTrackingTarget("Animation_Debug", "kShowHeadTrackingTarget", "Show Head Tracking Target", false, NULL);
static cVarBoolRef kShowPedestrianUpVector("Animation_Debug", "kShowPedestrianUpVector", "Show Pedestrian Up Vector", false, NULL);
static cVarBoolRef kEnablePedestrianMotionGraphPools("Animation_Debug", "kEnablePedestrianMotionGraphPools", "Enable Pedestrian Motion Graph Pools", true, NULL);
static cVarBoolRef kUseTestMotionGraph("Animation_Debug", "kUseTestMotionGraph", "Use Test MotionGraph on All Pedestrians", false, NULL);
static cVarBoolRef kShowGroundPosNormal("AI_SpatialAdjust", "kShowGroundPosNormal", "Show Ground Pos and Normal", false, NULL);
static cVarBoolRef kShowPositions("AI", "kShowPositions", "Show Pedestrian Positions", false, NULL);
static cVarBoolRef kShowStateStorage("AI", "kShowStateStorage", "Show AI State Data", false, NULL);
static cVarBoolRef kShowStateStorageForJustGuards("AI", "kShowStateStorageForJustGuards", "Limit State Display For Just Guards", false, NULL);
static cVarBoolRef kShowPedPhysicsState("AI_Navigation", "kShowPedPhysicsState", "Show Pedestrian Physics State", false, NULL);
static cVarBoolRef kDebugNavigation("AI_Navigation", "kDebugNavigation", "Show Pedestrian Navigation", false, NULL);
static cVarBoolRef kDebugIntentMap("Animation_Debug", "kDebugIntentMap", "Show Intent Map Debug", false, NULL);
static cVarBoolRef kDebugRorSpring_ShowKDResults("AI_RulesOfRoad", "kDebugRorSpring_ShowKDResults", "Show RORSpring KD Test Results", false, NULL);
static cVarFloatRef kNavRigPhysicsLineFatness("AI_Pathogen_NavRig", "kNavRigPhysicsLineFatness", "Physics: Line Fatness", 0.3f, 0.01f, 82.0, NULL);
static cVarFloatRef kNavRigPhysicsLineYClearance("AI_Pathogen_NavRig", "kNavRigPhysicsLineYClearance", "Physics: Line Y Clearance", 0.4f, 0.01f, 4.0, NULL);
static cVarBoolRef kDoPedestrianAngleTests("AI_Pathogen_NavRig", "kDoPedestrianAngleTests", "Func: Sub: Do ped angle tests", false, NULL);
static cVarBoolRef kDoPedestrianHeadingTests("AI_Pathogen_NavRig", "kDoPedestrianHeadingTests", "Func: Sub: Do ped heading tests", false, NULL);
static cVarBoolRef kDoPedestrianSphereTests("AI_Pathogen_NavRig", "kDoPedestrianSphereTests", "Func: Sub: Do ped sphere tests", true, NULL);
static cVarBoolRef kDoVehicleSphereTests("AI_Pathogen_NavRig", "kDoVehicleSphereTests", "Func: Sub: Do vehicle sphere tests", true, NULL);
static cVarBoolRef kDoVehicleLineTests("AI_Pathogen_NavRig", "kDoVehicleLineTests", "Func: Sub: Do vehicle line tests", false, NULL);
static cVarBoolRef kDebugNavRigs("AI_Pathogen_NavRig", "kDebugNavRigs", "1. Show NavRigs", false, NULL);
static cVarBoolRef kDebugNavRigPedestrianTests("AI_Pathogen_NavRig", "kDebugNavRigPedestrianTests", "Z Show NavRig Pedestrian Tests", false, NULL);
static cVarBoolRef kShowNavRigPedTrajTest("AI_Pathogen_NavRig", "kShowNavRigPedTrajTest", "Z Show NavRig Ped Trajectory Tests", false, NULL);
static cVarBoolRef kDebugNavRigVehicleTests("AI_Pathogen_NavRig", "kDebugNavRigVehicleTests", "Z Show NavRig Vehicle Tests", false, NULL);
static cVarBoolRef kDebugPedestrianLineSphereTests("AI_Pathogen_NavRig", "kDebugPedestrianLineSphereTests", "Z Show Ped Line-Sphere Tests", false, NULL);
static cVarBoolRef kBatchNavRigLineTests("AI_Pathogen_NavRig", "kBatchNavRigLineTests", "Batch NavRig Line Tests", false, NULL);
static cVarFloatRef kInterPedestrianRadius("AI_Pathogen_NavRig", "kInterPedestrianRadius", "Tuner: InterPedestrian Line Test Radius", 1.0, 0.1f, 100.0, NULL);
static cVarFloatRef kPhysicsLineTestsLength("AI_Pathogen_NavRig", "kPhysicsLineTestsLength", "Tuner: Physics Tests Length", 5.0, 1.0, 20.0, NULL);
static cVarBoolRef kDoRAINPedIteration("AI_Navigation", "kDoRAINPedIteration", "Do RAIN Pedestrian Wander", true, NULL);
static cVarBoolRef kDebugNavigationType("AI_Navigation", "kDebugNavigationType", "Debug Nav Type", false, NULL);
static cVarIntRef kMaxAStarNoFiPathDepth("AI_Pathogen_AStar", "kMaxAStarNoFiPathDepth", "3. Max AStar NoFi PathDepth per test", 8, 3, 500, NULL);
static cVarIntRef kMaxAStarLoFiPathDepth("AI_Pathogen_AStar", "kMaxAStarLoFiPathDepth", "4. Max AStar LoFi PathDepth per test", 12, 3, 500, NULL);
static cVarIntRef kMaxAStarHiFiPathDepth("AI_Pathogen_AStar", "kMaxAStarHiFiPathDepth", "5. Max AStar HiFi PathDepth per test", 15, 3, 500, NULL);
static cVarFloatRef kMaxNavRigTopologyAngle("AI_Pathogen_NavRig", "kMaxNavRigTopologyAngle", "Tuner: Max NavRig Topology Adjust Angle", 60.0, 0.0, 180.0, NULL);
static cVarBoolRef kDebugAITimers("AI", "kDebugAITimers", "Debug AI State Timers", false, NULL);
static cVarFloatRef kPedestrianLookaheadTime("AI_Pathogen_NavRig", "kPedestrianLookaheadTime", "Pedestrian Look Ahead Time", 6.0, 0.0, 20.0, NULL);
static cVarFloatRef kRORSpring_MinDistance("AI_Navigation_Modifier_RulesOfRoad", "kRORSpring_MinDistance", "MinDistance", 3.0, 0.0, 15.0, NULL);
static cVarFloatRef kRORSpring_StopDistance("AI_Navigation_Modifier_RulesOfRoad", "kRORSpring_StopDistance", "StopDistance", 3.0, 0.0, 15.0, NULL);
static cVarFloatRef kRORSpring_DodgeDistance("AI_Navigation_Modifier_RulesOfRoad", "kRORSpring_DodgeDistance", "DodgeDistance", 2.0, 0.0, 15.0, NULL);
static cVarFloatRef kRORSpring_PredictTime("AI_Navigation_Modifier_RulesOfRoad", "kRORSpring_PredictTime", "PredictTime", 6.0, 0.0, 15.0, NULL);
static cVarFloatRef kRORSpring_KDRange("AI_Navigation_Modifier_RulesOfRoad", "kRORSpring_KDRange", "KD Near Range", 4.0, 0.0, 15.0, NULL);
static cVarFloatRef kPedChannelTransitionTime("AI_LivingWorld", "kPedChannelTransitionTime", "Ped Channel Transition Speed", 0.1f, 0.0, 1.0, NULL);
static cVarFloatRef kMaxNavRigTopologyTestDistance("AI_Pathogen_NavRig", "kMaxNavRigTopologyTestDistance", "Max Nav Rig TopologyDistance", 2.5, 0.0, 100.0, NULL);
static cVarBoolRef kShowLinearAngularForceMagnitude("AI_LivingWorld_Collision", "kShowLinearAngularForceMagnitude", "Show Linear/Angular Force Magnitude", false, NULL);
static cVarBoolRef kUseSecondaryBodyForKnockDownTriggers("AI_LivingWorld_Collision_Pedestrian", "kUseSecondaryBodyForKnockDownTriggers", "Use Secondary Body For Knock Down Triggers", true, NULL);
static cVarFloatRef kSkaterCollisionsIgnoranceRadiusFactor("AI_LivingWorld_Collision_Pedestrian", "kSkaterCollisionsIgnoranceRadiusFactor", "Collisions Ignorance Radius Factor: Skaters", 16.0, 0.01f, 100.0, NULL);
static cVarFloatRef kPedCollisionsIgnoranceRadiusFactor("AI_LivingWorld_Collision_Pedestrian", "kPedCollisionsIgnoranceRadiusFactor", "Collisions Ignorance Radius Factor: Other Peds", 1.3f, 0.01f, 100.0, NULL);
static cVarBoolRef kDebugSkaterAvoidanceNavModifier_AvoidNPCSkaters("AI_Navigation_Modifier_SkaterAvoidance", "kDebugSkaterAvoidanceNavModifier_AvoidNPCSkaters", "Avoid NPC Skaters", true, NULL);
static cVarFloatRef kDebugSkaterAvoidanceNavModifier_PredictTime("AI_Navigation_Modifier_SkaterAvoidance", "kDebugSkaterAvoidanceNavModifier_PredictTime", "PredictTime", 2.0, 0.0, 15.0, NULL);
static cVarFloatRef kDebugSkaterAvoidanceNavModifier_DodgeDistance("AI_Navigation_Modifier_SkaterAvoidance", "kDebugSkaterAvoidanceNavModifier_DodgeDistance", "DodgeDistance", 1.15f, 0.0, 15.0, NULL);
static cVarBoolRef kDebugNavModifiers("AI_Navigation_Modifier", "kDebugNavModifiers", "1. Debug NavModifiers", false, NULL);
static cVarFloatRef kMinRotateToTargetAngle("AI_LivingWorld", "kMinRotateToTargetAngle", "Min Rotate To Target Angle", 1.0, 0.0, 10.0, NULL);
/// Attribute keys of the living world entity categories, indexed by ePedType (IsPedCategory,
/// DoReverseAttribCategoryLookup).
unsigned __int64 Pedestrian::sPedTypeEntityCategoryAttribKey[6] =
{
    Attrib::StringToKey("ped_class_adult"),
    Attrib::StringToKey("ped_class_business"),
    Attrib::StringToKey("ped_class_granny"),
    Attrib::StringToKey("ped_class_jock"),
    Attrib::StringToKey("ped_class_security"),
    Attrib::StringToKey("ped_class_teen"),
};
static cVarBoolRef kShowCurrentAnimationName("Animation_Debug", "kShowCurrentAnimationName", "Show Current Animation Name", false, NULL);
static cVarBoolRef kShowCurrentIntentValues("Animation_Debug", "kShowCurrentIntentValues", "Show Current Intent Valeus", false, NULL);
static cVarBoolRef kShowActionGraphCurrentState("Animation_Debug", "kShowActionGraphCurrentState", "Show Current ActionGraph State", false, NULL);
static cVarBoolRef kShowMotionGraphtCurrentState("Animation_Debug", "kShowMotionGraphtCurrentState", "Show Current MotionGraph State", false, NULL);
static cVarBoolRef kShowDebugTextOnAllCharacters("Animation_Debug", "kShowDebugTextOnAllCharacters", "Show Debug Text on all Characters", false, NULL);
static cVarBoolRef kShowActualCharacterSpeed("Animation_Debug", "kShowActualCharacterSpeed", "Show Measured Speed of the Character", false, NULL);
static cVarBoolRef kShowFootDownTags("Animation_Debug", "kShowFootDownTags", "Show Foot Down Tags", false, NULL);
static cVarBoolRef kShowSimSideSkeleton("Animation_Debug", "kShowSimSideSkeleton", "Show Sim-Side Skeleton", false, NULL);
static cVarBoolRef kShowAnimationTree("Animation_Debug", "kShowAnimationTree", "Show Animation Tree", false, NULL);
static cVarBoolRef kShowNoCullPedestrians("Challenge_ActivityManager_LivingWorld", "kShowNoCullPedestrians", "Highlight Non-Cull Characters", false, NULL);
static cVarFloatRef kNoCullHighlightRadius("Challenge_ActivityManager_LivingWorld", "kNoCullHighlightRadius", "Living World No Cull Highlight Radius", 3.0, 0.1f, 30.0, NULL);
static cVarFloatRef kAnimationNameCullRadius("Animation_Debug", "kAnimationNameCullRadius", "Animation Name Cull Radius", 40.0, 20.0, 200.0, NULL);
/// Take-down moves a security guard can use on a skater (DetermineTakeDownType): approach direction,
/// animation attribute, time and distance to contact, whether it is a dive, and the debug name.
/// The last entry is the "no take-down" result.
const Pedestrian::tTakeDown_Data Pedestrian::sTakeDownData[8] =
{
    { eTakeDownDir_Front, "PushFront", 0.33f, 0.95f, false, "PushFront" },
    { eTakeDownDir_Left, "PushLeft", 0.33f, 0.95f, false, "PushLeft" },
    { eTakeDownDir_Right, "PushRight", 0.33f, 1.22f, false, "PushRight" },
    { eTakeDownDir_Left, "CheckLeft", 0.4f, 1.1f, false, "CheckLeft" },
    { eTakeDownDir_Right, "CheckRight", 0.4f, 1.13f, false, "CheckRight" },
    { eTakeDownDir_Front, "DiveFront", 0.23f, 1.33f, true, "DiveFront" },
    { eTakeDownDir_Front, "DiveFront", 0.23f, 1.5f, true, "DiveFront_CatchAll" },
    { eTakeDownDir_None, "", 1000.0f, 1000.0f, false, "NoTakeDown" },
};

/**
  \brief Console command: toggles the display of the pedestrians' entity ids.
*/
// 0x82B29010
void ToggleDisplayPedestrianEntityIds()
{
    kDisplayPedestrianEntityIds.Set(!kDisplayPedestrianEntityIds);
}

/**
  \brief Constructs a pedestrian: its intent generator, AI state, animation data (with the motion graph
         its entity animation names), post adjust, head tracking, spatial adjust and nav rig, each in its
         living world memory store; then the nav modifiers and its entity category.
  \param entityKey  The living world entity collection.
  \param modelKey   The living world model collection.
  \param info       Bind pose, skeleton and motion graph pool of the animation.
*/
// 0x82B4E130
Pedestrian::Pedestrian(unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo &info)
    : ILivingEntity(LivingWorld::eBaseEntityType_PEDESTRIANTYPE, entityKey, modelKey)
    , ICollidable(this)
    , Anim::IAnimInfo(this)
    , Anim::IAnimRemap(this)
    , Anim::IAnimOperation(this)
    , IPedestrian(this)
    , mMeshNavigation(this)
    , mPhysicsNavigation(this)
    , mpNavigation(NULL)
    , mpIntent(NULL)
    , mpAnimData(NULL)
    , mpAIStateStorage(NULL)
    , mpPostAdjust(NULL)
    , mPedStateOut(this)
    , mPerception(this)
    , mRainPedestrianTarget(this)
    , mChallengeOwner(NULL)
    , mbHasCellPhone(false)
    , mbIsNavigating(false)
    , mbIsSlideable(true)
    , mbSmoothingEnabled(true)
    , mbAllowNavRigOverrides(true)
#line 234
{
    PROFILE_FUNCTION();
    Attrib::Gen::livingworld_entities ped(entityKey, 0);
    Attrib::Gen::livingworld_models modelInfo(modelKey, 0);

    {
#line 243
        PROFILE_SCOPE(PedConstruct0A);
        mpNavigation = &mPhysicsNavigation;
        void *pIntentMem = TheSimulation::Get().GetLivingWorldManager().GetLWMemory().RequestBlock(LivingWorld::Memory::eMemStore_Intent);
        mpIntent = new (pIntentMem) LivingWorld::IntentGen();
        void *pStateMem = TheSimulation::Get().GetLivingWorldManager().GetLWMemory().RequestBlock(LivingWorld::Memory::eMemStore_AIState);
        mpAIStateStorage = new (pStateMem) LivingWorld::tPedestrianStateStorage();
    }

    {
#line 256
        PROFILE_SCOPE(PedConstruct0B);
        mbIsSlideable = ped.SlideableAfterCollision();
        void *pAnimMem = TheSimulation::Get().GetLivingWorldManager().GetLWMemory().RequestBlock(LivingWorld::Memory::eMemStore_AnimData);
        mpAnimData = new (pAnimMem) LivingWorld::tAnimData(this, info.BindPose, info.Hierarchy, ped.AnimationInfo(), modelInfo.Model_Type(), info.MotionGraphPool);
    }

    {
#line 270
        PROFILE_SCOPE(LoadPedMotionGraph);
        const char *motionGraphFile = mpAnimData->PedAnimData.GetEntityAnimationData().MotionGraphFile();
        if (kUseTestMotionGraph)
        {
            motionGraphFile = "state/livingworldentities/pedestrian/motiongraph_test.xml";
        }
        mpAnimData->PedMotionGraph.GetController()->Load(motionGraphFile);
    }

    {
#line 282
        PROFILE_SCOPE(PedConstruct1);
        void *pMem = TheSimulation::Get().GetLivingWorldManager().GetLWMemory().RequestBlock(LivingWorld::Memory::eMemStore_PostAdjustData);
#line 284
        XCORE_ASSERT(pMem);
        mpPostAdjust = new (pMem) LivingWorld::cLivingWorldPostAdjust(info, ped.PostAdjust());

        pMem = TheSimulation::Get().GetLivingWorldManager().GetLWMemory().RequestBlock(LivingWorld::Memory::eMemStore_HeadTracking);
#line 288
        XCORE_ASSERT(pMem);
        mpHeadTracking = new (pMem) LivingWorld::cLivingWorldHeadTracking(ped.HeadTracking());

        pMem = TheSimulation::Get().GetLivingWorldManager().GetLWMemory().RequestBlock(LivingWorld::Memory::eMemStore_SpatialAdjust);
#line 292
        XCORE_ASSERT(pMem);
        mpSpatialAdjust = new (pMem) LivingWorld::cLivingWorldSpatialAdjust();

        void *pNavRigMem = TheSimulation::Get().GetLivingWorldManager().GetLWMemory().RequestBlock(LivingWorld::Memory::eMemStore_NavRig);
        mpNavRig = new (pNavRigMem) Pathogen::NavRig();

        mNavModifier[0] = &mPedestrianNavModifier;
        mNavModifier[1] = &mSkaterAvoidanceNavModifier;
        mNavModifier[2] = &mVehicleAvoidanceNavModifier;
        mNavModifier[0]->Init(&mMeshNavigation);
        mNavModifier[1]->Init(&mMeshNavigation);
        mNavModifier[2]->Init(&mMeshNavigation);

        mpAIStateStorage->Reset();
    }

    DoReverseAttribCategoryLookup();
}

/**
  \brief Unlocks the pedestrian's waypoint, then destroys its intent generator, animation data, pathing
         chain, AI state, post adjust, head tracking, spatial adjust and nav rig and gives their blocks
         back to the living world memory stores.
*/
// 0x82B4EED0
Pedestrian::~Pedestrian()
{
    WaypointGroup *waypointGroup = TheSimulation::Get().GetLivingWorldManager().GetWaypointByGUID(mWaypointRef.mWaypointGroupGUID);
    if (waypointGroup != NULL)
    {
        Waypoint *waypoint = waypointGroup->GetWaypoint(mWaypointRef.mWaypointId);
        if (waypoint != NULL)
        {
            waypoint->UnLockWaypoint(this);
        }
    }

    mpNavigation = NULL;

    mpIntent->~IntentGen();
    TheSimulation::Get().GetLivingWorldManager().GetLWMemory().FreeBlock(LivingWorld::Memory::eMemStore_Intent, mpIntent);
    mpIntent = NULL;

    mpAnimData->~tAnimData();
    TheSimulation::Get().GetLivingWorldManager().GetLWMemory().FreeBlock(LivingWorld::Memory::eMemStore_AnimData, mpAnimData);
    mpAnimData = NULL;

    ClearPathingMasterSlaveChain();

    mpAIStateStorage->~tPedestrianStateStorage();
    TheSimulation::Get().GetLivingWorldManager().GetLWMemory().FreeBlock(LivingWorld::Memory::eMemStore_AIState, mpAIStateStorage);
    mpAIStateStorage = NULL;

    mpPostAdjust->~cLivingWorldPostAdjust();
    TheSimulation::Get().GetLivingWorldManager().GetLWMemory().FreeBlock(LivingWorld::Memory::eMemStore_PostAdjustData, mpPostAdjust);
    mpPostAdjust = NULL;

    mpHeadTracking->~cLivingWorldHeadTracking();
    TheSimulation::Get().GetLivingWorldManager().GetLWMemory().FreeBlock(LivingWorld::Memory::eMemStore_HeadTracking, mpHeadTracking);
    mpHeadTracking = NULL;

    mpSpatialAdjust->~cLivingWorldSpatialAdjust();
    TheSimulation::Get().GetLivingWorldManager().GetLWMemory().FreeBlock(LivingWorld::Memory::eMemStore_SpatialAdjust, mpSpatialAdjust);
    mpSpatialAdjust = NULL;

    mpNavRig->~NavRig();
    TheSimulation::Get().GetLivingWorldManager().GetLWMemory().FreeBlock(LivingWorld::Memory::eMemStore_NavRig, mpNavRig);
    mpNavRig = NULL;
}

/**
  \brief Resets the pedestrian's head tracking.
*/
// 0x82B22C70
void Pedestrian::Reset()
{
    mpHeadTracking->Reset();
}

/**
  \brief Creates the models through the base, notes whether the pedestrian model carries a cell phone and
         loads the AI graph its entity attributes name.
  \param recipeID  The model recipe.
*/
// 0x82B402D0
void Pedestrian::InitModels(assman::cAssetID recipeID)
{
    Attrib::Gen::livingworld_entities entityAttribs(GetEntityKey(), 0);
#line 369
    PROFILE_SCOPE(PedInitModels);
    ILivingEntity::InitModels(recipeID);

#line 373
    XCORE_ASSERT(this->GetLivingWorldCollision() != 0);
    const LivingWorld::LWPedestrianModel *pedestrianModel = static_cast<const LivingWorld::LWPedestrianModel *>(mpLivingWorldCollision->GetLivingWorldModel());
    if (pedestrianModel != NULL)
    {
        mbHasCellPhone = pedestrianModel->HasCellPhone();
    }

    LoadAIGraph(entityAttribs.StateGraphFileName());
}

/**
  \brief Creates the pedestrian's living world collision object in the collision object memory store.
*/
// 0x82B2F1E8
void Pedestrian::CreateLivingWorldCollision()
{
    void *pBlock = TheSimulation::Get().GetLivingWorldManager().GetLWMemory().RequestBlock(LivingWorld::Memory::eMemStore_CollisionObjectData);
    LivingWorld::cLWPedestrianCollision *pCollision = new (pBlock) LivingWorld::cLWPedestrianCollision();
#line 389
    XCORE_ASSERT(pCollision != 0);
    mpLivingWorldCollision = pCollision;
}

/**
  \brief Adds the world collision part transform: the target transform, or while animating the spine
         bone (its whole transform while colliding, else only its position), orthonormalized and turned
         by the part offset (a quarter turn about x, or about -y while colliding). Without animation the
         position is lifted by the collision body shift unless the hi LOD model comes from the pipe.
  \param partTransforms  Receives the transform.
*/
// 0x82B47498
void Pedestrian::FillWorldCollisionPartTargetTransforms(eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms)
{
    LivingWorld::cLivingWorldCollision *pCollision = mpLivingWorldCollision;
    rw::math::vpu::Matrix44Affine bodyTransform = m_pCoreData->mTargetTransform;
    rw::math::vpu::Matrix44Affine partOffset = rw::math::vpu::Matrix44AffineFromXRotationAngle(rw::math::vpu::VecFloat(rw::math::fpu::HALF_PI));

    if (LivingWorld::cLivingWorldAnimManager::ValidAnimatingPedestrian(this))
    {
        const bool colliding = pCollision->IsColliding();
        const rw::math::vpu::Matrix44Affine spine = GetAnimData().SimLODBoneGlobal[LivingWorld::tAnimData::eAnimBoneLookup_Spine1];
        if (colliding)
        {
            bodyTransform = spine;
            partOffset = rw::math::vpu::Matrix44AffineFromYRotationAngle(rw::math::vpu::VecFloat(-rw::math::fpu::HALF_PI));
        }
        else
        {
            bodyTransform.wAxis = spine.wAxis;
        }
    }
    else if (!mpLivingWorldCollision->GetLivingWorldModel()->IsWorldCollisionModelHiLODFromPipe())
    {
        const rw::math::vpu::Vector3 upVector = rw::math::vpu::GetVector3_YAxis();
        bodyTransform.wAxis = bodyTransform.wAxis + pCollision->GetCollisionBodyShiftAmount(upVector) + upVector * 0.2f;
    }

    bodyTransform = rw::math::vpu::OrthoNormalize3x3(bodyTransform);
    const rw::math::vpu::Matrix44Affine part = rw::math::vpu::Mult(partOffset, bodyTransform);
    partTransforms.push_back(part);
}

/**
  \brief Adds the two skater collision part transforms: as the world part, from the hips bone, moved on
         by the velocity over one update.
  \param partTransforms  Receives the transforms.
*/
// 0x82B47828
void Pedestrian::FillSkaterCollisionPartTargetTransforms(eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms)
{
    LivingWorld::cLivingWorldCollision *pCollision = mpLivingWorldCollision;
    rw::math::vpu::Matrix44Affine bodyTransform = m_pCoreData->mTargetTransform;
    rw::math::vpu::Matrix44Affine partOffset = rw::math::vpu::Matrix44AffineFromXRotationAngle(rw::math::vpu::VecFloat(rw::math::fpu::HALF_PI));

    if (LivingWorld::cLivingWorldAnimManager::ValidAnimatingPedestrian(this))
    {
        const bool colliding = pCollision->IsColliding();
        const rw::math::vpu::Matrix44Affine hips = GetAnimData().SimLODBoneGlobal[LivingWorld::tAnimData::eAnimBoneLookup_Hips];
        if (colliding)
        {
            bodyTransform = hips;
            partOffset = rw::math::vpu::Matrix44AffineFromYRotationAngle(rw::math::vpu::VecFloat(-rw::math::fpu::HALF_PI));
        }
        else
        {
            bodyTransform.wAxis = hips.wAxis;
        }
    }
    else if (!pCollision->GetLivingWorldModel()->IsSkaterCollisionModelFromPipe())
    {
        const rw::math::vpu::Vector3 upVector = rw::math::vpu::GetVector3_YAxis();
        bodyTransform.wAxis = bodyTransform.wAxis + pCollision->GetCollisionBodyShiftAmount(upVector) + upVector * 0.2f;
    }

    bodyTransform = rw::math::vpu::OrthoNormalize3x3(bodyTransform);
    bodyTransform.wAxis += GetVelocity() * kUpdateTime;

    const rw::math::vpu::Matrix44Affine upperPart = rw::math::vpu::Mult(partOffset, bodyTransform);
    const rw::math::vpu::Matrix44Affine lowerPart = rw::math::vpu::Mult(partOffset, bodyTransform);
    partTransforms.push_back(upperPart);
    partTransforms.push_back(lowerPart);
}

/**
  \brief Points the navigation at the target iterator of a targeting mode, then seeks again. Road
         network targeting follows the RAIN pedestrian network when it is loaded and enabled, else wanders
         in random directions.
  \param type  The targeting mode.
*/
// 0x82B2F2D8
void Pedestrian::SwitchTargetingMode(LivingWorld::ITargetIterator::eTargetingModeType type)
{
    LivingWorld::Navigation *navigation = mpNavigation;
    if (navigation != NULL)
    {
        switch (type)
        {
        case LivingWorld::ITargetIterator::eTargetingModeType_Flee:
            navigation->SetCurrentTargetIterator(mFleeTargetIterator);
            break;
        case LivingWorld::ITargetIterator::eTargetingModeType_PedestrianChase:
            navigation->SetCurrentTargetIterator(mPedestrianChaseTargetIterator);
            break;
        case LivingWorld::ITargetIterator::eTargetingModeType_SecurityChase:
            navigation->SetCurrentTargetIterator(mSecurityChaseTargetIterator);
            break;
        case LivingWorld::ITargetIterator::eTargetingModeType_RoadNetwork:
            if (TheSimulation::Get().GetLivingWorldManager().GetRAINMan().IsRAINRead() && kDoRAINPedIteration)
            {
                mpNavigation->SetCurrentTargetIterator(mRainPedestrianTarget);
            }
            else
            {
                mpNavigation->SetCurrentTargetIterator(mRandomDirectionIterator);
            }
            break;
        case LivingWorld::ITargetIterator::eTargetingModeType_Waypoint:
            navigation->SetCurrentTargetIterator(mWaypointTargetIterator);
            mWaypointTargetIterator.SetPedestrian(this);
            break;
        case LivingWorld::ITargetIterator::eTargetingModeType_VehicleFlee:
            navigation->SetCurrentTargetIterator(mVehicleFleeTargetIterator);
            mVehicleFleeTargetIterator.SetVehicleId(mpAIStateStorage->mHonkingVehicleId);
            break;
        default:
            break;
        }
        mpNavigation->Seek(false);
    }
}

/**
  \brief Selects the navigation object for a navigation type (None and Mesh use the mesh navigation).
  \param type  The navigation type to switch to.
*/
// 0x82B22C80
void Pedestrian::SwitchNavigationMode(LivingWorld::INavigation::eNavigationType type)
{
    if (type != mpNavigation->GetNavigationType())
    {
        switch (type)
        {
        case LivingWorld::INavigation::eNavigationType_None:
        case LivingWorld::INavigation::eNavigationType_Mesh:
            mpNavigation = &mMeshNavigation;
            break;
        case LivingWorld::INavigation::eNavigationType_Physics:
            mpNavigation = &mPhysicsNavigation;
            break;
        }
    }
}

/**
  \brief Passes a low-fidelity simulation rate switch on to the living world collision.
  \param fromType  The previous simulation type.
  \param toType    The new simulation type.
  \return          Always true.
*/
// 0x82B22D08
bool Pedestrian::OnLOSimFrameRateSwitch(LivingWorld::eLOSimType fromType, LivingWorld::eLOSimType toType)
{
    if (mpLivingWorldCollision != NULL)
    {
        mpLivingWorldCollision->OnLOSimFrameRateSwitch(fromType, toType, GetPhysicsIsland(), this);
    }

    return true;
}

/**
  \brief Places the nav rig at the pedestrian's position, facing along its transform's z axis.
*/
// 0x82B29038
void Pedestrian::TransformNavRig()
{
    mpNavRig->TransformRig(GetPosition(), Math::NormalizeSafe(GetTransform().zAxis));
}

/**
  \brief Tests the nav rig against the navigation path boundary, batched or immediately.
*/
// 0x82B290E0
void Pedestrian::ValidateNavRigAgainstPath()
{
    if (mbIsNavigating)
    {
        if (!kBatchNavRigLineTests)
        {
            GetNavigation()->ValidateNavRig(*mpNavRig);
        }
        else
        {
            GetNavigation()->AddNavRigPathBoundaryTestsToBatch(*mpNavRig);
        }
    }
}

/**
  \brief Tilts the nav rig to follow the nav mesh around the pedestrian.
*/
// 0x82B2F4B0
void Pedestrian::OrientNavRigToWorldTopology()
{
    if (mbIsNavigating)
    {
        const float maxTestDistance = kMaxNavRigTopologyTestDistance;
        const float maxAngle = kMaxNavRigTopologyAngle;
        Pathogen::MeshStore &meshStore = TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetMeshStore();
        mpNavRig->AdjustNavRigVerticalAngleToNavMesh(GetPosition(), meshStore, maxAngle, maxTestDistance);
    }
}

/**
  \brief Runs the nav rig's physics tests unless the cached results are reused this frame.
*/
// 0x82B22D68
void Pedestrian::ValidateNavRigAgainstPhysics()
{
    if (mbIsNavigating)
    {
        Pathogen::NavRig *navRig = mpNavRig;
        if (!navRig->ShouldReusePhysicsCache())
        {
            Pathogen::TargetProvider::ResolveNavRigWithPhysicsTests(GetPosition(), *navRig);
        }
    }
}

/**
  \brief Whether the pedestrian belongs to an entity category.
  \param category  The pedestrian type.
  \return          True if its entity category key is that type's.
*/
// 0x82B22DE0
bool Pedestrian::IsPedCategory(Pedestrian::ePedType category)
{
#line 604
    XCORE_ASSERT(category<ePedType_NUM);
    return mEntityCategoryKey == sPedTypeEntityCategoryAttribKey[category];
}

/**
  \brief Whether the pedestrian recognizes the player: in single player its entity attributes say so per
         hero rank of the profile; other game modes count as rank Pro.
  \return  True if the player is recognized.
*/
// 0x82B29180
bool Pedestrian::CanRecognizePlayer() const
{
    BE::ProfileBackEnd::eProgressionRank heroRank;
    if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_SinglePlayer)
    {
        BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
#line 624
        XCORE_ASSERT(profileBackEnd);
        heroRank = profileBackEnd->GetHeroRank();
    }
    else
    {
        heroRank = BE::ProfileBackEnd::eProgressionRank_Pro;
    }

    Attrib::Gen::livingworld_entities attribEntity(GetEntityKey(), 0);
    switch (heroRank)
    {
    case BE::ProfileBackEnd::eProgressionRank_Unknown:
    case BE::ProfileBackEnd::eProgressionRank_Amateur:
        return attribEntity.CanRecognizeAmature();
    case BE::ProfileBackEnd::eProgressionRank_Pro:
        return attribEntity.CanRecognizePro();
    case BE::ProfileBackEnd::eProgressionRank_Icon:
        return attribEntity.CanRecognizeIcon();
    default:
        return false;
    }
}

/**
  \brief Finds the entity category the pedestrian belongs to: the (last) category collection that lists
         its entity key among its members.
*/
// 0x82B2F5D8
void Pedestrian::DoReverseAttribCategoryLookup()
{
    eastl::vector<unsigned __int64> categoryKeys;
    AttribSysUtils::GetLeafCollections(Attrib::Gen::livingworld_entitycategories::ClassKey(), categoryKeys);

    for (eastl::vector<unsigned __int64>::iterator it = categoryKeys.begin(); it != categoryKeys.end(); ++it)
    {
        Attrib::Gen::livingworld_entitycategories category(*it, 0);
        const unsigned int numMembers = category.Num_Members();
        for (unsigned int i = 0; i < numMembers; ++i)
        {
            Attrib::RefSpec spec = category.Members(i);
            if (spec.GetCollectionKey() == GetEntityKey())
            {
                mEntityCategoryKey = *it;
            }
        }
    }
}

/**
  \brief Begins a batch of nav rig line test results.
*/
// 0x82B22E80
void Pedestrian::RegisterNavRig_BeginAddToBatch()
{
    mpNavRig->NotifyResultsBatchBegin();
}

/**
  \brief Applies the batched line test results to the nav rig.
*/
// 0x82B22E90
void Pedestrian::ReceiveNavRigLineTestBatch()
{
    mpNavRig->UpdateNavRigWithBatchResults();
}

/**
  \brief Ends a batch of nav rig line test results.
*/
// 0x82B22EA0
void Pedestrian::RegisterNavRig_EndAddToBatch()
{
    mpNavRig->NotifyResultsBatchEnd();
}

/**
  \brief Shortens the nav rig's rays where they run into nearby vehicles: each ray is tested against the
         vehicle's validator spheres and (optionally, batched or immediately) against its validator lines.
*/
// 0x82B2F790
void Pedestrian::ValidateNavRigAgainstVehicles()
{
    if (mbIsNavigating)
    {
        enum { kMaxNearVehicles = 6 };

        Pathogen::NavRigValidator &navRigValidator = TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetNavRigValidator();
        unsigned int numEntitiesFound = 0;
        const float maxRange = mpNavRig->GetMaxRange();
        ILivingEntity *pEntityList[kMaxNearVehicles];
        float distance[kMaxNearVehicles];
        TheSimulation::Get().GetLivingWorldManager().GetVehiclesWithinRange(GetPositionXZ(), maxRange, kMaxNearVehicles, pEntityList, distance, numEntitiesFound);

        for (unsigned int vehicleIndex = 0; vehicleIndex < numEntitiesFound; ++vehicleIndex)
        {
            const Vehicle::tVehicleNavRigValidator &vehicleValidator = static_cast<Vehicle *>(pEntityList[vehicleIndex])->GetNavRigValidator();
            if (distance[vehicleIndex] <= maxRange)
            {
                if (kDoVehicleSphereTests)
                {
                    for (unsigned int rayNum = 0; rayNum < Pathogen::NavRig::eNumTransforms; ++rayNum)
                    {
                        for (unsigned int sphereIndex = 0; sphereIndex < Vehicle::tVehicleNavRigValidator::eNumSpheres; ++sphereIndex)
                        {
                            const float radius = vehicleValidator.sphereRadii[sphereIndex];

                            // The sphere is tested at the pedestrian's height.
                            rw::math::vpu::Vector3 spherePos = vehicleValidator.spherePos[sphereIndex];
                            spherePos.SetY(GetPosition().GetY());

                            rw::math::vpu::VecFloat output_intersectDistance(1000.0f);
                            const bool intersects = geotest::LineSphereIntersection(GetPosition(), mpNavRig->GetRay(rayNum), spherePos, rw::math::vpu::VecFloat(radius), output_intersectDistance);
                            const float rayDistance = mpNavRig->GetDistance(rayNum);
                            const bool hit = intersects && output_intersectDistance < rayDistance;
                            if (hit)
                            {
                                mpNavRig->SetDistance(rayNum, output_intersectDistance);
                            }

                            if (kDebugPedestrianLineSphereTests)
                            {
                                const xcore::tRGBA fillColour = xcore::tRGBA::kTransparent;
                                xcore::tRGBA circleColour = xcore::tRGBA::kRed;
                                if (!hit)
                                {
                                    circleColour = xcore::tRGBA::kBlue;
                                }
                                Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                                debugOverlay.DrawCircle(spherePos + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), radius, 5, circleColour, fillColour, 12);
                                const rw::math::vpu::Vector3 hitPos = GetPosition() + mpNavRig->GetRay(rayNum) * output_intersectDistance;
                                if (hit)
                                {
                                    debugOverlay.DrawLine3D(hitPos - rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), hitPos + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), 1, xcore::tRGBA::kYellow, 12);
                                }
                            }
                        }
                    }
                }

                if (kDoVehicleLineTests)
                {
                    for (unsigned int rayNum = 0; rayNum < Pathogen::NavRig::eNumTransforms; ++rayNum)
                    {
                        if (!kBatchNavRigLineTests)
                        {
                            for (unsigned int lineIndex = 0; lineIndex < Vehicle::tVehicleNavRigValidator::eNumLines; ++lineIndex)
                            {
                                Physics::LineIntersectInfo info;
                                Physics::CustomCollision::Line_Line_Test(vehicleValidator.lineStarts[lineIndex], vehicleValidator.lineHeadings[lineIndex], GetPosition(), mpNavRig->GetRay(rayNum), info);
                                if (info.info != Physics::LineIntersectInfo::eIntersectInfo_Parallel)
                                {
                                    // Closest points of the two lines: they must be close, ahead on the ray, short of
                                    // its current distance and within the vehicle's line.
                                    const rw::math::vpu::Vector3 linePoint = vehicleValidator.lineStarts[lineIndex] + vehicleValidator.lineHeadings[lineIndex] * info.distance1;
                                    const rw::math::vpu::Vector3 rayPoint = GetPosition() + mpNavRig->GetRay(rayNum) * info.distance2;
                                    const rw::math::vpu::VecFloat separation = rw::math::vpu::Magnitude(linePoint - rayPoint);
                                    Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                                    if (separation < rw::math::vpu::VecFloat(1.0f) && info.distance2 > 0.0f && info.distance2 < mpNavRig->GetDistance(rayNum)
                                        && info.distance1 > 0.0f && info.distance1 < vehicleValidator.lineMagnitudes[lineIndex])
                                    {
                                        mpNavRig->SetDistance(rayNum, info.distance2);
                                        if (kDebugNavRigVehicleTests)
                                        {
                                            debugOverlay.DrawLine3D(vehicleValidator.lineStarts[lineIndex], vehicleValidator.lineStarts[lineIndex] + vehicleValidator.lineHeadings[lineIndex] * vehicleValidator.lineMagnitudes[lineIndex], 1, xcore::tRGBA::kPurple, 15);
                                        }
                                    }
                                }
                            }
                        }
                        else
                        {
                            for (unsigned int lineIndex = 0; lineIndex < Vehicle::tVehicleNavRigValidator::eNumLines; ++lineIndex)
                            {
                                navRigValidator.AddNavRigTest(GetPosition(), mpNavRig->GetRay(rayNum), rw::math::vpu::VecFloat(mpNavRig->GetDistance(rayNum)),
                                                              vehicleValidator.lineStarts[lineIndex], vehicleValidator.lineHeadings[lineIndex], vehicleValidator.lineMagnitudes[lineIndex],
                                                              mpNavRig, rayNum);
                            }
                        }
                    }
                }
            }
        }
    }
}

/**
  \brief Shortens the nav rig's rays where they run into nearby pedestrians and skaters. Each one's
         bearing, look-ahead heading and speed are gathered first; then rays bracketing its bearing are
         clamped to its distance (angle tests), rays hitting a sphere around it are shortened (sphere
         tests) and rays crossing its look-ahead trajectory are shortened (heading tests, batched or
         immediate).
*/
// 0x82B30390
void Pedestrian::ValidateNavRigAgainstEntities()
{
    if (mbIsNavigating)
    {
        const unsigned int maxNearEntities = 8;

        Pathogen::NavRigValidator &navRigValidator = TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetNavRigValidator();
        unsigned int numEntitiesFound = 0;
        const float maxRange = mpNavRig->GetMaxRange();
        ILivingEntity *pEntityList[maxNearEntities];
        float distance[maxNearEntities * 2];
        TheSimulation::Get().GetLivingWorldManager().GetPedestriansWithinRange(GetPositionXZ(), maxRange, maxNearEntities, pEntityList, distance, numEntitiesFound);

        // Per entity (pedestrians first, then skaters): bearing in degrees from the pedestrian's heading
        // (signed by side), position, look-ahead speed and heading.
        rw::math::vpu::VecFloat angle[maxNearEntities * 2];
        rw::math::vpu::Vector3 pedNow[maxNearEntities * 2];
        rw::math::vpu::VecFloat pedTrajMag[maxNearEntities * 2];
        rw::math::vpu::Vector3 pedHeading[maxNearEntities * 2];
        rw::math::vpu::Vector3 cross[maxNearEntities * 2];

        const rw::math::vpu::Vector3 forward = Math::NormalizeXZ(GetTransform().zAxis);

        unsigned int numOthers = 0;
        for (unsigned int entityIndex = 0; entityIndex < numEntitiesFound; ++entityIndex)
        {
            ILivingEntity *entity = pEntityList[entityIndex];
            if (entity == this)
            {
                // Shipped bug, kept: the slot written is the found index, not the compacted one, and
                // distance[] is never compacted, so after the pedestrian itself the distance no
                // longer line up with the other arrays.
                angle[entityIndex] = 1000.0f;
            }
            else
            {
                rw::math::vpu::Vector3 lookahead = entity->GetVelocity() * kPedestrianLookaheadTime;
                lookahead.SetY(0.0f);
                const rw::math::vpu::Vector3 toEntity = Math::NormalizeXZ(entity->GetPosition() - GetPosition());
                pedNow[numOthers] = entity->GetPosition();
                cross[numOthers] = rw::math::vpu::Cross(toEntity, forward);
                pedTrajMag[numOthers] = rw::math::vpu::NormalizeReturnMagnitude(lookahead, pedHeading[numOthers]);
                const rw::math::vpu::VecFloat ang = rw::math::vpu::ACos(rw::math::vpu::Clamp(rw::math::vpu::Dot(toEntity, forward), rw::math::vpu::VecFloat(-1.0f), rw::math::vpu::VecFloat(1.0f))) * rw::math::fpu::RADIANS_TO_DEGREES;
                angle[numOthers] = Math::Fsel(cross[numOthers].GetY(), ang * -1.0f, ang);
                ++numOthers;
            }
        }
        numEntitiesFound = numOthers;

        const SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
#line 897
        XCORE_ASSERT(maxNearEntities >= skaterManager.GetCount());
        if (!mpAIStateStorage->mbChasingSkater)
        {
            for (unsigned int entityIndex = numEntitiesFound; entityIndex < skaterManager.GetCount() + numEntitiesFound; ++entityIndex)
            {
                const Actor *skater = skaterManager.GetActor(entityIndex - numEntitiesFound);
                rw::math::vpu::Vector3 lookahead = skater->GetVelocity() * kPedestrianLookaheadTime;
                lookahead.SetY(0.0f);
                const rw::math::vpu::Vector3 toSkater = Math::NormalizeXZ(skater->GetPosition() - GetPosition());
                distance[entityIndex] = rw::math::vpu::Magnitude(skater->GetPosition() - GetPosition());
                pedNow[entityIndex] = skater->GetPosition();
                cross[entityIndex] = rw::math::vpu::Cross(toSkater, forward);
                pedTrajMag[entityIndex] = rw::math::vpu::NormalizeReturnMagnitude(lookahead, pedHeading[entityIndex]);
                const rw::math::vpu::VecFloat ang = rw::math::vpu::ACos(rw::math::vpu::Clamp(rw::math::vpu::Dot(toSkater, forward), rw::math::vpu::VecFloat(-1.0f), rw::math::vpu::VecFloat(1.0f))) * rw::math::fpu::RADIANS_TO_DEGREES;
                angle[entityIndex] = Math::Fsel(cross[entityIndex].GetY(), ang * -1.0f, ang);
            }
        }

        if (kDoPedestrianAngleTests)
        {
            // Rays 0-3 fan out to one side and 0, 4-6 to the other: an entity whose bearing lies between
            // two neighbouring rays clamps both to its distance.
            unsigned int numLeftRays = 4;
            for (unsigned int entityIndex = 0; entityIndex < skaterManager.GetCount() + numEntitiesFound; ++entityIndex)
            {
                if (distance[entityIndex] <= maxRange && rw::math::vpu::IsValid(angle[entityIndex]))
                {
                    unsigned int prevRay = 0;
                    for (unsigned int rayNum = 1; rayNum < numLeftRays; ++rayNum)
                    {
                        if (Pathogen::NavRig::GetTransformAngle(prevRay) > angle[entityIndex] && angle[entityIndex] > Pathogen::NavRig::GetTransformAngle(rayNum))
                        {
                            const float prevDistance = mpNavRig->GetDistance(prevRay);
                            const float rayDistance = mpNavRig->GetDistance(rayNum);
                            mpNavRig->SetDistance(prevRay, rw::math::Min(prevDistance, distance[entityIndex]));
                            mpNavRig->SetDistance(rayNum, rw::math::Min(rayDistance, distance[entityIndex]));
                        }
                        prevRay = rayNum;
                    }

                    prevRay = 0;
                    for (unsigned int rayNum = numLeftRays; rayNum < Pathogen::NavRig::eNumTransforms; ++rayNum)
                    {
                        if (angle[entityIndex] > Pathogen::NavRig::GetTransformAngle(prevRay) && Pathogen::NavRig::GetTransformAngle(rayNum) > angle[entityIndex])
                        {
                            const float prevDistance = mpNavRig->GetDistance(prevRay);
                            const float rayDistance = mpNavRig->GetDistance(rayNum);
                            mpNavRig->SetDistance(prevRay, rw::math::Min(prevDistance, distance[entityIndex]));
                            mpNavRig->SetDistance(rayNum, rw::math::Min(rayDistance, distance[entityIndex]));
                        }
                        prevRay = rayNum;
                    }

                    if (kDebugNavRigPedestrianTests)
                    {
                        // The debug draw brackets the bearing between ray 0 and each ray, not between
                        // neighbouring rays as the tests above do.
                        prevRay = 0;
                        for (unsigned int rayNum = 1; rayNum < numLeftRays; ++rayNum)
                        {
                            if (Pathogen::NavRig::GetTransformAngle(prevRay) > angle[entityIndex] && angle[entityIndex] > Pathogen::NavRig::GetTransformAngle(rayNum))
                            {
                                Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                                if (mpNavRig->GetDistance(prevRay) > distance[entityIndex])
                                {
                                    const rw::math::vpu::Vector3 pos = GetPosition() + mpNavRig->GetRay(prevRay) * distance[entityIndex];
                                    debugOverlay.DrawLine3D(pos - rw::math::vpu::Vector3(0.0f, 10.0f, 0.0f), pos + rw::math::vpu::Vector3(0.0f, 10.0f, 0.0f), 1, xcore::tRGBA::kOrange, 15);
                                }
                                if (mpNavRig->GetDistance(rayNum) > distance[entityIndex])
                                {
                                    const rw::math::vpu::Vector3 pos = GetPosition() + mpNavRig->GetRay(rayNum) * distance[entityIndex];
                                    debugOverlay.DrawLine3D(pos - rw::math::vpu::Vector3(0.0f, 10.0f, 0.0f), pos + rw::math::vpu::Vector3(0.0f, 10.0f, 0.0f), 1, xcore::tRGBA::kOrange, 15);
                                }
                            }
                        }

                        for (unsigned int rayNum = numLeftRays; rayNum < Pathogen::NavRig::eNumTransforms; ++rayNum)
                        {
                            if (angle[entityIndex] > Pathogen::NavRig::GetTransformAngle(prevRay) && Pathogen::NavRig::GetTransformAngle(rayNum) > angle[entityIndex])
                            {
                                Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                                if (mpNavRig->GetDistance(prevRay) > distance[entityIndex])
                                {
                                    const rw::math::vpu::Vector3 pos = GetPosition() + mpNavRig->GetRay(prevRay) * distance[entityIndex];
                                    debugOverlay.DrawLine3D(pos - rw::math::vpu::Vector3(0.0f, 10.0f, 0.0f), pos + rw::math::vpu::Vector3(0.0f, 10.0f, 0.0f), 1, xcore::tRGBA::kYellow, 15);
                                }
                                if (mpNavRig->GetDistance(rayNum) > distance[entityIndex])
                                {
                                    const rw::math::vpu::Vector3 pos = GetPosition() + mpNavRig->GetRay(rayNum) * distance[entityIndex];
                                    debugOverlay.DrawLine3D(pos - rw::math::vpu::Vector3(0.0f, 10.0f, 0.0f), pos + rw::math::vpu::Vector3(0.0f, 10.0f, 0.0f), 1, xcore::tRGBA::kYellow, 15);
                                }
                            }
                        }
                    }
                }
            }
        }

        if (kDoPedestrianSphereTests)
        {
            const float radius = kInterPedestrianRadius;
            for (unsigned int entityIndex = 0; entityIndex < skaterManager.GetCount() + numEntitiesFound; ++entityIndex)
            {
                if (distance[entityIndex] <= maxRange)
                {
                    for (unsigned int rayNum = 0; rayNum < Pathogen::NavRig::eNumTransforms; ++rayNum)
                    {
                        // The sphere is tested at the pedestrian's height.
                        rw::math::vpu::Vector3 spherePos = pedNow[entityIndex];
                        spherePos.SetY(GetPosition().GetY());

                        rw::math::vpu::VecFloat output_intersectDistance(1000.0f);
                        bool intersects = geotest::LineSphereIntersection(GetPosition(), mpNavRig->GetRay(rayNum), spherePos, rw::math::vpu::VecFloat(radius), output_intersectDistance);
                        if (!intersects)
                        {
                            // Shipped as is: a ray that misses the sphere also misses the half-size one.
                            intersects = geotest::LineSphereIntersection(GetPosition(), mpNavRig->GetRay(rayNum), spherePos, rw::math::vpu::VecFloat(radius * 0.5f), output_intersectDistance);
                        }
                        const bool hit = intersects && output_intersectDistance < mpNavRig->GetDistance(rayNum);
                        if (hit)
                        {
                            mpNavRig->SetDistance(rayNum, output_intersectDistance);
                        }

                        if (kDebugPedestrianLineSphereTests)
                        {
                            const xcore::tRGBA fillColour = xcore::tRGBA::kTransparent;
                            xcore::tRGBA circleColour = xcore::tRGBA::kRed;
                            if (!hit)
                            {
                                circleColour = xcore::tRGBA::kBlue;
                            }
                            Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                            debugOverlay.DrawCircle(spherePos + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), radius, 5, circleColour, fillColour, 12);
                            const rw::math::vpu::Vector3 hitPos = GetPosition() + mpNavRig->GetRay(rayNum) * output_intersectDistance;
                            if (hit)
                            {
                                debugOverlay.DrawLine3D(hitPos - rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), hitPos + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), 1, xcore::tRGBA::kYellow, 12);
                            }
                        }
                    }
                }
            }
        }

        if (kDoPedestrianHeadingTests)
        {
            for (unsigned int entityIndex = 0; entityIndex < skaterManager.GetCount() + numEntitiesFound; ++entityIndex)
            {
                if (distance[entityIndex] <= maxRange)
                {
                    for (unsigned int rayNum = 0; rayNum < Pathogen::NavRig::eNumTransforms; ++rayNum)
                    {
                        if (!kBatchNavRigLineTests)
                        {
                            Physics::LineIntersectInfo info;
                            Physics::CustomCollision::Line_Line_Test(pedNow[entityIndex], pedHeading[entityIndex], GetPosition(), mpNavRig->GetRay(rayNum), info);
                            if (info.info != Physics::LineIntersectInfo::eIntersectInfo_Parallel)
                            {
                                const rw::math::vpu::Vector3 point1 = pedNow[entityIndex] + pedHeading[entityIndex] * info.distance1;
                                const rw::math::vpu::Vector3 point2 = GetPosition() + mpNavRig->GetRay(rayNum) * info.distance2;
                                const rw::math::vpu::VecFloat separation = rw::math::vpu::Magnitude(point1 - point2);
                                Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                                if (separation < rw::math::vpu::VecFloat(1.0f) && info.distance2 > 0.0f && info.distance2 < mpNavRig->GetDistance(rayNum)
                                    && info.distance1 > 0.0f && info.distance1 < pedTrajMag[entityIndex])
                                {
                                    mpNavRig->SetDistance(rayNum, info.distance2);
                                    if (kShowNavRigPedTrajTest)
                                    {
                                        debugOverlay.DrawLine3D(pedNow[entityIndex], point1, 1, xcore::tRGBA::kPurple, 15);
                                        debugOverlay.DrawLine3D(point2, point2 + rw::math::vpu::Vector3(0.0f, 6.0f, 0.0f), 1, xcore::tRGBA::kBlue, 15);
                                    }
                                }
                            }
                        }
                        else
                        {
                            navRigValidator.AddNavRigTest(GetPosition(), mpNavRig->GetRay(rayNum), rw::math::vpu::VecFloat(mpNavRig->GetDistance(rayNum)),
                                                          pedNow[entityIndex], pedHeading[entityIndex], pedTrajMag[entityIndex], mpNavRig, rayNum);
                        }
                    }
                }
            }
        }
    }
}

/**
  \brief Adds the nav rig's physics line tests to the batch: one fat line per ray from just behind the
         lifted position out to the ray's physics distance. A rig that reuses its cached physics results
         instead clamps each ray's distance to its cached physics distance (1000 when that reached the
         starting distance).
  \param batchEntry             The batch.
  \param batchIdx               The next free entry; advanced past the added tests.
  \param eMaxLineTestBatchSize  The batch size.
*/
// 0x82B29300
void Pedestrian::AddTestsToBatch(LivingWorld::tLineTestBatchEntry *batchEntry, unsigned int &batchIdx, unsigned int eMaxLineTestBatchSize)
{
    if (mbIsNavigating && !mpNavRig->ShouldReusePhysicsCache())
    {
        const float clearance = kNavRigPhysicsLineYClearance;
        const float fatness = kNavRigPhysicsLineFatness;
        const rw::math::vpu::Vector3 lineOrigin = GetPosition() + rw::math::vpu::Vector3(0.0f, clearance + fatness, 0.0f);

        for (int cx = 0; cx < Pathogen::NavRig::eNumTransforms; ++cx)
        {
            const rw::math::vpu::Vector3 ray = mpNavRig->GetRay(cx);
            const rw::math::vpu::VecFloat physicsDistance(mpNavRig->GetPhysicsDistance(cx));
#line 1158
            XCORE_ASSERT(batchIdx<eMaxLineTestBatchSize);
            batchEntry[batchIdx].start = lineOrigin + ray * -fatness;
            batchEntry[batchIdx].end = lineOrigin + ray * physicsDistance;
            batchEntry[batchIdx].distance = physicsDistance;
            batchEntry[batchIdx].fatness = fatness;
            batchEntry[batchIdx].mpNavRig = mpNavRig;
            batchEntry[batchIdx].mRayId = cx;
#line 1166
            XCORE_ASSERT(!Math::IsNaN( mpNavRig->GetDistance(cx) ));
            ++batchIdx;
        }
    }
    else if (mpNavRig->ShouldReusePhysicsCache())
    {
        for (unsigned int rayNum = 0; rayNum < Pathogen::NavRig::eNumTransforms; ++rayNum)
        {
            const float distance = mpNavRig->GetDistance(rayNum);
            const float physicsDistance = mpNavRig->GetPhysicsDistance(rayNum);
            const float cachedDistance = (physicsDistance + 0.01f >= mpNavRig->GetStartingPhysicsDistance()) ? 1000.0f : physicsDistance;
            mpNavRig->SetDistance(rayNum, rw::math::fpu::Min(distance, cachedDistance));
        }
    }
}

/**
  \brief Takes the first active nav modifier's recommendation (an intent packet, or a seek speed), then
         updates the intent generator.
*/
// 0x82B22F88
void Pedestrian::UpdateIntent()
{
    for (unsigned int i = 0; i < GetNumNavModifiers(); ++i)
    {
        if (GetNavModifier(i).IsActive())
        {
            if (GetNavModifier(i).HasIntentRecommendation())
            {
                LivingWorld::cIntentGenPacket &packet = GetNavModifier(i).GetSuggestedIntent();
#line 1197
                XCORE_ASSERT(packet.IsManagedPacket() == false);
                SuggestNextIntent(&packet);
                break;
            }
            if (GetNavModifier(i).HasSpeedRecommendation())
            {
                GetNavigation()->SetSeekSpeed(GetNavModifier(i).GetSuggestedSpeed());
                break;
            }
        }
    }

    mpIntent->Update(GetTargetTransform(), mpAnimData->PedAnimData, *this);
}

/**
  \brief Suggests an intent packet to the intent generator.
  \param packet  The packet.
*/
// 0x82B231E8
void Pedestrian::SuggestNextIntent(LivingWorld::cIntentGenPacket *packet)
{
    mpIntent->SuggestNextIntent(packet, mpAnimData->PedAnimData);
}

/**
  \brief Suggests the named intent as the pedestrian's next one.
  \param intentName  The intent's name.
*/
// 0x82B40420
void Pedestrian::SuggestNextIntent(const char *intentName)
{
    SuggestNextIntent(Util::FastString<30>(intentName));
}

/**
  \brief Suggests an intent by name to the intent generator.
  \param intentName  The intent.
*/
// 0x82B3D6B8
void Pedestrian::SuggestNextIntent(Util::FastString<30> intentName)
{
    mpIntent->SuggestNextIntent(intentName, mpAnimData->PedAnimData);
}

/**
  \brief Clears every intent and the animation frame offset.
*/
// 0x82B23200
void Pedestrian::ClearAllIntents()
{
    mpIntent->ClearAllIntents(false);
    mpAnimData->PedAnimData.GetMotionGraphInput().AnimFrameOffset = 0.0f;
}

/**
  \brief The intent generator's active packet stage.
  \return  The stage.
*/
// 0x82B23258
const LivingWorld::cIntentGenPacketStage &Pedestrian::GetActiveGenPacket() const
{
    return mpIntent->GetActiveGenPacket();
}

/**
  \brief Whether an intent packet is complete: complete by itself, or active with its major intent
         reported complete by the AI graph.
  \param packet  The packet.
  \return        True if complete.
*/
// 0x82B23268
bool Pedestrian::IsPacketComplete(const LivingWorld::cIntentGenPacket &packet) const
{
    return packet.IsPacketComplete()
        || (packet.GetPacketState() == LivingWorld::cIntentGenPacket::ePacketState_Active
            && mpAnimData->PedAnimData.GetAIGraphInput().MajorIntentComplete == true);
}

/**
  \brief Starts a locomotion transition: clears its completion flag and locks the base locomotion intent.
*/
// 0x82B23300
void Pedestrian::StartLocomotionTransition()
{
    mpAnimData->PedAnimData.GetAIGraphInput().LocomotionTransitionComplete = false;
#line 1250
    XCORE_ASSERT(this->mpIntent != 0);
    mpIntent->LockBaseLocomotion();
}

/**
  \brief Marks the locomotion transition complete.
*/
// 0x82B29770
void Pedestrian::CompleteLocomotionTransition()
{
    cPedAnimData &animData = mpAnimData->PedAnimData;
    animData.GetAIGraphInput().LocomotionTransitionComplete = true;
    animData.GetMotionGraphInput().IntentCount = 1;
}

/**
  \brief Marks the locomotion turn complete and asks for the turn packet to be decremented.
*/
// 0x82B29790
void Pedestrian::CompleteLocomotionTurn()
{
    cPedAnimData &animData = mpAnimData->PedAnimData;
    animData.GetAIGraphInput().LocomotionTurnComplete = true;
    animData.GetAIGraphInput().DecrementTurnPacket = true;
    animData.GetMotionGraphInput().IntentCount = 1;
}

/**
  \brief Moves the target transform of an animating pedestrian: fits it to the ground (spatial adjust),
         turns it upright and towards the active intent's target, then applies the animation's trajectory
         and draws the debug display.
  \param dT  The update time.
*/
// 0x82B32538
void Pedestrian::UpdateTargetTransform(const float dT)
{
    if (LivingWorld::cLivingWorldAnimManager::ValidAnimatingPedestrian(this))
    {
        rw::math::vpu::Matrix44Affine updatedOrientation = GetTargetTransform();
#line 1287
        XCORE_ASSERT(this->GetLivingWorldCollision() != 0);
        const bool applyGroundOffset = LivingWorld::cLivingWorldSpatialAdjust::ApplyGroundCollisionOffset(*mpLivingWorldCollision, mPedCollisionInfo);
        mpSpatialAdjust->Update(dT, updatedOrientation, *mpLivingWorldCollision, applyGroundOffset, mpNavRig, mbIsSlideable);
        LivingWorldOrientationOps::ReorientToGlobalUp(updatedOrientation, mpSpatialAdjust->GetUpVector());

        const LivingWorld::cIntentGenPacketStage &activePacket = mpIntent->GetActiveGenPacket();
        if (activePacket.GetRotateToTarget())
        {
            if (kShowTrajectoryPosition)
            {
                Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                const rw::math::vpu::Vector3 position = updatedOrientation.wAxis;
                debugOverlay.DrawLine3D(position, position + activePacket.GetTargetDirection(), 1, xcore::tRGBA::kYellow, 1);
                debugOverlay.DrawLine3D(position, position + updatedOrientation.zAxis, 1, xcore::tRGBA::kOrange, 1);
            }
            LivingWorldOrientationOps::RotateToTarget(activePacket.GetTargetDirection(), rw::math::vpu::VecFloat(activePacket.GetMaxRotateAngle()), rw::math::vpu::VecFloat(kMinRotateToTargetAngle), updatedOrientation);
        }

        // The animation's trajectory (root) matrix moves the transform on.
        const rw::math::vpu::Matrix44Affine traj = mpAnimData->SimLODPoseBuffer[0];
#line 1319
        XCORE_ASSERT(! Math::IsAnyNaN(traj));
        updatedOrientation = traj * updatedOrientation;
        SetTargetTransform(updatedOrientation);
        mpAnimData->UpdateSimLODGlobal(updatedOrientation);

        if (kShowPedestrianUpVector)
        {
            Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
            debugOverlay.DrawArrow(updatedOrientation.wAxis, updatedOrientation.wAxis + mpSpatialAdjust->GetUpVector(), xcore::tRGBA::kRed, xcore::tRGBA::kRed, 1);
        }

        if (kShowGroundPosNormal)
        {
            Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
            const rw::math::vpu::Vector3 groundPos = mpSpatialAdjust->GetGroundPos();
            debugOverlay.DrawArrow(groundPos, groundPos + mpSpatialAdjust->GetGroundNormal(), xcore::tRGBA::kGreen, xcore::tRGBA::kTransparent, 1);
            debugOverlay.DrawSphere(groundPos, 0.03f, xcore::tRGBA::kRed, xcore::tRGBA::kRed, 1);
        }

        if (kShowTrajectoryPosition)
        {
            Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
            const rw::math::vpu::Vector3 position = updatedOrientation.wAxis;
            debugOverlay.DrawAxes(updatedOrientation, 1.0f, 1);
            debugOverlay.DrawSphere(position, 0.03f, xcore::tRGBA::kRed, xcore::tRGBA::kRed, 1);
        }

        if (kShowPacketNavTarget)
        {
            Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
            const rw::math::vpu::Vector3 position = updatedOrientation.wAxis;
            debugOverlay.DrawArrow(position, position + activePacket.GetTargetDirection(), xcore::tRGBA::kGreen, xcore::tRGBA::kGreen, 1);
        }

        if (kShowHeadTrackingTarget)
        {
            Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
            debugOverlay.DrawLine3D(mpAnimData->SimLODBoneGlobal[LivingWorld::tAnimData::eAnimBoneLookup_Head].wAxis, mpHeadTracking->GetHeadTrackingTarget(), 1, xcore::tRGBA::kOrange, 1);
        }
    }
}

/**
  \brief Lets the nav modifiers steer around what is near: resets all three, then gives the pedestrian
         modifier the pathing master (breaking up the master/slave chain once the master is no longer in
         the way) or the nearest pedestrian in range, the skater modifier the local skater (then the other
         skaters) and the vehicle modifier the nearest vehicle in range.
*/
// 0x82B3B978
void Pedestrian::EvaluateNavModifiers()
{
    enum { kMaxNearEntities = 7 };

    for (unsigned int modifierIndex = 0; modifierIndex < eMaxNavModifiers; ++modifierIndex)
    {
        mNavModifier[modifierIndex]->Reset();
    }

    unsigned int numEntitiesFound = 0;
    ILivingEntity *pEntityList[kMaxNearEntities];
    float distance[kMaxNearEntities];

    LivingWorld::GeneralNavModifier &pedestrianModifier = mPedestrianNavModifier;
    pedestrianModifier.SetParamData(rw::math::vpu::VecFloat(kRORSpring_PredictTime), rw::math::vpu::VecFloat(kRORSpring_MinDistance),
                                    rw::math::vpu::VecFloat(kRORSpring_StopDistance), rw::math::vpu::VecFloat(kRORSpring_DodgeDistance));
    if (mpAIStateStorage->mIsSlave_MastersId != -1)
    {
        Pedestrian *master = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(mpAIStateStorage->mIsSlave_MastersId);
        if (master != NULL)
        {
            pedestrianModifier.RecommendTarget(master, mpNavRig);
            if (!pedestrianModifier.IsActive())
            {
                // The master is out of the way: break up the pathing chain.
                if (mpAIStateStorage->mIsSlave_MastersId != -1)
                {
                    Pedestrian *chainMaster = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(mpAIStateStorage->mIsSlave_MastersId);
                    if (chainMaster != NULL)
                    {
                        chainMaster->ClearPathingMasterSlaveChain();
                        mpAIStateStorage->mIsSlave_MastersId = -1;
                    }
                }
            }
        }
    }

    if (!pedestrianModifier.IsActive())
    {
        TheSimulation::Get().GetLivingWorldManager().GetPedestriansWithinRange(GetPositionXZ(), kRORSpring_KDRange, kMaxNearEntities, pEntityList, distance, numEntitiesFound);
        for (unsigned int entityIndex = 0; entityIndex < numEntitiesFound; ++entityIndex)
        {
            if (pEntityList[entityIndex] != this)
            {
                pedestrianModifier.RecommendTarget(pEntityList[entityIndex], mpNavRig);
                if (pedestrianModifier.IsActive())
                {
                    break;
                }
            }
        }
    }

    if (kDebugRorSpring_ShowKDResults)
    {
        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        for (unsigned int entityIndex = 0; entityIndex < numEntitiesFound; ++entityIndex)
        {
            ILivingEntity *entity = pEntityList[entityIndex];
            if (entity != this)
            {
                debugOverlay.DrawLine3D(GetPosition() + rw::math::vpu::Vector3(0.0f, 0.5f, 0.0f), entity->GetPosition() + rw::math::vpu::Vector3(0.0f, 0.5f, 0.0f), 1, xcore::tRGBA::kBlue, 12);
            }
        }
    }

    const SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const Actor *localSkater = skaterManager.GetLocal();
    LivingWorld::SkaterAvoidanceNavModifier &skaterModifier = mSkaterAvoidanceNavModifier;
    skaterModifier.SetParamData(rw::math::vpu::VecFloat(kDebugSkaterAvoidanceNavModifier_PredictTime), rw::math::vpu::VecFloat(kRORSpring_MinDistance),
                                rw::math::vpu::VecFloat(kRORSpring_StopDistance), rw::math::vpu::VecFloat(kDebugSkaterAvoidanceNavModifier_DodgeDistance));
    if (localSkater != NULL)
    {
        skaterModifier.RecommendTarget(localSkater, mpNavRig);
        if (kDebugSkaterAvoidanceNavModifier_AvoidNPCSkaters && !skaterModifier.IsActive())
        {
            for (unsigned int skaterIndex = 0; skaterIndex < skaterManager.GetCount(); ++skaterIndex)
            {
                const Actor *skater = skaterManager.GetActor(skaterIndex);
                if (skater != NULL)
                {
                    if (skater->GetPlayerID() != localSkater->GetPlayerID())
                    {
                        skaterModifier.RecommendTarget(skater, mpNavRig);
                        if (skaterModifier.IsActive())
                        {
                            break;
                        }
                    }
                }
            }
        }
    }

    numEntitiesFound = 0;
    TheSimulation::Get().GetLivingWorldManager().GetVehiclesWithinRange(GetPositionXZ(), kRORSpring_KDRange, kMaxNearEntities, pEntityList, distance, numEntitiesFound);
    LivingWorld::VehicleAvoidanceNavModifier &vehicleModifier = mVehicleAvoidanceNavModifier;
    for (unsigned int entityIndex = 0; entityIndex < numEntitiesFound; ++entityIndex)
    {
        vehicleModifier.RecommendTarget(pEntityList[entityIndex], mpNavRig);
        if (vehicleModifier.IsActive())
        {
            break;
        }
    }
}

/**
  \brief Runs the base update before the state graph, then advances the AI state timers.
  \param dT  The frame time.
*/
// 0x82B32D30
void Pedestrian::PreStateGraphUpdate(const float dT)
{
    ILivingEntity::PreStateGraphUpdate(dT);
    mpAIStateStorage->UpdateTimers(dT);
}

/**
  \brief Forgets a nearby collider no behaviour responds to, clears the perception's audible and spectate
         events, then runs the base update.
*/
// 0x82B53AF8
void Pedestrian::PostStateGraphUpdate()
{
    LivingWorld::tPedestrianStateStorage *storage = mpAIStateStorage;
    if (!storage->mbRespondingToCollisionNearby)
    {
        storage->mColliderNearby = -1;
    }
    GetPerception()->ClearLastAudible();
    GetPerception()->ClearLastSpectateEvent();
    ILivingEntity::PostStateGraphUpdate();
}

/**
  \brief Nothing to do before the navigation update.
*/
// 0x82B23378
void Pedestrian::PreNavigationUpdate()
{
}

/**
  \brief Nothing to do after the navigation update.
*/
// 0x82B23380
void Pedestrian::PostNavigationUpdate()
{
}

/**
  \brief Forgets a nav mesh tile that is being released: clears the nav rig's current and previous cells
         on that tile, then lets the mesh navigation release it.
  \param pHandle  The tile.
*/
// 0x82B23388
void Pedestrian::ReleaseNavMeshTile(Pathogen::NavTileHandle *pHandle)
{
    Pathogen::tMeshCell &cell = mpNavRig->GetPathogenCell();
    if (cell.pMeshHandle == pHandle)
    {
        cell = Pathogen::tMeshCell();
    }
    Pathogen::tMeshCell &previousCell = mpNavRig->GetPreviousPathogenCell();
    if (previousCell.pMeshHandle == pHandle)
    {
        previousCell = Pathogen::tMeshCell();
    }
    mMeshNavigation.ReleaseNavMeshTile(pHandle);
}

/**
  \brief Moves the nav rig to a new nav mesh cell: scores the new and the previous cell (with the current
         target iterator's path cost threshold), keeps the old cell and position as the previous ones.
  \param cell  The cell the pedestrian stands on.
*/
// 0x82B32D88
void Pedestrian::SetPathogenCell(Pathogen::tMeshCell &cell)
{
    Pathogen::NavRig::tMeshInfo &meshInfo = mpNavRig->GetMeshInfo();
    if (!(cell == meshInfo.mPathogenCell))
    {
        float costThreshold = 0.0f;
        if (mMeshNavigation.GetCurrentTargetIterator() != NULL)
        {
            costThreshold = mMeshNavigation.GetCurrentTargetIterator()->GetPathCostThreshold();
        }

        meshInfo.mCellScore = TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetMeshStore().GetCellScore(cell, costThreshold);
        meshInfo.mPreviousCellScore = TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetMeshStore().GetCellScore(meshInfo.mPathogenCell, costThreshold);
        mpNavRig->SetPreviousPathogenCell(meshInfo.mPathogenCell);
        mpNavRig->SetPathogenCell(cell);
        meshInfo.mPreviousPathogenCellPosition = GetTransform().wAxis;
    }
    mpNavRig->SetPathogenCell(cell);
}

/**
  \brief Puts the pedestrian on the ground: the target position's height from its nav mesh cell's plane
         when inside it, then from a physics line test (a shorter one when the cell gave a height); the
         ground normal from the line test, else the cell's normal or straight up, never pointing down.
*/
// 0x82B297B0
void Pedestrian::Hack_ForcePositionToGroundPlane()
{
    const Pathogen::tMeshCell &cell = mpNavRig->GetPathogenCell();
    float lineOffsetLength = 30.0f;
    rw::math::vpu::Vector3 position = GetTargetTransform().wAxis;
    rw::math::vpu::Vector3 groundNormal = rw::math::vpu::GetVector3_YAxis();
    rw::math::vpu::Vector3 testPosition = position;

    if (cell.IsValid())
    {
        const rw::math::vpu::Vector3 edge1 = cell.GetPoint(1) - cell.GetPoint(0);
        const rw::math::vpu::Vector3 edge2 = cell.GetPoint(2) - cell.GetPoint(0);
        groundNormal = rw::math::vpu::Normalize(rw::math::vpu::Cross(edge1, edge2));

        bool bInsideCell;
        const rw::math::vpu::VecFloat baryCentricY = geotest::ComputeBarycentricY(bInsideCell, testPosition, cell.GetPoint(0), cell.GetPoint(1), cell.GetPoint(2));
        if (bInsideCell)
        {
            lineOffsetLength = 15.0f;
            testPosition.SetY(baryCentricY);
        }
    }

    bool bTestValid = false;
    const rw::math::vpu::Vector3 groundPosition = LivingWorld::Manager::ValidateYWithPhysicsLineTest(testPosition, lineOffsetLength, groundNormal, bTestValid, false);
    if (bTestValid)
    {
        position.SetY(groundPosition.GetY());
    }
    else
    {
        groundNormal = rw::math::vpu::GetVector3_YAxis();
    }

    if (groundNormal.GetY() < 0.0f)
    {
        groundNormal *= -1.0f;
    }

    mpSpatialAdjust->SetGroundNormal(groundNormal);
    mpSpatialAdjust->SetGroundPos(position);
}

/**
  \brief Classifies a contact. A contact of the world collision body adjusts the position (against a
         vehicle always, against the world when the contact is sideways and faces or moves into the
         pedestrian); a contact of the skater collision body with a skater or another pedestrian close
         enough is a full hit, or a light one on part 1 when the animation data asks for light hit
         reactions. Everything else is ignored.
  \param contactInfo  The contact.
  \return             The collision type.
*/
// 0x82B33008
Pedestrian::eCollisionType Pedestrian::DetermineOverallCollisionType(const Physics::ContactInfo &contactInfo)
{
    const Entity *pOpposingEntity = contactInfo.pBodyOther != NULL ? contactInfo.pBodyOther->GetOwnerEntity() : NULL;
    const Physics::Body *pBodyThis = contactInfo.pBodyThis;
    LivingWorld::cLivingWorldCollision *pCollision = mpLivingWorldCollision;

    if (pBodyThis == pCollision->GetWorldCollisionBodyHiLOD())
    {
        const rw::math::vpu::Vector3 up = GetTargetTransform().yAxis;
        const rw::math::vpu::Vector3 heading = GetTargetTransform().zAxis;
        pCollision->SetWorldCollisionBodyPartColliding(contactInfo.tag, true);

        const Vehicle *opposingVehicle = static_cast<const Vehicle *>(UCOM::QueryInterface<IVehicle>(pOpposingEntity));
        if (opposingVehicle != NULL)
        {
            return eCollisionType_AdjustPos_Vehicle;
        }

        // A contact from the side (normal away from the up axis) pushes the pedestrian back when it
        // is in front or the pedestrian moves into it.
        const rw::math::vpu::VecFloat headingDot = rw::math::vpu::Dot(heading, contactInfo.normal);
        const rw::math::vpu::Vector3 side = rw::math::vpu::Cross(up, contactInfo.normal);
        const rw::math::vpu::VecFloat velocityDot = rw::math::vpu::Dot(GetVelocity(), contactInfo.normal);
        if (rw::math::vpu::Magnitude(side) > 0.45f)
        {
            if (headingDot < 0.0f)
            {
                return eCollisionType_AdjustPos_World;
            }
            if (velocityDot < 0.0f)
            {
                return eCollisionType_AdjustPos_World;
            }
        }
        return eCollisionType_Ignore;
    }

    if (pBodyThis != pCollision->GetSkaterCollisionBody())
    {
        return eCollisionType_Ignore;
    }

    const Actor *opposingActor = static_cast<const Actor *>(UCOM::QueryInterface<IActor>(pOpposingEntity));
    const Pedestrian *opposingPedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(pOpposingEntity));
#line 1682
    XCORE_ASSERT(opposingActor != 0 || opposingPedestrian != 0);
    pCollision->SetSkaterCollisionBodyPartColliding(contactInfo.tag, true);

    // Contacts with what is further away than the ignorance radius are ignored.
    float ignoranceRadius = 10.0f;
    const rw::math::vpu::Vector3 position = GetTargetTransform().wAxis;
    rw::math::vpu::Vector3 opposingPosition = position;
    if (opposingPedestrian != NULL)
    {
        if (GetLOSimType() != LivingWorld::eLOSimType_NoFI)
        {
            return eCollisionType_Ignore;
        }
        opposingPosition = opposingPedestrian->GetTargetTransform().wAxis;
        ignoranceRadius = (opposingPedestrian->mpLivingWorldCollision->GetLivingWorldModel()->GetRadius() + pCollision->GetLivingWorldModel()->GetRadius()) * kPedCollisionsIgnoranceRadiusFactor;
    }
    else if (opposingActor != NULL)
    {
        pCollision->SetCollidingWithSkater(true);
        opposingPosition = opposingActor->GetPosition();
        ignoranceRadius = pCollision->GetLivingWorldModel()->GetRadius() * kSkaterCollisionsIgnoranceRadiusFactor;
    }

    if (Math::CompareDistance(position, opposingPosition, ignoranceRadius) > 0.0f)
    {
        return eCollisionType_Ignore;
    }

    // Only part 1 of the skater collision body can give a light hit.
    if (contactInfo.tag != 1)
    {
        return eCollisionType_Full;
    }
    return mpAnimData->PedAnimData.GetEntityAnimationData().UseLightHitReactions() ? eCollisionType_Light : eCollisionType_Full;
}

/**
  \brief Whether the pedestrian stands on the road network: a scored nav mesh cell and the base test.
  \return  True if on the road network.
*/
// 0x82B23430
bool Pedestrian::IsOnRoadNetwork() const
{
    return Pathogen::MeshStore::GetCellScore(GetPathogenCell(), 0.0f) > 0.0f && ILivingEntity::IsOnRoadNetwork();
}

/**
  \brief Starts the alternate pathing timer and remembers the heading that failed.
  \param currentHeading  The heading the path failed on.
*/
// 0x82B234C8
void Pedestrian::OnPathingFailure(const rw::math::vpu::Vector3 &currentHeading)
{
    mpAIStateStorage->SetTimer(LivingWorld::eTimerType_AlternatePathingTimer, 60.0f);
    mpAIStateStorage->mAlternatePathingHeading = currentHeading;
}

/**
  \brief Responds to a physics contact. Records in the AI state whether the pedestrian collided and
         with what. Then, by DetermineOverallCollisionType: a position adjustment moves the target
         transform onto the collision body; a light hit plays a light hit channel animation for the side
         it came from; a full hit fast enough for the attributes records how hard (knocked down or
         standing) and from which side the pedestrian was hit and makes the collision begin.
  \param contactInfo  The contact.
  \return             Always false.
*/
// 0x82B4F5A8
bool Pedestrian::OnEntityCollision(const Physics::ContactInfo &contactInfo)
{
    const eCollisionType collisionType = DetermineOverallCollisionType(contactInfo);

    if (!contactInfo.selfColliding)
    {
        mpAIStateStorage->mEntityCollisionData.mbHasCollided = false;
        mpAIStateStorage->mEntityCollisionData.mbColliderIsActor = false;
        mpAIStateStorage->mEntityCollisionData.mbColliderIsLocalPlayer = false;

        const Entity *pOpposingEntity = contactInfo.pBodyOther != NULL ? contactInfo.pBodyOther->GetOwnerEntity() : NULL;
        if (pOpposingEntity != NULL)
        {
            mpAIStateStorage->mEntityCollisionData.mbHasCollided = true;
            const IActor *opposingActor = UCOM::QueryInterface<IActor>(pOpposingEntity);
            if (opposingActor != NULL)
            {
                mpAIStateStorage->mEntityCollisionData.mbColliderIsActor = true;
                if (opposingActor->IsLocalPlayer())
                {
                    mpAIStateStorage->mEntityCollisionData.mbColliderIsLocalPlayer = true;
                }
            }
        }
    }

    switch (collisionType)
    {
    case eCollisionType_AdjustPos_World:
    case eCollisionType_AdjustPos_Vehicle:
    {
        // Follow the world collision body, less the animation's offset of the spine from the root,
        // keeping the height.
        rw::math::vpu::Matrix44Affine targetTransform = GetTargetTransform();
        const rw::math::vpu::Matrix44Affine currentPhysTransform = mpLivingWorldCollision->GetWorldCollisionBodyHiLOD()->GetAssembly()->Part(0).GetTransform();
        rw::math::vpu::Vector3 animOffset = rw::math::vpu::GetVector3_Zero();
        if (LivingWorld::cLivingWorldAnimManager::ValidAnimatingPedestrian(this))
        {
            animOffset = GetAnimData().SimLODBoneGlobal[LivingWorld::tAnimData::eAnimBoneLookup_Spine1].wAxis - targetTransform.wAxis;
        }
        rw::math::vpu::Vector3 position = currentPhysTransform.wAxis - animOffset;
        position.SetY(targetTransform.wAxis.GetY());
        targetTransform.wAxis = position;
        SetTargetTransform(targetTransform);
        break;
    }

    case eCollisionType_Light:
        if (mpAnimData->PedAnimData.CanPlayChannelAnim() && !mpLivingWorldCollision->IsColliding())
        {
            // Bearing of the contact in degrees: positive on the left, negative on the right.
            const rw::math::vpu::Vector3 heading = rw::math::vpu::Normalize(GetTransform().zAxis);
            rw::math::vpu::Vector3 normal = contactInfo.normal;
            normal.SetY(0.0f);
            const rw::math::vpu::Vector3 cross = rw::math::vpu::Cross(heading, normal);
            float collisionBearing = rw::math::vpu::ACos(rw::math::vpu::Clamp(rw::math::vpu::Dot(normal, heading), rw::math::vpu::VecFloat(-1.0f), rw::math::vpu::VecFloat(1.0f)));
            if (cross.GetY() > 0.0f)
            {
                collisionBearing *= -1.0f;
            }
            collisionBearing *= rw::math::fpu::RADIANS_TO_DEGREES;

            const bool withinFrontArc = fabsf(collisionBearing) < 65.0f;
            const char *channelName;
            if (collisionBearing > 0.0f)
            {
                channelName = withinFrontArc ? "LightHitLeftBackChannel" : "LightHitLeftChannel";
            }
            else
            {
                // Shipped as is: both right-hand cases play the back channel.
                channelName = withinFrontArc ? "LightHitRightBackChannel" : "LightHitRightBackChannel";
            }

            Util::FastString<36> remappedAnimName(channelName);
            RemapAnim(channelName, remappedAnimName);
            mpAnimData->PedAnimData.PlayChannelAnim(remappedAnimName, 0.2f, 0.2f, false);
            SetAudioState(Audio::ePedestrianAudioState_PedestrianColliding);
        }
        break;

    case eCollisionType_Full:
    {
        Attrib::Gen::livingworld_entities pedestrianattribs(GetEntityKey(), 0);
        LivingWorld::cLivingWorldCollision *pCollision = mpLivingWorldCollision;
#line 1859
        XCORE_ASSERT(pCollision != 0);
        LivingWorld::cLivingWorldCollisionBody *pSkaterCollisonBody = pCollision->GetSkaterCollisionBody();
#line 1863
        XCORE_ASSERT(pSkaterCollisonBody != 0);

        const unsigned int partIndex = kUseSecondaryBodyForKnockDownTriggers ? 1 : 0;
        const float linearVel = rw::math::vpu::Magnitude(pSkaterCollisonBody->GetAssembly()->Part(partIndex).GetBody()->GetVelocity());
        const float angularVel = rw::math::vpu::Magnitude(pSkaterCollisonBody->GetAssembly()->Part(partIndex).GetBody()->GetAngularVelocity());
        if (linearVel > pedestrianattribs.MaxLinearVelAfterCollision() || angularVel > pedestrianattribs.MaxAngularVelAfterCollision())
        {
            // Bearing of the contact in degrees: positive on the left, negative on the right.
            const rw::math::vpu::Vector3 heading = rw::math::vpu::Normalize(GetTransform().zAxis);
            rw::math::vpu::Vector3 normal = contactInfo.normal;
            normal.SetY(0.0f);
            const rw::math::vpu::Vector3 cross = rw::math::vpu::Cross(heading, normal);
            float collisionBearing = rw::math::vpu::ACos(rw::math::vpu::Clamp(rw::math::vpu::Dot(normal, heading), rw::math::vpu::VecFloat(-1.0f), rw::math::vpu::VecFloat(1.0f)));
            if (cross.GetY() > 0.0f)
            {
                collisionBearing *= -1.0f;
            }
            collisionBearing *= rw::math::fpu::RADIANS_TO_DEGREES;

            if (kShowLinearAngularForceMagnitude)
            {
                // Successive texts are stacked a little higher, up to 0.3 m.
                static float kOffset = 0.0f;
                kOffset += 0.05f;
                if (kOffset > 0.3f)
                {
                    kOffset = 0.0f;
                }
                const rw::math::vpu::Vector3 position = contactInfo.pos + rw::math::vpu::GetVector3_YAxis() * kOffset;
                Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                debugOverlay.DrawSphere(contactInfo.pos, 0.02f, xcore::tRGBA::kRed, xcore::tRGBA::kRed, 1);
                debugOverlay.DrawText3D(position, 40.0f, xcore::tRGBA::kRed, "Collision Bearing %0.3f, Linear Vel %0.3f, Angular Vel %0.3f", collisionBearing, linearVel, angularVel);
            }

            ePedCollisionDirection collisionDirection;
            if (collisionBearing < 35.0f && collisionBearing > -35.0f)
            {
                collisionDirection = ePedCollisionDirection_FromBack;
            }
            else if (collisionBearing <= -35.0f && collisionBearing >= -145.0f)
            {
                collisionDirection = ePedCollisionDirection_FromRight;
            }
            else if (collisionBearing >= 35.0f && collisionBearing <= 145.0f)
            {
                collisionDirection = ePedCollisionDirection_FromLeft;
            }
            else
            {
                collisionDirection = ePedCollisionDirection_FromFront;
            }

            // A hit fast enough knocks the pedestrian down when it uses knockdown reactions (and heavy
            // collisions are not disabled) and the other one, if a pedestrian, is not itself already
            // colliding knocked down.
            const Attrib::Gen::livingworld_entity_animation &animationData = mpAnimData->PedAnimData.GetEntityAnimationData();
            bool canBeKnockedDown = mpAnimData->PedAnimData.GetEntityAnimationData().UseKnockdownHitReactions() && !mpAIStateStorage->mbDisableHeavyCollision;
            const Entity *pOpposingEntity = contactInfo.pBodyOther != NULL ? contactInfo.pBodyOther->GetOwnerEntity() : NULL;
            const Pedestrian *opposingPedestrian = static_cast<const Pedestrian *>(UCOM::QueryInterface<IPedestrian>(pOpposingEntity));
            if (canBeKnockedDown && opposingPedestrian != NULL)
            {
                canBeKnockedDown = opposingPedestrian->mpLivingWorldCollision->IsColliding() == true && opposingPedestrian->mPedCollisionInfo.Force == ePedCollisionForce_Knockdown;
            }
            const ePedCollisionForce collisionForce = (!canBeKnockedDown || (linearVel <= animationData.WipeoutLinearCollisionThreshold() && angularVel <= animationData.WipeoutAngularCollisionThreshold()))
                ? ePedCollisionForce_Standing : ePedCollisionForce_Knockdown;

            if (!mpLivingWorldCollision->IsColliding() || collisionForce == ePedCollisionForce_Knockdown)
            {
                mPedCollisionInfo.Force = collisionForce;
                mPedCollisionInfo.CollisionDirection = collisionDirection;
            }
            mpLivingWorldCollision->SetRequiredToBeginColliding(true);
            if (mpLivingWorldCollision->GetNumRecoveryAttempts() > 5)
            {
                mpLivingWorldCollision->ForceToRecover(opposingPedestrian != NULL && !mpLivingWorldCollision->IsCollidingWithSkater());
            }
            mpAnimData->PedAnimData.StopChannels(0.2f);
        }
        break;
    }

    default:
        break;
    }

    return false;
}

/**
  \brief Tells the head tracking that an entity was culled.
  \param entity  The culled entity.
*/
// 0x82B23538
void Pedestrian::NotifyEntityCulled(ILivingEntity *entity)
{
    mpHeadTracking->NotifyEntityCulled(entity);
}

/**
  \brief The debug display drawn every frame: navigation type box and entity id, entity ids, nav
         modifier states, navigation, AI state timers and intent map, the nav rig, the targets and the
         position, each behind its console variable.
*/
// 0x82B335A0
void Pedestrian::FullFPSDebugDraw()
{
    if (kDebugNavigationType)
    {
        rw::math::vpu::Matrix44Affine mat;
        mat.SetIdentity();
        mat.wAxis = GetPosition() + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f);
        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        switch (mpNavigation->GetNavigationType())
        {
        case LivingWorld::INavigation::eNavigationType_None:
        case LivingWorld::INavigation::eNavigationType_Mesh:
            debugOverlay.DrawBox(mat, rw::math::vpu::Vector3(0.03f, 0.5f, 0.03f), xcore::tRGBA::kGreen, xcore::tRGBA::kTransparent, 12);
            break;
        case LivingWorld::INavigation::eNavigationType_Physics:
            debugOverlay.DrawBox(mat, rw::math::vpu::Vector3(0.03f, 0.5f, 0.03f), xcore::tRGBA::kRed, xcore::tRGBA::kRed, 12);
            break;
        default:
            break;
        }
        debugOverlay.DrawText3D(GetPosition() + rw::math::vpu::Vector3(0.0f, 3.0f, 0.0f), 100.0f, xcore::tRGBA::kGreen, "ID: %d", GetID().ID);
    }

    if (kDisplayPedestrianEntityIds)
    {
        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        debugOverlay.DrawText3D(GetPosition() + rw::math::vpu::Vector3(0.0f, 3.0f, 0.0f), 100.0f, IsOnRoadNetwork() ? xcore::tRGBA::kRed : xcore::tRGBA::kGreen, "ID: %d", GetID().ID);
    }

    if (kDebugNavModifiers)
    {
        for (unsigned int modifierIndex = 0; modifierIndex < GetNumNavModifiers(); ++modifierIndex)
        {
            Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
            const rw::math::vpu::Vector3 offset(0.0f, modifierIndex + 1.0f, 0.0f);
            if (GetNavModifier(modifierIndex).IsEnabled())
            {
                debugOverlay.DrawText3D(GetPosition() + offset, 1000.0f, xcore::tRGBA::kGreen, "NavModifer %d  ENABLED", modifierIndex);
            }
            else
            {
                debugOverlay.DrawText3D(GetPosition() + offset, 1000.0f, xcore::tRGBA::kRed, "NavModifer %d  DISABLED", modifierIndex);
            }
        }
    }

    if (kDebugNavigation)
    {
        mpNavigation->DebugDraw();
    }

    if (kDebugAITimers)
    {
        mpAIStateStorage->DebugDrawTimerStack(GetPosition());
    }

    if (kDebugIntentMap)
    {
        mpAIStateStorage->DebugDrawIntentMap(GetPosition());
    }

    if (kDebugNavRigs)
    {
        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        mpNavRig->DebugDraw(debugOverlay, GetPosition());
    }

    DebugDraw_PedTargets();

    if (kShowPositions)
    {
        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        debugOverlay.DrawText3D(GetPosition() + rw::math::vpu::Vector3(0.0f, 2.5f, 0.0f), 25.0f, xcore::tRGBA::kOrange, "Position:\t%f %f %f",
                                GetPosition().GetX().GetFloat(), GetPosition().GetY().GetFloat(), GetPosition().GetZ().GetFloat());
    }
}

/**
  \brief Draws the navigation targets 5 m above the pedestrian: its position, the simulation and LOD
         levels (red high, yellow low fidelity), the seek destination, the interim path target and the
         seek velocity.
*/
// 0x82B33EE8
void Pedestrian::DebugDraw_PedTargets()
{
    if (kShowPedTargets)
    {
        const rw::math::vpu::Matrix44Affine transform = GetTransform();
        rw::math::vpu::Vector3 pos = transform.wAxis;
        rw::math::vpu::Vector3 pathtarget = mpNavigation->GetInterimPathTarget();
        const xcore::tRGBA halfGreen(0.0f, 1.0f, 0.0f, 0.5f);

        const float height = pos.GetY() + 5.0f;
        pos.SetY(height);
        rw::math::vpu::Vector3 losPos = transform.wAxis;
        losPos.SetY(height - 0.5f);
        rw::math::vpu::Vector3 lodPos = transform.wAxis;
        lodPos.SetY(height - 1.0f);
        rw::math::vpu::Vector3 impulsePos = transform.wAxis;
        impulsePos.SetY(height + 1.0f);
        pathtarget.SetY(height + 1.0f);

        xcore::tRGBA losColour = xcore::tRGBA::kGreen;
        xcore::tRGBA lodColour = xcore::tRGBA::kGreen;
        switch (GetLOSimType())
        {
        case LivingWorld::eLOSimType_HiFI:
            losColour = xcore::tRGBA::kRed;
            break;
        case LivingWorld::eLOSimType_LoFI:
            losColour = xcore::tRGBA::kYellow;
            break;
        case LivingWorld::eLOSimType_NoFI:
            break;
        }
        switch (GetLODType())
        {
        case LivingWorld::eLODType_HiFI:
            lodColour = xcore::tRGBA::kRed;
            break;
        case LivingWorld::eLODType_LoFI:
            lodColour = xcore::tRGBA::kYellow;
            break;
        default:
            break;
        }

        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        debugOverlay.DrawCircle(pos, 0.2f, 5, halfGreen, halfGreen, 1);
        debugOverlay.DrawCircle(losPos, 0.2f, 5, losColour, losColour, 1);
        debugOverlay.DrawCircle(lodPos, 0.2f, 5, lodColour, lodColour, 1);

        rw::math::vpu::Vector3 seekDestination = mpNavigation->GetSeekDestination();
        seekDestination.SetY(height);
        debugOverlay.DrawLine3D(pos, seekDestination, 1, halfGreen, 1);
        debugOverlay.DrawLine3D(pos, transform.wAxis, 1, halfGreen, 1);
        debugOverlay.DrawCircle(seekDestination, 0.075f, 6, halfGreen, halfGreen, 1);

        const rw::math::vpu::Vector3 seekVelocity = mpNavigation->GetSeekDirection() * mpNavigation->GetSeekSpeed();
        debugOverlay.DrawCircle(pathtarget, 0.075f, 6, xcore::tRGBA::kOrange, xcore::tRGBA::kOrange, 1);
        debugOverlay.DrawLine3D(pos, pathtarget, 1, xcore::tRGBA::kOrange, 1);
        debugOverlay.DrawLine3D(pos, impulsePos, 1, xcore::tRGBA::kYellow, 1);
        debugOverlay.DrawLine3D(impulsePos, impulsePos + seekVelocity, 1, xcore::tRGBA::kYellow, 1);
    }
}

/**
  \brief Forgets the current waypoint when its waypoint group is deregistered.
  \param waypointGuid  The deregistered group.
*/
// 0x82B23548
void Pedestrian::NotifyOfWaypointDeRegister(__int64 waypointGuid)
{
    if (mWaypointRef.mWaypointGroupGUID == waypointGuid)
    {
        ClearCurrentWaypoint();
    }
}

/**
  \brief The waypoint the pedestrian is assigned to.
  \return  The waypoint, or NULL when its group or id is gone.
*/
// 0x82B34528
Waypoint *Pedestrian::GetCurrentWaypoint() const
{
    WaypointGroup *waypointGroup = TheSimulation::Get().GetLivingWorldManager().GetWaypointByGUID(mWaypointRef.mWaypointGroupGUID);
    if (waypointGroup != NULL)
    {
        Waypoint *waypoint = waypointGroup->GetWaypoint(mWaypointRef.mWaypointId);
        if (waypoint != NULL)
        {
            return waypoint;
        }
    }
    return NULL;
}

/**
  \brief Assigns the pedestrian to a waypoint, unlocking the previous one.
  \param waypoint  The new waypoint.
*/
// 0x82B34600
void Pedestrian::SetCurrentWaypoint(Waypoint &waypoint)
{
    WaypointGroup *waypointGroup = TheSimulation::Get().GetLivingWorldManager().GetWaypointByGUID(mWaypointRef.mWaypointGroupGUID);
    if (waypointGroup != NULL)
    {
        Waypoint *previousWaypoint = waypointGroup->GetWaypoint(mWaypointRef.mWaypointId);
        if (previousWaypoint != NULL)
        {
            previousWaypoint->UnLockWaypoint(this);
        }
    }
    mWaypointRef.mWaypointGroupGUID = waypoint.GetWaypointGroup()->GetGUID();
    mWaypointRef.mWaypointId = waypoint.GetWaypointId();
}

/**
  \brief Records a nearby collision in the AI state.
  \param collidedEntity  The entity that collided nearby.
  \param force           The collision's force class.
*/
// 0x82B23570
void Pedestrian::MSG_collisionnearby(ILivingEntity *collidedEntity, ePedCollisionForce force)
{
    mpAIStateStorage->mColliderNearby = collidedEntity->GetID();
    mpAIStateStorage->mCollisionNearbyForce = force;
}

/**
  \brief Rebuilds the motion graph's intents from this frame's intent set (each at weight 1).
  \param dT  The frame time (unused).
*/
// 0x82B53BC0
void Pedestrian::UpdateAnimationData(float dT)
{
    Intents &intents = mpAnimData->PedMotionGraph.GetMotionGraphIntents();
    intents.clear();

    const tPedMotionGraphInput &input = mpAnimData->PedAnimData.GetMotionGraphInput();
    for (unsigned int i = 0; i < input.IntentCount; ++i)
    {
        intents[input.IntentSet[i]] = 1.0f;
    }
}

/**
  \brief Sets the motion graph's animation frame offset.
  \param frameOffset  The offset.
*/
// 0x82B23590
void Pedestrian::SetAnimFrameOffset(float frameOffset)
{
    mpAnimData->PedAnimData.GetMotionGraphInput().AnimFrameOffset = frameOffset;
}

/**
  \brief An attribute of the pedestrian's entity animation collection (the override one when set).
  \param key  The attribute key.
  \return     The attribute.
*/
// 0x82B235A0
Attrib::Attribute Pedestrian::GetAnimInfoAttribute(unsigned __int64 key) const
{
    return mpAnimData->PedAnimData.GetEntityAnimationData().Get(key);
}

/**
  \brief An animation info value; the registered frame offset and the registered transition's blend time
         come from the motion graph input instead of the attributes.
  \param key  The info's attribute key.
  \return     The value.
*/
// 0x82B346F8
float Pedestrian::GetAnimInfoWithSpecialTags(unsigned __int64 key) const
{
    static const unsigned __int64 kRegisteredFrameOffsetTitle = Attrib::StringToKey("RegisteredFrameOffset");
    static const unsigned __int64 kRegisteredTransitionInfoTransitionBlendTimeTitle = Attrib::StringToKey("RegisteredTransitionInfo_TransitionBlendTime");

    const tPedMotionGraphInput &input = mpAnimData->PedAnimData.GetMotionGraphInput();
    if (key == kRegisteredFrameOffsetTitle)
    {
        return input.AnimFrameOffset;
    }
    else if (key == kRegisteredTransitionInfoTransitionBlendTimeTitle)
    {
        if (input.RegisteredTransitionInfo != NULL)
        {
            return input.RegisteredTransitionInfo->TransitionBlendTime;
        }
        return 0.0f;
    }
    return GetAnimInfo<float>(key);
}

/**
  \brief Finds the animation the pedestrian plays for an animation name: a registered clip, else the
         animation data attribute of that name (a random element when it is an array), else the name
         itself.
  \param originalAnimName  The animation name.
  \param remappedAnim      Receives the animation to play.
*/
// 0x82B47CB0
void Pedestrian::RemapAnim(const char *originalAnimName, Util::FastString<36> &remappedAnim)
{
    const unsigned __int64 animKey = Attrib::StringToKey(originalAnimName);
    if (!mpAnimData->PedAnimData.GetRegisteredInformation(animKey, remappedAnim))
    {
        Attrib::Attribute attribute = mpAnimData->PedAnimData.GetEntityAnimationData().Get(animKey);
        if (attribute.IsValid())
        {
            const Attrib::Definition *definition = mpAnimData->PedAnimData.GetEntityAnimationClass()->GetDefinition(animKey);
#line 2285
            XCORE_ASSERT(definition != 0);
            unsigned int index = 0;
            if (definition->IsArray())
            {
                const unsigned int length = attribute.GetLength();
                if (length > 1)
                {
                    index = TheSimulation::Instance().GetRandomValue() % length;
                }
            }
            remappedAnim = attribute.Get<const char *>(index);
        }
        else
        {
            remappedAnim = originalAnimName;
        }
    }
}

/**
  \brief Records the animation played (debug name).
  \param animName  The animation.
*/
// 0x82B40D10
void Pedestrian::PlayAnim(const Util::FastString<36> &animName)
{
    mpAnimData->PedAnimData.SetDebugAnimationName(animName);
}

/**
  \brief Records the animation sequenced (debug name).
  \param animName  The animation.
*/
// 0x82B40D80
void Pedestrian::SequenceAnim(const Util::FastString<36> &animName)
{
    mpAnimData->PedAnimData.SetDebugAnimationName(animName);
}

/**
  \brief Records the animation transitioned to (debug name).
  \param animName  The animation.
*/
// 0x82B40DF0
void Pedestrian::TransitionBlendAnim(const Util::FastString<36> &animName)
{
    mpAnimData->PedAnimData.SetDebugAnimationName(animName);
}

/**
  \brief Channel animations are not played this way on pedestrians.
  \param animName  The animation.
*/
// 0x82B23608
void Pedestrian::PlayChannelAnim(const Util::FastString<36> &animName)
{
}

/**
  \brief Sets the motion graph's cycle swapping percentage.
  \param cycleSwapping  The percentage.
*/
// 0x82B23610
void Pedestrian::SetCycleSwappingPercentage(float cycleSwapping)
{
    mpAnimData->PedAnimData.GetMotionGraphInput().CycleSwappingPercentage = cycleSwapping;
}

/**
  \brief The motion graph's cycle swapping percentage.
  \return  The percentage.
*/
// 0x82B23620
float Pedestrian::GetCycleSwappingPercentage()
{
    return mpAnimData->PedAnimData.GetMotionGraphInput().CycleSwappingPercentage;
}

/**
  \brief Draws a pose: a line from each bone (except the root and its children) to its parent, a sphere
         on the bone and its axes.
  \param transform   The model's transform.
  \param posebuffer  The bone matrices, model space.
  \param hir         The skeleton.
*/
// 0x82B34810
void DebugDrawSkeleton(const rw::math::vpu::Matrix44Affine &transform, rw::math::vpu::Matrix44Affine *posebuffer, const Anim::HierarchyData *hir)
{
#line 2362
    XCORE_ASSERT(posebuffer != 0);
    Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();

    for (int boneIndex = 0; boneIndex < hir->mNbBones; ++boneIndex)
    {
        const int parentIndex = hir->mParents[boneIndex];
        if (parentIndex != -1 && parentIndex != 0)
        {
            const rw::math::vpu::Vector3 bonePosition = rw::math::vpu::TransformPoint(posebuffer[boneIndex].wAxis, transform);
            const rw::math::vpu::Vector3 parentPosition = rw::math::vpu::TransformPoint(posebuffer[parentIndex].wAxis, transform);
            debugOverlay.DrawLine3D(bonePosition, parentPosition, 3, xcore::tRGBA::kBlue, 1);
            debugOverlay.DrawSphere(bonePosition, 0.012f, xcore::tRGBA::kBlue, xcore::tRGBA::kBlue, 1);
            debugOverlay.DrawAxes(posebuffer[boneIndex] * transform, 0.2f, 1);
        }
    }
}

/**
  \brief The animation debug display, for every pedestrian (kShowDebugTextOnAllCharacters) or those whose
         animation data asks for it: the no-cull highlight, the animation and channel names (sent to
         live development when they change), the motion graph intents, the action and motion graph
         states, the animation tree, the speed, the foot-down tags and the simulation skeleton.
*/
// 0x82B40E60
void Pedestrian::AnimDebugDraw()
{
    Attrib::Gen::livingworld_entity_animation_debuginfo debugInfo(mpAnimData->PedAnimData.GetEntityAnimationData().DebugAnimInfo(), 0);
    if (kShowDebugTextOnAllCharacters || debugInfo.DebugShowAnimText())
    {
        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        const rw::math::vpu::Matrix44Affine transform = GetTransform();

        if (kShowNoCullPedestrians && !GetAllowCull())
        {
            debugOverlay.DrawSphere(transform.wAxis + rw::math::vpu::GetVector3_YAxis() * 5.0f, kNoCullHighlightRadius, xcore::tRGBA::kBlue, xcore::tRGBA::kBlue, 1);
        }

        if (kShowCurrentAnimationName)
        {
            char mainName[37];
            mpAnimData->PedAnimData.GetDebugAnimationName().ToUpperString(mainName);
            if (rw::core::stdc::StringCompare(mainName, mLiveDevData.mCurrentAnimationName) != 0)
            {
                mpAnimData->PedAnimData.GetDebugAnimationName().ToUpperString(mLiveDevData.mCurrentAnimationName);
                TheSimulation::Get().GetLivingWorldManager().GetLiveDev().SendMsg_AnimStateUpdate(this);
            }

            const tPedChannelInfo &channelInfo = mpAnimData->PedAnimData.GetChannelInfo();
            switch (channelInfo.Status)
            {
            case tPedChannelInfo::ePedChannelStatus_NotStarted:
            case tPedChannelInfo::ePedChannelStatus_NotStartedSquence:
            {
                char channelName[37];
                channelInfo.ChannelAnim.ToUpperString(channelName);
                debugOverlay.DrawText3D(transform.wAxis, kAnimationNameCullRadius, xcore::tRGBA::kOrange, "%s Channel(Not Started):%s", mainName, channelName);
                break;
            }
            case tPedChannelInfo::ePedChannelStatus_Playing:
            {
                char channelName[37];
                channelInfo.ChannelAnim.ToUpperString(channelName);
                debugOverlay.DrawText3D(transform.wAxis, kAnimationNameCullRadius, xcore::tRGBA::kOrange, "%s Channel(Playing):%s", mainName, channelName);
                break;
            }
            case tPedChannelInfo::ePedChannelStatus_WaitingToTransition:
            case tPedChannelInfo::ePedChannelStatus_WaitingToSequence:
            {
                char channelName[37];
                channelInfo.ChannelAnim.ToUpperString(channelName);
                debugOverlay.DrawText3D(transform.wAxis, kAnimationNameCullRadius, xcore::tRGBA::kOrange, "%s Channel(Transitioning):%s", mainName, channelName);
                break;
            }
            case tPedChannelInfo::ePedChannelStatus_BlendOut:
            case tPedChannelInfo::ePedChannelStatus_WaitingForBlendOut:
            {
                char channelName[37];
                channelInfo.ChannelAnim.ToUpperString(channelName);
                debugOverlay.DrawText3D(transform.wAxis, kAnimationNameCullRadius, xcore::tRGBA::kOrange, "%s Channel(Blending Out):%s", mainName, channelName);
                break;
            }
            case tPedChannelInfo::ePedChannelStatus_Finished:
                debugOverlay.DrawText3D(transform.wAxis, kAnimationNameCullRadius, xcore::tRGBA::kOrange, "%s", mainName);
                break;
            default:
                break;
            }
        }

        if (kShowCurrentIntentValues)
        {
            // One line per motion graph intent, going down from 0.6 m above the pedestrian.
            const tPedMotionGraphInput &motionGraphInput = mpAnimData->PedAnimData.GetMotionGraphInput();
            rw::math::vpu::Vector3 pos = transform.wAxis;
            pos.SetY(transform.wAxis.GetY() + 0.6f);
            for (unsigned int intent = 0; intent < motionGraphInput.IntentCount; ++intent)
            {
                char buffer[31];
                motionGraphInput.IntentSet[intent].ToUpperString(buffer);
                // Shipped as is: the intent name is passed as the format string.
                debugOverlay.DrawText3D(pos, kAnimationNameCullRadius, xcore::tRGBA::kOrange, buffer);
                pos.SetY(pos.GetY() - 0.1f);
            }
        }

        if (kShowActionGraphCurrentState)
        {
            rw::math::vpu::Vector3 pos = transform.wAxis;
            pos.SetY(transform.wAxis.GetY() + 1.2f);
            if (GetBehaviourPlugin() != NULL && GetBehaviourPlugin()->GetController()->GetCurrentState() != NULL)
            {
                debugOverlay.DrawText3D(pos, kAnimationNameCullRadius, xcore::tRGBA::kOrange, "Action: Plugin|%s", GetBehaviourPlugin()->GetController()->GetCurrentState()->GetPath());
            }
            else if (GetAIGraph() != NULL)
            {
                const StateGraph::State *state = GetAIGraph()->GetHierarchicalController()->GetCurrentState();
                if (state != NULL)
                {
                    debugOverlay.DrawText3D(pos, kAnimationNameCullRadius, xcore::tRGBA::kOrange, "Action: %s", state->GetPath());
                }
            }
        }

        if (kShowMotionGraphtCurrentState)
        {
            rw::math::vpu::Vector3 pos = transform.wAxis;
            pos.SetY(transform.wAxis.GetY() + 1.0f);
            const StateGraph::State *state = mpAnimData->PedMotionGraph.GetController()->GetCurrentState();
            if (state != NULL)
            {
                debugOverlay.DrawText3D(pos, kAnimationNameCullRadius, xcore::tRGBA::kOrange, "Motion: %s", state->GetPath());
            }
        }

        if (kShowAnimationTree)
        {
            rw::math::vpu::Vector3 pos = transform.wAxis;
            pos.SetY(transform.wAxis.GetY() + 3.0f);
            mpAnimData->PedestrianAnim.DebugDump(pos);
        }

        if (kShowActualCharacterSpeed)
        {
            rw::math::vpu::Vector3 pos = transform.wAxis;
            pos.SetY(transform.wAxis.GetY() + 0.8f);
            const float speed = rw::math::vpu::Magnitude(GetVelocity());
            const LivingWorld::cIntentGenPacketStage &activePacket = mpIntent->GetActiveGenPacket();
            debugOverlay.DrawText3D(pos, kAnimationNameCullRadius, xcore::tRGBA::kOrange, "Linear Velocity: %f, Min Linear Velocity %f, Rotate: %s",
                                    speed, activePacket.GetMinLinearVelocity(), activePacket.GetRotateToTarget() ? "True" : "False");
        }

        if (kShowFootDownTags)
        {
            if (mPedStateOut.bRightFootDown)
            {
                const rw::math::vpu::Vector3 rightFootPos = transform.wAxis - transform.xAxis * 0.5f;
                debugOverlay.DrawSphere(rightFootPos, 0.1f, xcore::tRGBA::kGreen, xcore::tRGBA::kGreen, 1);
            }
            if (mPedStateOut.bLeftFootDown)
            {
                const rw::math::vpu::Vector3 leftFootPos = transform.wAxis + transform.xAxis * 0.5f;
                debugOverlay.DrawSphere(leftFootPos, 0.1f, xcore::tRGBA::kPurple, xcore::tRGBA::kPurple, 1);
            }
        }

        if (kShowSimSideSkeleton)
        {
            DebugDrawSkeleton(GetTransform(), mpAnimData->SimLODPoseBuffer, TheSimulation::Get().GetLivingWorldManager().GetLivingWorldAnimManager().GetTrajSkeletonPlaybackData()->GetSkeleton());
        }
    }
}

/**
  \brief Updates the animation: builds the animation tree, reads the foot-down tags (at full simulation
         level only) and moves the channel animation on through its states (start, sequence, play,
         blend out), playing the default animation for one that cannot be found.
  \param dT                     The update time.
  \param activeMotionGraphPool  The motion graph pool in use.
*/
// 0x82B4C178
void Pedestrian::AnimUpdate(float dT, unsigned int activeMotionGraphPool)
{
#line 2587
    PROFILE_FUNCTION();
    BuildAnimTree(mpAnimData->OffsetTime + dT, activeMotionGraphPool);

    if (TestLOSRange() == LivingWorld::eLOSimType_HiFI)
    {
        Anim::AnimTree::Attribute rightFootDown;
        mPedStateOut.bRightFootDown = mpAnimData->PedestrianAnim.GetTreeAttr(Util::FastString<30>("RightFootDown"), rightFootDown);
        Anim::AnimTree::Attribute leftFootDown;
        mPedStateOut.bLeftFootDown = mpAnimData->PedestrianAnim.GetTreeAttr(Util::FastString<30>("LeftFootDown"), leftFootDown);
    }
    else
    {
        mPedStateOut.bRightFootDown = false;
        mPedStateOut.bLeftFootDown = false;
    }

    mpAnimData->OffsetTime = 0.0f;
    mpAnimData->ValidBlendPoseBuffer = false;

    LivingWorld::tAnimData *animData = mpAnimData;
    tPedChannelInfo &channelInfo = animData->PedAnimData.GetChannelInfo();
    switch (channelInfo.Status)
    {
    case tPedChannelInfo::ePedChannelStatus_NotStarted:
        if (!animData->PedestrianAnim.TransitionTo(tPedChannelInfo::kAnimChannelName, channelInfo.ChannelAnim, 0.2f, channelInfo.params))
        {
            PlayMissingChannelAnimation(channelInfo.ChannelAnim);
        }
        channelInfo.Status = tPedChannelInfo::ePedChannelStatus_Playing;
        break;

    case tPedChannelInfo::ePedChannelStatus_NotStartedSquence:
        if (!animData->PedestrianAnim.TransitionTo(tPedChannelInfo::kAnimChannelName, channelInfo.ChannelAnim, 0.2f, channelInfo.params))
        {
            PlayMissingChannelAnimation(channelInfo.ChannelAnim);
        }
        channelInfo.Status = tPedChannelInfo::ePedChannelStatus_WaitingToSequence;
        break;

    case tPedChannelInfo::ePedChannelStatus_WaitingToTransition:
        if (!animData->PedestrianAnim.TransitionTo(tPedChannelInfo::kAnimChannelName, channelInfo.ChannelAnim, channelInfo.transitionTime, channelInfo.params))
        {
            PlayMissingChannelAnimation(channelInfo.ChannelAnim);
        }
        channelInfo.Status = tPedChannelInfo::ePedChannelStatus_Playing;
        break;

    case tPedChannelInfo::ePedChannelStatus_WaitingToSequence:
    {
        const Util::FastString<36> &sequenceAnim = animData->PedAnimData.GetSequenceInfo().ChannelAnim;
        if (!animData->PedestrianAnim.SequenceTo(tPedChannelInfo::kAnimChannelName, sequenceAnim, channelInfo.params))
        {
            PlayMissingChannelAnimation(sequenceAnim);
        }
        channelInfo.Status = tPedChannelInfo::ePedChannelStatus_Playing;
        break;
    }

    case tPedChannelInfo::ePedChannelStatus_Playing:
        channelInfo.Status = animData->PedestrianAnim.HasChannel(tPedChannelInfo::kAnimChannelName) ? tPedChannelInfo::ePedChannelStatus_Playing : tPedChannelInfo::ePedChannelStatus_Finished;
        break;

    case tPedChannelInfo::ePedChannelStatus_BlendOut:
        animData->PedestrianAnim.EndAllChannelsPrematurely(channelInfo.params.blendOutLength, true);
        channelInfo.Status = tPedChannelInfo::ePedChannelStatus_WaitingForBlendOut;
        break;

    case tPedChannelInfo::ePedChannelStatus_WaitingForBlendOut:
        if (!animData->PedestrianAnim.HasChannel(tPedChannelInfo::kAnimChannelName))
        {
            channelInfo.Status = tPedChannelInfo::ePedChannelStatus_Finished;
        }
        break;

    default:
        break;
    }
}

/**
  \brief Reports a channel animation that could not be remapped and plays the default test animation
         on the pedestrian's channel instead.
  \param channelAnim  The channel animation that is missing.
*/
// 0x82B49368
void Pedestrian::PlayMissingChannelAnimation(const Util::FastString<36> &channelAnim)
{
    char animName[37];
    channelAnim.ToUpperString(animName);
#line 2734
    XCORE_PRINT("LivingWorld", "Couldn't find Remapped Channel animation: %s\n", animName);
    DebugOverlayHolder::Get().DrawText2DPersistent(200, 300, xcore::tRGBA::kRed, true, 60, "Missing Channel Animation %s", animName);

    Anim::tChannelParams params;
    Util::FastString<36> channelName("HIP_TEST_01");
#line 2741
    XCORE_ASSERT_MSG(mpAnimData->PedestrianAnim.NewChannel(tPedChannelInfo::kAnimChannelName, channelName, params), "Couldn't find Default Remapped Channel Animation\n");
}

/**
  \brief Updates the motion graph and the animation tree. With motion graph pools the motion graph only
         runs on its pool's frames (twice the time step plus what was skipped), unless the pedestrian has
         no animation yet; a pool index past the pools is brought back into range.
  \param dT                     The frame time.
  \param activeMotionGraphPool  The pool updated this frame.
*/
// 0x82B3D738
void Pedestrian::BuildAnimTree(const float dT, unsigned int activeMotionGraphPool)
{
#line 2747
    PROFILE_FUNCTION();
    bool bUpdateMotionGraph = true;
    float motionGraphdT = dT;

    if (kEnablePedestrianMotionGraphPools == true)
    {
        LivingWorld::tAnimData *animData = mpAnimData;
        if (animData->MotionGraphPoolIndex >= LivingWorld::tAnimData::kMaxPedestrianMotionGraphPool)
        {
            this->mpAnimData->MotionGraphPoolIndex -= LivingWorld::tAnimData::kMaxPedestrianMotionGraphPool;
#line 2763
            XCORE_ASSERT(this->mpAnimData->MotionGraphPoolIndex < LivingWorld::tAnimData::kMaxPedestrianMotionGraphPool);
        }
        else if (animData->MotionGraphPoolIndex == activeMotionGraphPool)
        {
            tPedMotionGraphInput &input = animData->PedAnimData.GetMotionGraphInput();
            if (!input.IntentsValid)
            {
                // No intents yet: move to the other pool and carry this frame's time over.
                this->mpAnimData->MotionGraphPoolIndex = (this->mpAnimData->MotionGraphPoolIndex - 1) % LivingWorld::tAnimData::kMaxPedestrianMotionGraphPool;
                input.MotionGraphdTOffset = dT;
                bUpdateMotionGraph = false;
            }
            else
            {
                motionGraphdT = dT * 2.0f + input.MotionGraphdTOffset;
                input.MotionGraphdTOffset = 0.0f;
            }
        }
        else
        {
            bUpdateMotionGraph = false;
        }
    }

    if (!bUpdateMotionGraph && mpAnimData->PedestrianAnim.GetCurrAnim() == NULL)
    {
        bUpdateMotionGraph = true;
        motionGraphdT = dT;
    }

    if (bUpdateMotionGraph)
    {
#line 2802
        PROFILE_SCOPE(PedMotionGraph);
        mpAnimData->PedMotionGraph.GetController()->Update(motionGraphdT);
    }

    {
#line 2807
        PROFILE_SCOPE(AttributeManagement);
        mpAnimData->PedestrianAnim.SetAttributes();
        mpAnimData->PedestrianAnim.AddTime(dT);
        mpAnimData->PedestrianAnim.ProcessTreeAttrs();
    }
}

/**
  \brief Removes the current behaviour plugin's source from the head tracking, then unregisters the plugin.
*/
// 0x82B23630
void Pedestrian::ForceUnRegisterOfPlugin()
{
    BehaviourGraph::TransferableBehaviour *plugin = GetBehaviourPlugin();
    if (plugin != NULL)
    {
        LivingWorld::IBehaviourSource *behaviourSource = plugin->GetBehaviourSource();
        GetHeadTargeting().OnRemoveBehaviourSource(behaviourSource);
    }
    ILivingEntity::ForceUnRegisterOfPlugin();
}

/**
  \brief Whether a behaviour plugin may be set: its root state's plugin timer must have expired.
  \param pBehaviour  The plugin.
  \return            True if it may be set.
*/
// 0x82B29B30
bool Pedestrian::CanSetBehaviourPlugin(BehaviourGraph::TransferableBehaviour *pBehaviour)
{
    const unsigned int stateNameHash = GetHashValue32(pBehaviour->GetController()->GetRootState()->GetName());
    return GetAIStateStorage().PluginTimerExpired(stateNameHash);
}

/**
  \brief Evaluates the current animation on the full skeleton (regular or marquee model); low-fidelity
         simulation fetches single frames.
  \param pbd            The playback data.
  \param updateOldTime  Whether to update the previous time.
*/
// 0x82B432C0
void Pedestrian::SetUpFullSkelAnimation(const Anim::PlaybackData *pbd, bool updateOldTime)
{
    LivingWorld::tAnimData *animData = mpAnimData;
    const AnimCmdSys::ACSFetchMode fetchMode = (GetLOSimType() != LivingWorld::eLOSimType_NoFI) ? AnimCmdSys::FETCHBLEND : AnimCmdSys::FETCHFRAME;
    switch (animData->ModelType)
    {
    case LivingWorld::eLivingWorldModelCategory_RegularPedestrian:
        animData->PedestrianAnim.EvalCurrAnimFullSkelRegular(pbd, GetID(), updateOldTime, fetchMode, 1.0f);
        break;
    case LivingWorld::eLivingWorldModelCategory_MarqueePedestrian:
        animData->PedestrianAnim.EvalCurrAnimFullSkelMarquee(pbd, GetID(), updateOldTime, fetchMode, 1.0f);
        break;
    }
}

/**
  \brief Evaluates the current animation for the simulation level of detail: the reduced bone set for
         regular pedestrians without fidelity, else the full skeleton.
  \param pbd            The playback data.
  \param updateOldTime  Whether to update the previous time.
*/
// 0x82B43338
void Pedestrian::SetUpSimLODAnimation(const Anim::PlaybackData *pbd, bool updateOldTime)
{
    if (GetLOSimType() != LivingWorld::eLOSimType_NoFI
        || mpAnimData->ModelType == LivingWorld::eLivingWorldModelCategory_MarqueePedestrian)
    {
        mpAnimData->PedestrianAnim.EvalCurrAnimFullSkelMarquee(pbd, GetID(), updateOldTime, AnimCmdSys::FETCHBLEND, 1.0f);
    }
    else
    {
        mpAnimData->PedestrianAnim.EvalCurrAnimForSimLOD(pbd, GetID(), mpAnimData->SimLODPoseBuffer, updateOldTime, AnimCmdSys::FETCHBLEND, 1.0f);
    }
}

/**
  \brief Regenerates the blend pose buffer of an animating pedestrian with a current animation and
         records whether it is valid.
*/
// 0x82B34B18
void Pedestrian::EvalBlendPoseBuffer()
{
    bool valid;
    if (LivingWorld::cLivingWorldAnimManager::ValidAnimatingPedestrian(this) && mpAnimData->PedestrianAnim.GetCurrAnim() != NULL)
    {
        mpAnimData->PedestrianAnim.RegenerateBlendPoseBuffer();
        valid = true;
    }
    else
    {
        valid = false;
    }
    mpAnimData->ValidBlendPoseBuffer = valid;
}

/**
  \brief Nothing to reload.
*/
// 0x82B236C8
void Pedestrian::Reload()
{
}

/**
  \brief Runs the base state update and invalidates this frame's intents.
  \param dT  The frame time.
*/
// 0x82B236D0
void Pedestrian::UpdateState(const float dT)
{
    ILivingEntity::UpdateState(dT);
    mpAnimData->PedAnimData.GetMotionGraphInput().IntentsValid = false;
}

/**
  \brief Whether a chasing pedestrian can reach where the skater will be: the skater's centre of mass
         moved on by its velocity over the given time, at the pedestrian's height, must lie within the
         reach distance (plus 0.2) of a point 0.2 ahead of the pedestrian. Draws the test when given an
         overlay.
  \param pSkater        The skater.
  \param time           How far ahead to predict the skater.
  \param distance       The reach distance.
  \param bestTarget     Not written (the shipped code never fills it).
  \param pDebugOverlay  Overlay to draw on, or NULL.
  \return               True if the predicted position is in reach.
*/
// 0x82B29B90
bool Pedestrian::ChaseSkaterTargetAvailable(const Actor *pSkater, const rw::math::vpu::VecFloat &time, const rw::math::vpu::VecFloat &distance, rw::math::vpu::Vector3 &bestTarget, Debug::DebugOverlay *pDebugOverlay) const
{
    const rw::math::vpu::Vector3 skaterTravel = pSkater->GetPhysOut()->GetSystemReckoning()->GetDampedCentreOfMassVelocity() * time;
    rw::math::vpu::Vector3 skaterTarget = pSkater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass() + skaterTravel;
    skaterTarget.SetY(GetPosition().GetY());

    const rw::math::vpu::Vector3 reachOffset = GetTransform().zAxis * 0.2f;
    const rw::math::vpu::Vector3 toTarget = skaterTarget - GetPosition() - reachOffset;
    const rw::math::vpu::VecFloat reach = distance + 0.2f;
    const bool bInReach = rw::math::vpu::Magnitude(toTarget) < reach;

    if (pDebugOverlay != NULL)
    {
        pDebugOverlay->DrawSphere(GetPosition() + rw::math::vpu::Normalize(GetVelocity()) * reach, 0.05f, xcore::tRGBA::kBlack, xcore::tRGBA::kYellow, 12);
        pDebugOverlay->DrawSphere(skaterTarget, 0.05f, xcore::tRGBA::kOrange, xcore::tRGBA::kRed, 12);
        if (bInReach)
        {
            pDebugOverlay->DrawSphere(skaterTarget, 0.15f, xcore::tRGBA::kOrange, xcore::tRGBA::kGreen, 12);
        }
    }

    return bInReach;
}

/**
  \brief Sets whether the pedestrian chases a skater.
  \param bChasingSkater  True when chasing.
*/
// 0x82B23718
void Pedestrian::SetChasingSkater(bool bChasingSkater)
{
    mpAIStateStorage->mbChasingSkater = bChasingSkater;
}

/**
  \brief Whether the pedestrian chases a skater.
  \return  True when chasing.
*/
// 0x82B23738
bool Pedestrian::IsChasingSkater() const
{
    return mpAIStateStorage->mbChasingSkater;
}

/**
  \brief Sets the take-down status.
  \param status  The status.
*/
// 0x82B23750
void Pedestrian::SetTakedownStatus(LivingWorld::eTakedownStatus status)
{
    mpAIStateStorage->mTakedownStatus = status;
}

/**
  \brief The take-down status.
  \return  The status.
*/
// 0x82B23760
LivingWorld::eTakedownStatus Pedestrian::GetTakedownStatus() const
{
    return mpAIStateStorage->mTakedownStatus;
}

/**
  \brief The largest turn the pedestrian makes, in degrees.
  \return  45.
*/
// 0x82B23770
float Pedestrian::GetMaxTurnRadius() const
{
    return 45.0f;
}

/**
  \brief A turn over the threshold makes the pedestrian wait before wandering on.
*/
// 0x82B23780
void Pedestrian::OnOverThresholdTurnRequired()
{
    mpAIStateStorage->SetTimer(LivingWorld::eTimerType_WanderWaitTimer, 4.0f);
}

/**
  \brief Chase modes are not used by pedestrians.
  \param mode  Ignored.
*/
// 0x82B237A0
void Pedestrian::SetChaseMode(Pedestrian::eChaseMode mode)
{
}

/**
  \brief Chase modes are not used by pedestrians.
  \return  eChaseMode_NONE.
*/
// 0x82B237A8
Pedestrian::eChaseMode Pedestrian::GetChaseMode()
{
    return eChaseMode_NONE;
}

/**
  \brief Picks how a chasing pedestrian takes the skater down. Each take-down type whose predicted skater
         position is in reach is a candidate when its direction fits: front types when the skater is in
         the cone ahead of the pedestrian, left or right types by the skater's quadrant relative to the
         seek direction. One candidate is chosen at random; with none, a skater ahead and within 1.5 m
         gets the catch-all dive. The type and target are stored in the AI state.
  \param pSkater        The skater.
  \param pDebugOverlay  Overlay to draw the tests on, or NULL.
  \return               The take-down type, or eTakeDownType_NOTAKEDOWN.
*/
// 0x82B29FD8
Pedestrian::eTakeDownType Pedestrian::DetermineTakeDownType(const Actor *pSkater, Debug::DebugOverlay *pDebugOverlay) const
{
    /// One take-down type's test: whether it can reach the skater, and where.
    struct tResult
    {
        // 0x82B237B8
        tResult()
        : valid(false)
        {
        }

        bool valid;
        Pedestrian::eTakeDownType type;
        rw::math::vpu::Vector3 target;
    };

    const float angle = 90.0f;
    const float distance = 5.0f;
    tResult results[eTakeDownType_NOTAKEDOWN];
    tResult finalCandidates[eTakeDownType_NOTAKEDOWN];
    unsigned int numFinalCandidates = 0;

    for (unsigned int takeDown = 0; takeDown < eTakeDownType_NOTAKEDOWN; ++takeDown)
    {
        results[takeDown].valid = ChaseSkaterTargetAvailable(pSkater, rw::math::vpu::VecFloat(sTakeDownData[takeDown].time), rw::math::vpu::VecFloat(sTakeDownData[takeDown].distance), results[takeDown].target, pDebugOverlay);
    }

    // Whether the skater is in the cone ahead of the pedestrian.
    const bool skaterAhead = geotest::PointInCone(pSkater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass() + rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f), GetPosition() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f),
                                                  rw::math::vpu::Normalize(GetVelocity()), rw::math::vpu::VecFloat(angle), rw::math::vpu::VecFloat(distance));
    if (pDebugOverlay != NULL)
    {
        geotest::DebugDraw_PointInCone(pSkater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass() + rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f), GetPosition() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f),
                                       rw::math::vpu::Normalize(GetVelocity()), rw::math::vpu::VecFloat(angle), rw::math::vpu::VecFloat(distance));
    }

    if (skaterAhead)
    {
        for (unsigned int takeDown = 0; takeDown < eTakeDownType_NOTAKEDOWN; ++takeDown)
        {
            if (sTakeDownData[takeDown].direction == eTakeDownDir_Front && results[takeDown].valid)
            {
                finalCandidates[numFinalCandidates].target = results[takeDown].target;
                finalCandidates[numFinalCandidates].type = static_cast<eTakeDownType>(takeDown);
                finalCandidates[numFinalCandidates].valid = true;
                ++numFinalCandidates;
            }
        }
    }

    const rw::math::vpu::Vector3 heading = rw::math::vpu::Normalize(rw::math::vpu::Vector3(GetNavigation()->GetSeekDirection().GetX(), 0.0f, GetNavigation()->GetSeekDirection().GetZ()));
    switch (geotest::ResolveQuadrant(GetPosition(), heading, pSkater->GetPosition(), pDebugOverlay))
    {
    case geotest::eQuadrant_FrontLeft:
    case geotest::eQuadrant_RearLeft:
        for (unsigned int takeDown = 0; takeDown < eTakeDownType_NOTAKEDOWN; ++takeDown)
        {
            if (sTakeDownData[takeDown].direction == eTakeDownDir_Left && results[takeDown].valid)
            {
                finalCandidates[numFinalCandidates].target = results[takeDown].target;
                finalCandidates[numFinalCandidates].type = static_cast<eTakeDownType>(takeDown);
                finalCandidates[numFinalCandidates].valid = true;
                ++numFinalCandidates;
            }
        }
        break;

    case geotest::eQuadrant_FrontRight:
    case geotest::eQuadrant_RearRight:
        for (unsigned int takeDown = 0; takeDown < eTakeDownType_NOTAKEDOWN; ++takeDown)
        {
            if (sTakeDownData[takeDown].direction == eTakeDownDir_Right && results[takeDown].valid)
            {
                finalCandidates[numFinalCandidates].target = results[takeDown].target;
                finalCandidates[numFinalCandidates].type = static_cast<eTakeDownType>(takeDown);
                finalCandidates[numFinalCandidates].valid = true;
                ++numFinalCandidates;
            }
        }
        break;

    default:
        break;
    }

    if (numFinalCandidates != 0)
    {
        const unsigned int finalCandidate = static_cast<unsigned int>(LivingWorld::Manager::LWRand() * numFinalCandidates);
#line 3123
        XCORE_ASSERT(finalCandidate<numFinalCandidates);
        const eTakeDownType takeDownType = finalCandidates[finalCandidate].type;
        mpAIStateStorage->mTakeDownType = takeDownType;
        mpAIStateStorage->mTakeDownTarget = finalCandidates[finalCandidate].target;
        return takeDownType;
    }

    if (skaterAhead && Math::CompareDistance(pSkater->GetPosition(), GetPosition(), 1.5f) <= 0.0f)
    {
        mpAIStateStorage->mTakeDownType = eTakeDownType_DiveFront_Catchall;
        mpAIStateStorage->mTakeDownTarget = pSkater->GetPosition();
        return eTakeDownType_DiveFront_Catchall;
    }

    mpAIStateStorage->mTakeDownType = eTakeDownType_NOTAKEDOWN;
    return eTakeDownType_NOTAKEDOWN;
}

/**
  \brief The point the head tracking looks at.
  \return  The point.
*/
// 0x82B237C8
const rw::math::vpu::Vector3 &Pedestrian::GetHeadTrackingPointOfInterest() const
{
    return GetHeadTargeting().GetHeadTrackingPointOfInterest();
}

/**
  \brief Breaks the pathing chain this pedestrian leads: each slave down the chain forgets its master.
*/
// 0x82B34BB0
void Pedestrian::ClearPathingMasterSlaveChain()
{
    Pedestrian *master = this;
    for (;;)
    {
        const int slaveId = master->mpAIStateStorage->mIsMaster_SlavesId;
        master->mpAIStateStorage->mIsMaster_SlavesId = -1;
        Pedestrian *slave = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(slaveId);
        if (slave == NULL)
        {
            break;
        }
        slave->mpAIStateStorage->mIsSlave_MastersId = -1;
        master = slave;
    }
}

/**
  \brief The pedestrian that follows this one in a pathing chain.
  \return  The slave, or NULL when this pedestrian leads nobody.
*/
// 0x82B34C88
Pedestrian *Pedestrian::GetPathingSlaveTail()
{
    const int slaveId = mpAIStateStorage->mIsMaster_SlavesId;
    if (slaveId != -1)
    {
        return TheSimulation::Get().GetLivingWorldManager().GetPedestrian(slaveId);
    }
    return NULL;
}

/**
  \brief The A* search depth per test for the pedestrian's simulation fidelity.
  \return  The depth (the no-fidelity one when not navigating).
*/
// 0x82B23848
unsigned int Pedestrian::GetMaxAStarDepth()
{
    unsigned int depth = kMaxAStarNoFiPathDepth;
    if (mbIsNavigating)
    {
        const LivingWorld::eLOSimType simType = GetLOSimType();
        if (simType == LivingWorld::eLOSimType_HiFI)
        {
            return kMaxAStarHiFiPathDepth;
        }
        else if (simType == LivingWorld::eLOSimType_LoFI)
        {
            return kMaxAStarLoFiPathDepth;
        }
    }
    return depth;
}

} // namespace Sk8
