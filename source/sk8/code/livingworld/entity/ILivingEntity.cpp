// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::ILivingEntity: the base of every living world entity (core data, collision, contained props,
/// behaviour plug-in, AI graph, debug state log).
#include "ilivingentity.h"

#include "camera/cameramanager.h"
#include "debug/debugoverlay.h"
#include "entity/aigraph.h"
#include "generated/attribsys/classes/livingworld_entities.h"
#include "generated/attribsys/classes/livingworld_models.h"
#include "interfaces/icamera.h"
#include "livingworld/collision/livingworldcollision.h"
#include "livingworld/entity/prop/prop.h"
#include "livingworld/livingworldmanager.h"
#include "physics/phystypes.h"
#include "sim/sim.h"
#include "state/statehierarchicalcontroller.h"
#include "state/StateState.h"

namespace Sk8 {
namespace LivingWorldEntity {

/// The ID the next living entity gets (mID.ID); IDs start at 1.
unsigned int NextEntityID = 1;

} // namespace LivingWorldEntity

#line 41
static cVarBoolRef kEnableDebugStateLogging("AI", "kEnableDebugStateLogging", "Enable Pedestrian Debug State Logging", false, NULL);
static cVarBoolRef kDrawEntityCollisionVolumes("AI_LivingWorld_Collision", "kDrawEntityCollisionVolumes", "Draw Entity Collision Volumes", false, NULL);
static cVarBoolRef kDrawSpawnPositionText("AI_LivingWorld_Sys", "kDrawSpawnPositionText", "Draw Camera Distances While Spawning", false, NULL);
static cVarBoolRef kAllowContainedProps("AI_Prop", "kAllowContainedProps", "Allow Contained Props", true, NULL);
static cVarBoolRef kDisplayPedestrianLog("AI", "kDisplayPedestrianLog", "Display Pedestrian Logs", false, NULL);

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;

/**
  \brief Constructs the entity: gives it the next entity ID and takes its core data block from the
         living world memory.
  \param type       The entity's base type.
  \param entityKey  The entity's livingworld_entities collection key.
  \param modelKey   The entity's model key (also the key of its census target attributes).
*/
// 0x82B4D550
ILivingEntity::ILivingEntity(LivingWorld::eBaseEntityType type, unsigned __int64 entityKey, unsigned __int64 modelKey)
    : Entity()
    , LivingWorld::IBehaviourSink(this)
    , m_pRAINData(NULL)
    , m_pAttribData(NULL)
    , m_pPluginBehaviour(NULL)
    , mpParentPedGroup(NULL)
    , mpLivingWorldCollision(NULL)
    , m_bIsRenderReady(false)
    , m_bPluginRemovalRequested(false)
    , mpAIGraph(NULL)
{
#line 63
    PROFILE_SCOPE(ILivingEntity_constr);

    mID.ID = LivingWorldEntity::NextEntityID++;

    void *pMem = TheSimulation::Get().GetLivingWorldManager().GetLWMemory().RequestBlock(LivingWorld::Memory::eMemStore_CoreTransforms);
#line 67
    XCORE_ASSERT(pMem);
    m_pCoreData = new (pMem) tCoreEntityData();

    m_pCoreData->mEntityType = type;
    m_pCoreData->mEntityKey = entityKey;
    m_pCoreData->mModelKey = modelKey;
    mID.Type = type;
    m_pAttribData = TheSimulation::Get().GetLivingWorldManager().GetCensusTarget(modelKey);
}

/**
  \brief Destroys the collision, releases the contained props (they are culled and stop being
         behaviour sources), resets and frees the core data and drops the behaviour plug-in and
         the AI graph.
*/
// 0x82B4DCF8
ILivingEntity::~ILivingEntity()
{
    DestroyLivingWorldCollision();

    if (mNumContainedProps != 0)
    {
        for (unsigned int cx = 0; cx < mNumContainedProps; ++cx)
        {
            if (mContainedProps[cx] != NULL)
            {
                if (mContainedProps[cx]->GetBehaviourSinkCount() == 0)
                {
                    mContainedProps[cx]->RequestExplicitCull();
                    mContainedProps[cx]->SetContainingEntity(NULL);
                    TheSimulation::Get().GetLivingWorldManager().GetBehaviourMan().RemoveBehaviourSource(mContainedProps[cx]);
                }
                else
                {
                    // A contained prop still handing behaviours to sinks must not be released.
#line 103
                    XCORE_ASSERT(false);
                }
            }
        }

        for (unsigned int cx = 0; cx < mNumContainedProps; ++cx)
        {
            mContainedProps[cx] = NULL;
        }
        mNumContainedProps = 0;
    }

    // Leave the block neutral for its next user (tCoreEntityData's destructor is not run).
    m_pCoreData->m_transform = rw::math::vpu::GetMatrix44Affine_Identity();
    m_pCoreData->mEntityType = LivingWorld::eBaseEntityType_Invalid;
    m_pCoreData->mEntityKey = 0;
    m_pCoreData->mModelKey = 0;
    m_pAttribData = NULL;
    m_pRAINData = NULL;
    TheSimulation::Get().GetLivingWorldManager().GetLWMemory().FreeBlock(LivingWorld::Memory::eMemStore_CoreTransforms, m_pCoreData);

    if (m_pPluginBehaviour != NULL)
    {
        m_pPluginBehaviour->GetBehaviourSource()->RemoveBehaviourSink(*this);
        m_pPluginBehaviour = NULL;
    }

    delete mpAIGraph;
}

/**
  \brief Detaches the entity from the source of its behaviour plug-in and drops the plug-in.
*/
// 0x82B21F58
void ILivingEntity::ForceUnRegisterOfPlugin()
{
    if (m_pPluginBehaviour != NULL)
    {
        LivingWorld::IBehaviourSource *pSource = m_pPluginBehaviour->GetBehaviourSource();
        pSource->RemoveBehaviourSink(*static_cast<LivingWorld::IBehaviourSink *>(this));
        SetBehaviourPlugin(NULL);
    }
}

/**
  \brief The width of the entity's model (x of its dimensions); 0 without collision.
*/
// 0x82B28008
rw::math::vpu::VecFloat ILivingEntity::GetWidth() const
{
    if (mpLivingWorldCollision != NULL)
    {
        return mpLivingWorldCollision->GetLivingWorldModel()->GetDimensions().GetX();
    }
    return rw::math::vpu::VecFloat(0.0f);
}

/**
  \brief The height of the entity's model (y of its dimensions); 0 without collision.
*/
// 0x82B28098
rw::math::vpu::VecFloat ILivingEntity::GetHeight() const
{
    if (mpLivingWorldCollision != NULL)
    {
        return mpLivingWorldCollision->GetLivingWorldModel()->GetDimensions().GetY();
    }
    return rw::math::vpu::VecFloat(0.0f);
}

/**
  \brief The length of the entity's model (z of its dimensions); 0 without collision.
*/
// 0x82B28130
rw::math::vpu::VecFloat ILivingEntity::GetLength() const
{
    if (mpLivingWorldCollision != NULL)
    {
        return mpLivingWorldCollision->GetLivingWorldModel()->GetDimensions().GetZ();
    }
    return rw::math::vpu::VecFloat(0.0f);
}

/**
  \brief Sets the recipe, picks random colour indices from the model's colour lists and creates the
         collision for the recipe's model.
  \param recipeID  The entity's recipe.
*/
// 0x82B2E5C8
void ILivingEntity::InitModels(assman::cAssetID recipeID)
{
    Attrib::Gen::livingworld_models modelAttribs(m_pCoreData->mModelKey, 0);
    m_pCoreData->mRecipeID = recipeID;

    const unsigned int numColors1 = modelAttribs.Num_Colors1();
    m_pCoreData->mColorIndex1 = static_cast<unsigned char>(rw::math::Random() % numColors1);
    const unsigned int numColors2 = modelAttribs.Num_Colors2();
    m_pCoreData->mColorIndex2 = static_cast<unsigned char>(rw::math::Random() % numColors2);

    CreateLivingWorldCollision();
    LivingWorld::cLivingWorldCollision *pCollision = mpLivingWorldCollision;
#line 209
    XCORE_ASSERT(pCollision != 0);
    pCollision->SetLivingWorldModel(TheSimulation::Get().GetLivingWorldManager().GetModelMan().GetModel(recipeID));
    pCollision->InitCollisionBodies(this);
}

/**
  \brief Destroys the entity's collision.
*/
// 0x82B21FE8
void ILivingEntity::DeInitModels()
{
    DestroyLivingWorldCollision();
}

/**
  \brief Moves the entity to its target transform and adds its world and skater collision bodies
         to the physics island; can show the camera distance at the spawn position.
  \param bAllowCollisionsWithWorld  Whether the world collision body may be added.
*/
// 0x82B3D308
void ILivingEntity::AddModelsToWorld(bool bAllowCollisionsWithWorld)
{
    UpdateAttributes();
    SetTransform(m_pCoreData->mTargetTransform);

    if (mpLivingWorldCollision != NULL)
    {
        eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> partTransforms;

        if (mpLivingWorldCollision->DoWorldCollisions() && bAllowCollisionsWithWorld)
        {
            partTransforms.clear();
            FillWorldCollisionPartTargetTransforms(partTransforms);
            mpLivingWorldCollision->AddWorldCollisionBodyToWorld(GetPhysicsIsland(), partTransforms);
        }

        if (mpLivingWorldCollision->DoSkaterCollisions())
        {
            partTransforms.clear();
            FillSkaterCollisionPartTargetTransforms(partTransforms);
            mpLivingWorldCollision->AddSkaterCollisionBodyToWorld(GetPhysicsIsland(), partTransforms);
        }
    }

    if (kDrawSpawnPositionText)
    {
        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        const rw::math::vpu::Vector3 cameraPosition = TheSimulation::Get().GetCameraManager().GetCamera(Camera::CameraManager::eCameraID_Game)->GetPosition();
        debugOverlay.DrawText3DPersistent(GetTargetPosition(), 2000.0f, xcore::tRGBA::kBlue, 100, "CameraDist: %f",
            static_cast<float>(rw::math::vpu::Magnitude(cameraPosition - GetTargetPosition())));
    }
}

/**
  \brief Takes the entity's world and skater collision bodies out of the physics world.
*/
// 0x82B22000
void ILivingEntity::RemoveModelsFromWorld()
{
    if (mpLivingWorldCollision != NULL)
    {
        mpLivingWorldCollision->RemoveWorldCollisionBodyFromWorld();
        mpLivingWorldCollision->RemoveSkaterCollisionBodyFromWorld();
    }
}

/**
  \brief Creates the entity's collision in a living world collision memory block.
*/
// 0x82B2E7F8
void ILivingEntity::CreateLivingWorldCollision()
{
    void *pBlock = TheSimulation::Get().GetLivingWorldManager().GetLWMemory().RequestBlock(LivingWorld::Memory::eMemStore_CollisionObjectData);
    LivingWorld::cLivingWorldCollision *pCollision = new (pBlock) LivingWorld::cLivingWorldCollision();
#line 270
    XCORE_ASSERT(pCollision != 0);
    mpLivingWorldCollision = pCollision;
}

/**
  \brief Destroys the entity's collision and gives its block back to the living world memory.
*/
// 0x82B2E8E8
void ILivingEntity::DestroyLivingWorldCollision()
{
    LivingWorld::cLivingWorldCollision *pCollision = mpLivingWorldCollision;
    if (pCollision != NULL)
    {
        mpLivingWorldCollision->~cLivingWorldCollision();
        TheSimulation::Get().GetLivingWorldManager().GetLWMemory().FreeBlock(LivingWorld::Memory::eMemStore_CollisionObjectData, pCollision);
    }
    mpLivingWorldCollision = NULL;
}

/**
  \brief Adds the transform a collision part should have one update from now: the target
         transform (lifted by the collision body shift unless the model comes from the pipe),
         moved on by the velocity over one update.
  \param partTransforms  Receives the transform.
  \param isFromPipe      Whether the collision model comes from the pipeline (no shift).
*/
// 0x82B46EC0
void ILivingEntity::FillCollisionPartTargetTransforms(eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms, bool isFromPipe)
{
    LivingWorld::cLivingWorldCollision *pCollision = mpLivingWorldCollision;
    rw::math::vpu::Matrix44Affine bodyTransform = m_pCoreData->mTargetTransform;

    if (!isFromPipe)
    {
        bodyTransform.wAxis += pCollision->GetCollisionBodyShiftAmount(bodyTransform.yAxis);
    }

    bodyTransform.wAxis += GetVelocity() * kUpdateTime;
    partTransforms.push_back(bodyTransform);
}

/**
  \brief Adds the world collision part transforms (shifted unless the hi LOD model comes from the pipe).
  \param partTransforms  Receives the transforms.
*/
// 0x82B281C8
void ILivingEntity::FillWorldCollisionPartTargetTransforms(eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms)
{
    FillCollisionPartTargetTransforms(partTransforms, mpLivingWorldCollision->GetLivingWorldModel()->IsWorldCollisionModelHiLODFromPipe());
}

/**
  \brief Adds the skater collision part transforms (shifted unless the model comes from the pipe).
  \param partTransforms  Receives the transforms.
*/
// 0x82B28230
void ILivingEntity::FillSkaterCollisionPartTargetTransforms(eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms)
{
    FillCollisionPartTargetTransforms(partTransforms, mpLivingWorldCollision->GetLivingWorldModel()->IsSkaterCollisionModelFromPipe());
}

/**
  \brief Returns one contained prop.
  \param cx  Its index, less than mNumContainedProps.
*/
// 0x82B22078
Prop *ILivingEntity::GetContainedProp(unsigned int cx)
{
    return mContainedProps[cx];
}

/**
  \brief Makes every contained prop that hands behaviours to sinks release them.
*/
// 0x82B22090
void ILivingEntity::RequestAllSinksDeRegister()
{
    if (mNumContainedProps != 0)
    {
        for (unsigned int cx = 0; cx < mNumContainedProps; ++cx)
        {
            if (mContainedProps[cx] != NULL && mContainedProps[cx]->GetBehaviourSinkCount() != 0)
            {
                mContainedProps[cx]->ForceUnRegisterOfAllSinks();
            }
        }
    }
}

/**
  \brief Gives every contained prop the entity's transform.
*/
// 0x82B22138
void ILivingEntity::UpdateContainedPropTransforms()
{
    for (unsigned int cx = 0; cx < mNumContainedProps; ++cx)
    {
        if (mContainedProps[cx] != NULL)
        {
            mContainedProps[cx]->SetTransform(GetTransform());
        }
    }
}

/**
  \brief Spawns the props the entity's attributes list as contained at the entity's transform and
         makes the entity their container.
*/
// 0x82B2E9C8
void ILivingEntity::InitContainedProps()
{
    if (kAllowContainedProps)
    {
        Attrib::Gen::livingworld_entities targetEntity(m_pCoreData->mEntityKey, 0);
        mNumContainedProps = targetEntity.Num_ContainedProp();
#line 360
        XCORE_ASSERT(mNumContainedProps < eMaxNumContainedProps);

        if (mNumContainedProps != 0)
        {
            for (unsigned int cx = 0; cx < mNumContainedProps; ++cx)
            {
                mContainedProps[cx] = NULL;
            }

            for (unsigned int cx = 0; cx < mNumContainedProps; ++cx)
            {
                const Attrib::RefSpec &containedProp = targetEntity.ContainedProp(cx);
                const rw::math::vpu::Matrix44Affine transform = GetTransform();
                mContainedProps[cx] = static_cast<Prop *>(TheSimulation::Get().GetLivingWorldManager().GetCensusMan().SpawnByType(
                    LivingWorld::eBaseEntityType_PROPTYPE, containedProp.GetCollectionKey(), transform, false, false, true, true));
#line 391
                XCORE_ASSERT(mContainedProps[cx]);
                mContainedProps[cx]->SetContainingEntity(this);
            }
        }
    }
}

/**
  \brief Whether any contained prop hands behaviours to sinks.
*/
// 0x82B221D8
bool ILivingEntity::IsSourcingPluginBehaviours()
{
    if (mNumContainedProps != 0)
    {
        for (unsigned int cx = 0; cx < mNumContainedProps; ++cx)
        {
            if (mContainedProps[cx] != NULL && mContainedProps[cx]->GetBehaviourSinkCount() != 0)
            {
                return true;
            }
        }
    }
    return false;
}

/**
  \brief Adds the entity to the list of entities to serialize.
  \param serializable  The list.
*/
// 0x82B4E0B0
void ILivingEntity::GetSerializable(eastl::fixed_vector<ILivingEntity const *,340,0,eastl::allocator> &serializable) const
{
    serializable.push_back(this);
}

/**
  \brief Asks the census to cull the entity (unless a cull is already under way).
*/
// 0x82B22278
void ILivingEntity::RequestExplicitCull()
{
    if (m_pCoreData->mCullStatus == tCoreEntityData::eCullStatus_Normal)
    {
        m_pCoreData->mCullStatus = tCoreEntityData::eCullStatus_Requested;
    }
    m_pCoreData->bAllowCull = true;
}

/**
  \brief Sets the transform the entity moves to.
  \param targetTransform  The transform; no element may be NaN.
*/
// 0x82B28298
void ILivingEntity::SetTargetTransform(const rw::math::vpu::Matrix44Affine &targetTransform)
{
    // Each row's fourth check reads element [4], which wraps to element 0 (shipped typo, kept:
    // the binary checks x twice and never w).
#line 436
    XCORE_ASSERT(! IsNaN( targetTransform.GetX()[0] ));
    XCORE_ASSERT(! IsNaN( targetTransform.GetX()[1] ));
    XCORE_ASSERT(! IsNaN( targetTransform.GetX()[2] ));
    XCORE_ASSERT(! IsNaN( targetTransform.GetX()[4] ));
    XCORE_ASSERT(! IsNaN( targetTransform.GetY()[0] ));
    XCORE_ASSERT(! IsNaN( targetTransform.GetY()[1] ));
    XCORE_ASSERT(! IsNaN( targetTransform.GetY()[2] ));
    XCORE_ASSERT(! IsNaN( targetTransform.GetY()[4] ));
    XCORE_ASSERT(! IsNaN( targetTransform.GetZ()[0] ));
    XCORE_ASSERT(! IsNaN( targetTransform.GetZ()[1] ));
    XCORE_ASSERT(! IsNaN( targetTransform.GetZ()[2] ));
    XCORE_ASSERT(! IsNaN( targetTransform.GetZ()[4] ));
    XCORE_ASSERT(! IsNaN( targetTransform.GetW()[0] ));
    XCORE_ASSERT(! IsNaN( targetTransform.GetW()[1] ));
    XCORE_ASSERT(! IsNaN( targetTransform.GetW()[2] ));
    XCORE_ASSERT(! IsNaN( targetTransform.GetW()[4] ));
    m_pCoreData->mTargetTransform = targetTransform;
}

/**
  \brief Replaces the behaviour plug-in: the old one is handed this entity in its controller's
         context and deleted.
  \param pPlugin  The new plug-in, or NULL.
*/
// 0x82B222A8
void ILivingEntity::SetBehaviourPlugin(BehaviourGraph::TransferableBehaviour *pPlugin)
{
    if (m_pPluginBehaviour != NULL)
    {
        m_pPluginBehaviour->GetController()->GetRootContext().SetEntity(this);
        delete m_pPluginBehaviour;
    }

    m_pPluginBehaviour = pPlugin;
    m_bPluginRemovalRequested = false;
}

/**
  \brief Asks for the behaviour plug-in to be removed during the state graph update.
*/
// 0x82B22320
void ILivingEntity::RequestBehaviourPluginRemovalDuringStateGraphUpdate()
{
    m_bPluginRemovalRequested = true;
}

/**
  \brief Lets the collision follow a change of simulation level.
  \param fromType  The old simulation level.
  \param toType    The new simulation level.
  \return          Always true (the switch is accepted).
*/
// 0x82B22330
bool ILivingEntity::OnLOSimFrameRateSwitch(LivingWorld::eLOSimType fromType, LivingWorld::eLOSimType toType)
{
    if (mpLivingWorldCollision != NULL)
    {
        mpLivingWorldCollision->OnLOSimFrameRateSwitch(fromType, toType, GetPhysicsIsland(), this);
    }
    return true;
}

/**
  \brief Reports the entity's new simulation level to LiveDev.
*/
// 0x82B2EC58
void ILivingEntity::OnLOSimFrameRateSwitched()
{
    TheSimulation::Get().GetLivingWorldManager().GetLiveDev().SendMsg_LOSimLevelUpdate(this);
}

/**
  \brief Accepts every change of model level of detail.
*/
// 0x82B22390
bool ILivingEntity::OnLODSwitch(LivingWorld::eLODType fromType, LivingWorld::eLODType toType)
{
    return true;
}

/**
  \brief Updates the AI graph's state graph.
  \param dT  The frame time.
*/
// 0x82B223A0
void ILivingEntity::UpdateState(const float dT)
{
    if (GetAIGraph() != NULL)
    {
        GetAIGraph()->GetHierarchicalController()->Update(dT);
    }
}

/**
  \brief Moves the entity to the debug harness cursor while it is the selected entity.
  \param dT  The frame time.
*/
// 0x82B2ED00
void ILivingEntity::PreStateGraphUpdate(const float dT)
{
    LivingWorld::LivingWorldDebugHarness &debugHarness = TheSimulation::Get().GetLivingWorldManager().GetDebugHarness();

    if (debugHarness.GetTransformMode() != LivingWorld::eTransformDebugMode_None
        && debugHarness.GetSelectedEntityID() == GetID())
    {
        const rw::math::vpu::Matrix44Affine debugHarnessTransform = debugHarness.GetTransform();
        SetTargetTransform(debugHarnessTransform);
    }
}

/**
  \brief With debug state logging, adds the current state name (and the plug-in's state while in
         the "Plugin" state) to the debug log when it changed and reports it to LiveDev; without,
         frees the log.
*/
// 0x82B536F0
void ILivingEntity::PostStateGraphUpdate()
{
    if (kEnableDebugStateLogging)
    {
        if (mDebugLog.mpDebugTextList == NULL)
        {
            mDebugLog.mpDebugTextList = new (kMemCategory_LivingWorld, "ILivingEntity::tDebugLog", EA::Allocator::MEM_PERM) tDebugLog::debugtextlist_t;
        }

        if (mDebugLog.mpDebugTextList->size() >= tDebugLog::maxLineNumber)
        {
            mDebugLog.mpDebugTextList->erase(mDebugLog.mpDebugTextList->begin());
        }

        AIGraph *pAIGraph = GetAIGraph();
        if (pAIGraph != NULL)
        {
            const StateGraph::State *pState = pAIGraph->GetHierarchicalController()->GetCurrentState();
            if (pState != NULL)
            {
                char stateName[tDebugLog::maxBufferLineSize];
                strncpy(stateName, pState->GetName(), tDebugLog::maxBufferLineSize);

                if (strcmp("Plugin", pState->GetName()) == 0 && GetBehaviourPlugin() != NULL)
                {
                    const char *pluginStateName = GetBehaviourPlugin()->GetController()->GetCurrentState()->GetName();
                    strncat(stateName, "|", 2);
                    strncat(stateName, pluginStateName, tDebugLog::maxBufferLineSize - 2 - strlen(pState->GetName()));
                }

                // Only a state different from the last logged line is added (the binary compares
                // with a copy of the last line and checks the size a second time).
                bool bStateChanged = false;
                if (mDebugLog.mpDebugTextList->size() == 0)
                {
                    mDebugLog.mpDebugTextList->push_back(tDebugLog::str_t(stateName));
                    bStateChanged = true;
                }
                else
                {
                    const tDebugLog::str_t lastLine(mDebugLog.mpDebugTextList->back());
                    if (mDebugLog.mpDebugTextList->size() == 0 || strcmp(lastLine.c_str(), stateName) != 0)
                    {
                        mDebugLog.mpDebugTextList->push_back(tDebugLog::str_t(stateName));
                        bStateChanged = true;
                    }
                }

                if (bStateChanged)
                {
                    TheSimulation::Get().GetLivingWorldManager().GetLiveDev().SendMsg_PedestrianStateChanged(this, stateName);
                }
            }
        }
    }
    else if (mDebugLog.mpDebugTextList != NULL)
    {
        delete mDebugLog.mpDebugTextList;
        mDebugLog.mpDebugTextList = NULL;
    }
}

/**
  \brief Updates the collision.
  \param dT  The frame time.
*/
// 0x82B22438
void ILivingEntity::UpdateCollisions(const float dT)
{
    if (mpLivingWorldCollision != NULL)
    {
        mpLivingWorldCollision->UpdateCollisions(dT, this);
    }
}

/**
  \brief Moves the contained props with the entity.
*/
// 0x82B22470
void ILivingEntity::PostUpdateTransform()
{
    UpdateContainedPropTransforms();
}

/**
  \brief Moves the entity to its target transform, taking the velocity from the distance moved;
         the selected entity of the debug harness follows the harness cursor (on the ground at
         the target height when forced to the ground).
  \param dT  The frame time.
*/
// 0x82B2EDF0
void ILivingEntity::UpdateTransform(const float dT)
{
    m_pCoreData->mActualVelocity = (m_pCoreData->mTargetTransform.wAxis - GetTransform().wAxis) / dT;
    SetTransform(m_pCoreData->mTargetTransform);

    LivingWorld::LivingWorldDebugHarness &debugHarness = TheSimulation::Get().GetLivingWorldManager().GetDebugHarness();
    if (debugHarness.GetSelectedEntityID() == GetID())
    {
        rw::math::vpu::Matrix44Affine debugHarnessTransform = debugHarness.GetTransform();
        if (debugHarness.GetTransformMode() == LivingWorld::eTransformDebugMode_ForceToGround)
        {
            debugHarnessTransform.wAxis.SetY(m_pCoreData->mTargetTransform.wAxis.GetY());
        }
        if (debugHarness.GetTransformMode() != LivingWorld::eTransformDebugMode_None)
        {
            SetTransform(debugHarnessTransform);
        }
    }
}

/**
  \brief Replaces the AI graph with one loaded from a file.
  \param szAIGraphFileName  The AI graph file.
*/
// 0x82B224B8
void ILivingEntity::LoadAIGraph(const char *szAIGraphFileName)
{
    delete mpAIGraph;
    mpAIGraph = NULL;
    mpAIGraph = new (kMemCategory_LivingWorld, "AIGraph", EA::Allocator::MEM_TEMP) AIGraph(this);
    mpAIGraph->GetHierarchicalController()->Load(szAIGraphFileName);
}

/**
  \brief Moves the entity's current transform to a position.
  \param pos  The position.
*/
// 0x82B2F000
void ILivingEntity::SetPosition(const rw::math::vpu::Vector3 &pos)
{
    m_pCoreData->m_transform.wAxis = pos;
    m_pCoreData->m_positionxz = rw::math::vpu::Vector2(pos.GetX(), pos.GetZ());
}

/**
  \brief Sets the entity's current transform.
  \param transform  The transform.
*/
// 0x82B2F048
void ILivingEntity::SetTransform(const rw::math::vpu::Matrix44Affine &transform)
{
    // The checks read the old transform, not the new one (shipped bug, kept).
#line 650
    XCORE_ASSERT(! IsNaN( m_pCoreData->m_transform.GetX()[0]));
    XCORE_ASSERT(! IsNaN( m_pCoreData->m_transform.GetY()[0]));
    XCORE_ASSERT(! IsNaN( m_pCoreData->m_transform.GetZ()[0]));
    m_pCoreData->m_transform = transform;
    m_pCoreData->m_positionxz = rw::math::vpu::Vector2(transform.wAxis.GetX(), transform.wAxis.GetZ());
}

/**
  \brief Draws the log's lines above a position, the oldest at the top (lines 0.1 apart, starting
         2 above the position), when kDisplayPedestrianLog is on.
  \param debugOverlay  The overlay to draw in.
  \param position      The entity's position.
  \param color         The text colour.
  \param siteDistance  The cull distance of the text.
*/
// 0x82B47078
void ILivingEntity::tDebugLog::DebugDrawLog(Debug::DebugOverlay &debugOverlay, const rw::math::vpu::Vector3 &position, xcore::tRGBA color, float siteDistance)
{
    if (mpDebugTextList != NULL && kDisplayPedestrianLog)
    {
        const rw::math::vpu::Vector3 kLineStep(0.0f, 0.1f, 0.0f);
        const rw::math::vpu::Vector3 kLogOffset(0.0f, 2.0f, 0.0f);
        rw::math::vpu::VecFloat lineIndex(0.0f);

        for (debugtextlist_t::const_iterator it = mpDebugTextList->begin(); it != mpDebugTextList->end(); ++it)
        {
            const str_t line(*it);
            // The line itself is passed as the format string (as shipped).
            debugOverlay.DrawText3D(kLogOffset + position - kLineStep * lineIndex, siteDistance, color, line.c_str());
            lineIndex += 1.0f;
        }
    }
}

} // namespace Sk8
