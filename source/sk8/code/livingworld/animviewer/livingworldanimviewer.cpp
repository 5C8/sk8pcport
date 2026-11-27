// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cLivingWorldAnimViewer: the debug viewer that plays a test motion graph on every living world pedestrian.
#include "livingworldanimviewer.h"

#include "livingworldanimviewertestentity.h"
#include "anim/playbackdata.h"
#include "debug/debugoverlay.h"
#include "entity/motiongraph.h"
#include "generated/attribsys/classes/livingworld_entities.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld/entity/pedestrian/anim/PedestrianAnim.h"
#include "livingworld/livingworldconstants.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld_ai/intent/intentgenpacket.h"
#include "sim/sim.h"
#include "state/statehierarchicalcontroller.h"
#include "state/StateState.h"
#include "xcore/impl/fileloader.h"

namespace Sk8 {
namespace LivingWorld {

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > FileLoaderHolder;
typedef eastl::fixed_list<Sk8::Pedestrian *, 60, 0, eastl::allocator> tPedestrianList;

// The motion graph the viewer runs on its test entity (a macro: the binary has one copy of the string per use).
#define VIEWER_MOTION_GRAPH_FILE "data\\livingworld/viewer/tester.xml"

/**
  \brief Creates the test entity with the animation info of the "pedestrians" living world entity.
*/
// 0x82AFA720
cLivingWorldAnimViewer::cLivingWorldAnimViewer()
    : Running(false)
    , ForceSpawnCharacters(false)
    , ResetSequence(false)
    , TestMotionGraph(NULL)
    , TestEntityAnim(NULL)
    , TimerCount(0.0f)
{
    Attrib::Gen::livingworld_entities defaultEntity(Attrib::StringToKey("pedestrians"), 0);
    TestEntity = new (kMemCategory_LivingWorld, "cLivingWorldAnimViewer::TestEntity", EA::Allocator::MEM_PERM) cLivingWorldAnimViewerTestingEntity(defaultEntity.AnimationInfo());
}

/**
  \brief Deletes the test entity, motion graph and animation (the viewer must be stopped).
*/
// 0x82AEF058
cLivingWorldAnimViewer::~cLivingWorldAnimViewer()
{
    // StopAnimViewer deletes TestMotionGraph and TestEntityAnim without clearing the pointers, so after a
    // stop they are deleted here a second time (binary bug, kept).
    delete TestEntity;
    delete TestMotionGraph;
    delete TestEntityAnim;
#line 46
    XCORE_ASSERT(this->Running == false);
    AnimViewerInfoMap.clear();
}

/**
  \brief Gives the test entity the animation info of another living world entity.
  \param entityKey  The livingworld_entities collection key.
*/
// 0x82AD7B98
void cLivingWorldAnimViewer::ChangeEntity(unsigned __int64 entityKey)
{
    Attrib::Gen::livingworld_entities entity(entityKey, 0);
    TestEntity->ChangeAnimInfo(entity.AnimationInfo());
}

/**
  \brief Starts the viewer when it is stopped, stops it when it runs.
*/
// 0x82B1E178
void cLivingWorldAnimViewer::ToggleViewer()
{
    if (Running)
    {
        StopAnimViewer();
    }
    else
    {
        StartAnimViewer();
    }
}

// 0x82ACB7C8
void cLivingWorldAnimViewer::ToggleForceSpawnCharacters()
{
    ForceSpawnCharacters = !ForceSpawnCharacters;
}

/**
  \brief Starts the viewer when its motion graph file exists: loads the test motion graph and animation,
         optionally spawns every character type, stops the census spawner and takes over the pedestrians.
*/
// 0x82B1AF38
void cLivingWorldAnimViewer::StartAnimViewer()
{
#line 86
    XCORE_ASSERT(this->Running == false);
    Manager &livingWorldManager = TheSimulation::Get().GetLivingWorldManager();

    if (FileLoaderHolder::Get().FileExists(VIEWER_MOTION_GRAPH_FILE))
    {
        TestMotionGraph = new (kMemCategory_LivingWorld, "cLivingWorldAnimViewer::PedMotionGraph", EA::Allocator::MEM_PERM) Sk8::MotionGraph(TestEntity, StateGraph::DEBUG_NONE, StateGraph::DEBUG_NO_BUFFER);
        TestMotionGraph->GetController()->Load(VIEWER_MOTION_GRAPH_FILE);

        const tPedestrianAnimConstructInfo &constructInfo = livingWorldManager.GetPedestrianConstructionInfo();
        TestEntityAnim = new (kMemCategory_LivingWorld, "cLivingWorldAnimViewer::TestEntityAnim", EA::Allocator::MEM_PERM) Anim::cPedestrianAnim(TestEntity, constructInfo.BindPose, constructInfo.Hierarchy);
        Running = true;

        if (ForceSpawnCharacters)
        {
            DebugSpawnAllCharacterTypes(NULL);
        }

        livingWorldManager.GetCensusMan().EnableCensusSpawner(false);
        SavePedestrianInfo(livingWorldManager.GetAllPedestrianList());
    }
}

/**
  \brief Saves the target transform and cull permission of every pedestrian that is not being culled, then
         stops it from being culled and gives it an idle intent (a packet with one non-rotating stage).
  \param pedestrians  The living world's pedestrians.
*/
// 0x82B0FB60
void cLivingWorldAnimViewer::SavePedestrianInfo(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrians)
{
    for (tPedestrianList::iterator it = pedestrians.begin(); it != pedestrians.end(); ++it)
    {
        Pedestrian *livingEntity = *it;
#line 123
        XCORE_ASSERT(livingEntity->GetID().Type == Sk8::LivingWorld::eBaseEntityType_PEDESTRIANTYPE);

        if (livingEntity->GetCullStatus() == tCoreEntityData::eCullStatus_Normal)
        {
            tPedAnimViewerData viewerData;
            viewerData.StartingOrientation = livingEntity->GetTargetTransform();
            viewerData.AllowCulling = livingEntity->GetAllowCull();
            AnimViewerInfoMap[livingEntity->GetID()] = viewerData;

            livingEntity->SetAllowCull(false);

            cIntentGenPacket *packet = new (kMemCategory_LivingWorld, "cLivingWorldAnimViewer IntentPacket", EA::Allocator::MEM_PERM) cIntentGenPacket(true);
            cIntentGenPacketStage packetStage;
            packetStage.SetRotateToTarget(false);
            packet->AddPacketStage(packetStage);
            livingEntity->SuggestNextIntent(packet);
        }
    }
}

/**
  \brief Stops the viewer: gives every pedestrian back its saved cull permission and transform, clears its
         intents, restarts the census spawner and deletes the test motion graph and animation.
*/
// 0x82AEF188
void cLivingWorldAnimViewer::StopAnimViewer()
{
#line 153
    XCORE_ASSERT(this->Running == true);
    Manager &livingWorldManager = TheSimulation::Get().GetLivingWorldManager();
    tPedestrianList &pedestrians = livingWorldManager.GetAllPedestrianList();

    for (tPedestrianList::iterator it = pedestrians.begin(); it != pedestrians.end(); ++it)
    {
        Pedestrian *livingEntity = *it;
#line 163
        XCORE_ASSERT(livingEntity->GetID().Type == Sk8::LivingWorld::eBaseEntityType_PEDESTRIANTYPE);

        // Not checked against end(): a pedestrian spawned while the viewer ran reads the map's anchor node
        // (binary bug, kept).
        const tPedAnimViewerData &viewerData = AnimViewerInfoMap.find(livingEntity->GetID())->second;
        livingEntity->SetAllowCull(viewerData.AllowCulling);
        livingEntity->SetTargetTransform(viewerData.StartingOrientation);
        livingEntity->ClearAllIntents();
    }

    livingWorldManager.GetCensusMan().EnableCensusSpawner(true);
    AnimViewerInfoMap.clear();

#line 179
    XCORE_ASSERT(this->TestMotionGraph != 0);
    delete TestMotionGraph;

    XCORE_ASSERT(this->TestEntityAnim != 0);
    delete TestEntityAnim;

    Running = false;
}

/**
  \brief Runs the viewer for a frame: counts its timer down, draws its status and either puts every
         pedestrian back to its saved transform and restarts the motion graph (after ResetCurrentSequence),
         or updates the motion graph and animation and builds the pedestrians' animation commands.
  \param dT                     The frame time.
  \param pedestrians            The living world's pedestrians.
  \param animCommandBufferSize  Receives the size of the full skeleton command buffer.
  \param animCommandBuffer      The full skeleton command buffer.
*/
// 0x82AEF468
void cLivingWorldAnimViewer::Update(float dT, eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrians, unsigned int &animCommandBufferSize, char *animCommandBuffer)
{
    if (Running)
    {
        TimerCount -= dT;

        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        debugOverlay.DrawText2D(400, 50, xcore::tRGBA::kOrange, true, "Living World Anim Viewer");
        if (TimerCount < 0.0f)
        {
            debugOverlay.DrawText2D(400, 70, xcore::tRGBA::kOrange, true, "Timer Inactive");
        }
        else
        {
            debugOverlay.DrawText2D(400, 70, xcore::tRGBA::kOrange, true, "Timer: %f", TimerCount);
        }

        const StateGraph::State *currentState = TestMotionGraph->GetController()->GetCurrentState();
        if (currentState != NULL)
        {
            debugOverlay.DrawText2D(400, 90, xcore::tRGBA::kOrange, true, "Current State: %s", currentState->GetName());
        }

        if (ResetSequence)
        {
            for (tPedestrianList::iterator it = pedestrians.begin(); it != pedestrians.end(); ++it)
            {
                Pedestrian *livingEntity = *it;
#line 227
                XCORE_ASSERT(livingEntity->GetID().Type == Sk8::LivingWorld::eBaseEntityType_PEDESTRIANTYPE);

                // As in StopAnimViewer, the iterator is used without an end() check (binary bug, kept).
                tAnimViewerInfoMap::iterator viewerDataIt = AnimViewerInfoMap.find(livingEntity->GetID());
                livingEntity->SetTargetTransform(viewerDataIt->second.StartingOrientation);
            }

            TestMotionGraph->GetController()->Reload(true);
            ResetSequence = false;
        }
        else
        {
#line 245
            XCORE_ASSERT(this->TestMotionGraph);
            XCORE_ASSERT(this->TestEntityAnim);
            TestMotionGraph->GetController()->Update(dT);
            TestEntityAnim->SetAttributes();
            TestEntityAnim->AddTime(dT);
            TestEntityAnim->ProcessTreeAttrs();
            RebuildFullSkeletonAnimBuffer(pedestrians, animCommandBufferSize, animCommandBuffer);
            EvaluateSimLODInfo(pedestrians);
        }
    }
}

/**
  \brief Evaluates the test animation on every pedestrian's full skeleton into one command set and
         extracts its command buffer.
  \param pedestrians            The living world's pedestrians.
  \param animCommandBufferSize  Receives the buffer size (0 without pedestrians).
  \param animCommandBuffer      The buffer.
*/
// 0x82AE4DA8
void cLivingWorldAnimViewer::RebuildFullSkeletonAnimBuffer(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrians, unsigned int &animCommandBufferSize, char *animCommandBuffer)
{
#line 265
    XCORE_ASSERT(this->TestEntityAnim);

    if (pedestrians.size() > 0)
    {
        const Anim::PlaybackData *playbackData = TheSimulation::Get().GetPlaybackDataManager().GetPlaybackData(kPedestrianPlaybackName, 0);
        AnimCmdSys::AnimCommandSystem *acs = playbackData->GetAnimCommandSystem();
        acs->BeginCommandSet();

        for (tPedestrianList::iterator it = pedestrians.begin(); it != pedestrians.end(); ++it)
        {
            TestEntityAnim->EvalCurrAnimFullSkelRegular(playbackData, (*it)->GetID(), false, AnimCmdSys::FETCHBLEND, 1.0f);
        }

        acs->ExtractCmdBufferInfo(reinterpret_cast<unsigned int>(animCommandBuffer), &animCommandBufferSize);
        acs->EndCommandSet();
    }
    else
    {
        animCommandBufferSize = 0;
    }
}

/**
  \brief Evaluates the test animation into every pedestrian's simulation LOD pose buffer (the last one
         updates the animation time) and waits for the command set.
  \param pedestrians  The living world's pedestrians.
*/
// 0x82AE4F40
void cLivingWorldAnimViewer::EvaluateSimLODInfo(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrians)
{
#line 298
    XCORE_ASSERT(this->TestEntityAnim);
    const unsigned int pedestrianCount = pedestrians.size();

    if (pedestrianCount != 0)
    {
        const Anim::PlaybackData *playbackData = TheSimulation::Get().GetPlaybackDataManager().GetPlaybackData(kSimLODPedestrianPlaybackName, 0);
        AnimCmdSys::AnimCommandSystem *acs = playbackData->GetAnimCommandSystem();
        acs->BeginCommandSet();

        unsigned int count = 0;
        for (tPedestrianList::iterator it = pedestrians.begin(); it != pedestrians.end(); ++it)
        {
            Pedestrian *entity = *it;
#line 315
            XCORE_ASSERT(entity->GetID().Type == Sk8::LivingWorld::eBaseEntityType_PEDESTRIANTYPE);
            TestEntityAnim->EvalCurrAnimForSimLOD(playbackData, 1, entity->GetSimLODPoseBuffer(), count == pedestrianCount - 1, AnimCmdSys::FETCHBLEND, 1.0f);
            ++count;
        }

#line 322
        XCORE_ASSERT(count == pedestrianCount);
        acs->EndCommandSet();
        acs->Sync();
    }
}

// 0x82ACB838
bool cLivingWorldAnimViewer::HasViewerTimerExpired()
{
    return TimerCount <= 0.0f;
}

// 0x82ACB868
void cLivingWorldAnimViewer::ResetViewerTimer(float time)
{
    TimerCount = time;
}

} // namespace LivingWorld
} // namespace Sk8
