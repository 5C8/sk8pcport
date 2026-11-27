// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::WorldPresentation: the static world of the presentation (one WorldPresEntity per world model
/// instance, the sky box, and the animation time, proxy clip and traffic light shader constants).

#include "worldpresentation.h"

#include "worldpresentity.h"
#include "livingworld/rainman.h"
#include "presentation/interfaces/itimecontroller.h"
#include "presentation/presentation.h"

// (#line: the statics, profile markers, asserts and the spam report the lines of the original file.)

// CLOTH_MAX_FRAME_DELTA (frame steps beyond it do not advance the animation time smoothly) is the
// file static of skaterpresentity.cpp, first in the gamepresentation_lib unit: the binary has one copy
// (this file's own WORLD_MAX_FRAME_DELTA is never read), so this file compiles only in the unit.
#line 18
static cVarBoolRef kRenderAssertOnDupAssets("Render_Debug", "kRenderAssertOnDupAssets", "Assert on duplicate Assets", true, NULL);

static Util::PooledString szanimationTime("animationTime");
static Util::PooledString szproxyClipXZ("proxyClipXZ");
static Util::PooledString szvTrafficLightsStatus_1("vTrafficLightsStatus_1");
static Util::PooledString szvTrafficLightsStatus_2("vTrafficLightsStatus_2");

namespace Sk8 {

// 0x82E38AA0
/**
  \brief Creates the world presentation: renders into the scene view, clears the shader
         constants and registers them with the global scope (the animation time for the pixel
         and the vertex shaders, the proxy clip for the pixel shaders, the traffic light states
         for the vertex shaders).
*/
WorldPresentation::WorldPresentation()
{
    AddRenderView(&Render::RenderMan::Get()->GetRenderView(Render::eSceneView));

    m_fAnimationTime.SetX(0.0f);
    m_fAnimationTime.SetY(0.0f);
    m_fAnimationTime.SetZ(0.0f);
    m_fAnimationTime.SetW(0.0f);
    mPrevFrame = -CLOTH_MAX_FRAME_DELTA;
    mPrevDelta = 0.0f;
    m_vProxyClipXZ = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 0.0f);

    GlobalScope &globalScope = Render::GfxMan->GetGlobalScope();
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, szanimationTime, &m_fAnimationTime, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gVertexParam, szanimationTime, &m_fAnimationTime, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gPixelParam, szproxyClipXZ, &m_vProxyClipXZ, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gVertexParam, szvTrafficLightsStatus_1, &m_TrafficLightsStatus_1, 1, 0);
    globalScope.AddParam<rw::math::vpu::Vector4>(gVertexParam, szvTrafficLightsStatus_2, &m_TrafficLightsStatus_2, 1, 0);

    mSkyBox = NULL;
}

// 0x82E050D0
/**
  \brief Reports the world entities still in the render views (they should have been removed
         with RemRenderInstance or Flush) and takes them out of the views.
*/
WorldPresentation::~WorldPresentation()
{
    for (worldInstances_t::iterator it = m_WorldInstances.begin(), itEnd = m_WorldInstances.end(); it != itEnd; ++it)
    {
#line 61
        XCORE_SPAM("++ERROR++: Someone forgot to remove render instances from RenderPresentation\n");
        RmvEntityFrmRenderViews(it->second, Render::eRenderViewAll);
    }

    mSkyBox = NULL;
}

// 0x82E36458
/**
  \brief Creates the entity of a world model instance and adds it to the render views at once.
  \param pInstance  The world model instance (ignored when RenderInstanceIsGood rejects it).
*/
void WorldPresentation::AddRenderInstance(pegasus::tInstance *pInstance)
#line 70
{
    PROFILE_FUNCTION();

    if (RenderInstanceIsGood(pInstance))
    {
        WorldPresEntity *pWorldStreamBlock;
        {
#line 81
            PROFILE_SCOPE(WorldStreamBlock_New);
            pWorldStreamBlock = new (kMemCategory_Render, "WorldPresEntity", EA::Allocator::MEM_PERM) WorldPresEntity(pInstance);
#line 84
            XCORE_ASSERT_MSG(pWorldStreamBlock != NULL, "Error: Can't create WorldPresEntity, Maybe out of memory?");
            m_WorldInstances.insert(worldInstances_t::value_type(assman::cAssetID(pInstance->m_uiGuid), pWorldStreamBlock));
        }

        AddEntityToRenderViews(pWorldStreamBlock, Render::eRenderViewAll);
    }
}

// 0x82E365C0
/**
  \brief Creates the entity of a world model instance and queues it; FlushQueue adds the queued
         entities to the render views.
  \param pInstance  The world model instance (ignored when RenderInstanceIsGood rejects it).
*/
void WorldPresentation::AddRenderInstanceToQueue(pegasus::tInstance *pInstance)
{
    if (RenderInstanceIsGood(pInstance))
    {
#line 105
        PROFILE_SCOPE(WorldStreamBlock_Queue);
        WorldPresEntity *pWorldStreamBlock = new (kMemCategory_Render, "WorldPresEntity", EA::Allocator::MEM_PERM) WorldPresEntity(pInstance);
#line 108
        XCORE_ASSERT_MSG(pWorldStreamBlock != NULL, "Error: Can't create WorldPresEntity, Maybe out of memory?");
        m_QueuedWorldInstances.insert(worldInstances_t::value_type(assman::cAssetID(pInstance->m_uiGuid), pWorldStreamBlock));
    }
}

// 0x82E14D38
/**
  \brief Moves the queued entities to the world instances and adds them to the render views.
*/
void WorldPresentation::FlushQueue()
{
    for (worldInstances_t::iterator it = m_QueuedWorldInstances.begin(); it != m_QueuedWorldInstances.end(); ++it)
    {
        WorldPresEntity *pWorldStreamBlock = it->second;
        m_WorldInstances.insert(worldInstances_t::value_type(it->first, pWorldStreamBlock));
        AddEntityToRenderViews(pWorldStreamBlock, Render::eRenderViewAll);
    }

    m_QueuedWorldInstances.clear();
}

// 0x82E0C548
/**
  \brief Whether a world model instance can be added: it has a render model with meshes and its
         asset ID is neither added nor queued yet (asserted when kRenderAssertOnDupAssets is on).
  \param pInstance  The world model instance.
  \return           True when the instance can be added.
*/
bool WorldPresentation::RenderInstanceIsGood(pegasus::tInstance *pInstance)
#line 133
{
    XCORE_ASSERT_MSG(pInstance != NULL, "Error: AddWorldRenderInstance: NULL pInstance");
    if (pInstance == NULL)
        return false;

    if (pInstance->m_pRModel == NULL || pInstance->m_pRModel->m_iNumMeshes == 0)
        return false;

    assman::cAssetID assetID(pInstance->m_uiGuid);
    worldInstances_t::iterator worldInstanceIter = m_WorldInstances.find(assetID);
    worldInstances_t::iterator queuedWorldInstanceIter = m_QueuedWorldInstances.find(assetID);

    if (kRenderAssertOnDupAssets)
    {
#line 149
        XCORE_ASSERT_MSG(worldInstanceIter == m_WorldInstances.end(), "Error: AddWorldRenderInstance: Duplicate add of Instance assetID");
        XCORE_ASSERT_MSG(queuedWorldInstanceIter == m_QueuedWorldInstances.end(), "Error: AddWorldRenderInstance: Duplicate add of Instance assetID");
    }

    if (worldInstanceIter != m_WorldInstances.end())
        return false;
    return queuedWorldInstanceIter == m_QueuedWorldInstances.end();
}

// 0x82E0C700
/**
  \brief Removes the entity of a world model instance from the render views and deletes it.
  \param pInstance  The world model instance.
*/
void WorldPresentation::RemRenderInstance(pegasus::tInstance *pInstance)
#line 170
{
    PROFILE_FUNCTION();

    XCORE_ASSERT_MSG(pInstance != NULL, "Error: RemWorldRenderInstance: NULL pInstance");
    if (pInstance == NULL)
        return;

    if (pInstance->m_pRModel == NULL || pInstance->m_pRModel->m_iNumMeshes == 0)
        return;

    assman::cAssetID assetID(pInstance->m_uiGuid);
    worldInstances_t::iterator worldInstanceIter = m_WorldInstances.find(assetID);
    if (worldInstanceIter != m_WorldInstances.end())
    {
#line 188
        XCORE_ASSERT_MSG(worldInstanceIter != m_WorldInstances.end(), "Error: RemWorldRenderInstance: Instance assetID not found");

        WorldPresEntity *pWorldStreamBlock = worldInstanceIter->second;
#line 192
        XCORE_ASSERT(pWorldStreamBlock != NULL);
        RmvEntityFrmRenderViews(pWorldStreamBlock, Render::eRenderViewAll);
        delete pWorldStreamBlock;
        m_WorldInstances.erase(worldInstanceIter);
    }
}

// 0x82E0C8D0
/**
  \brief Keeps the sky box centred on the camera and advances the animation time shader
         constant by the presentation time step (in 1/60 s units of the frame count and its
         fraction; a jump of CLOTH_MAX_FRAME_DELTA frames or more is added as the frame step).
  \param dT  The frame time (unused: the time comes from the presentation's time controller).
*/
void WorldPresentation::Update(float dT)
#line 207
{
    PROFILE_FUNCTION();

    if (mSkyBox != NULL)
    {
        rw::math::vpu::Vector4 vViewPos = Render::RenderMan::Get()->GetRenderParams().vViewPos;
        vViewPos.SetW(1.0f);
        rw::math::vpu::Matrix44 matLtoW;
        matLtoW.SetIdentity();
        matLtoW.wAxis = vViewPos;
        mSkyBox->SetLocalToWorldMatrix(matLtoW);
    }

    ITimeController::TimeInfo timeInfo = Presentation::Get()->GetDataSys().GetTimeController()->GetTickCount();
    float frame = (float)timeInfo._frame;
    float timeStep = frame - mPrevFrame;
    if (timeStep < CLOTH_MAX_FRAME_DELTA && timeStep > -CLOTH_MAX_FRAME_DELTA)
    {
        timeStep = ((timeInfo._delta - mPrevDelta) + timeStep) * kUpdateTime;
        timeStep = (timeStep >= 0.0f) ? timeStep : -timeStep;
    }

    float animationTime = m_fAnimationTime.X() + timeStep;
    m_fAnimationTime.SetX(animationTime);
    mPrevFrame = frame;
    mPrevDelta = timeInfo._delta;
}

// 0x82DF1F20
void WorldPresentation::ProxyUpdate(const rw::math::vpu::Vector4 &proxyPos)
{
    m_vProxyClipXZ = proxyPos;
}

// 0x82E05258
/**
  \brief Removes every world entity from the render views and deletes it.
*/
void WorldPresentation::Flush()
{
    for (worldInstances_t::iterator it = m_WorldInstances.begin(), itEnd = m_WorldInstances.end(); it != itEnd; ++it)
    {
        RmvEntityFrmRenderViews(it->second, Render::eRenderViewAll);
        delete it->second;
    }

    m_WorldInstances.clear();
}

// 0x82DF9B38
/**
  \brief Records the traffic light states for replays: the car and pedestrian light state
         indices of the first two traffic lights, as floats.
  \param provider  The data provider recording the frame.
  \param obj_      The living world's road network.
*/
void WorldPresentation::DoSubmit(DataSystem::DataProvider *provider, const LivingWorld::RAINMan *obj_) const
#line 261
{
    XCORE_ASSERT(obj_);
    rw::math::vpu::Vector4 trafficLightStates;
    trafficLightStates.SetX((float)obj_->GetTrafficLight(0).GetCurrentState().visualLightStateIndex);
    trafficLightStates.SetY((float)obj_->GetTrafficLight(0).GetCurrentPedState().visualLightStateIndex);
    trafficLightStates.SetZ((float)obj_->GetTrafficLight(1).GetCurrentState().visualLightStateIndex);
    trafficLightStates.SetW((float)obj_->GetTrafficLight(1).GetCurrentPedState().visualLightStateIndex);
    provider->SubmitData(&trafficLightStates, sizeof(trafficLightStates), 16);
}

// 0x82E004E8
/**
  \brief Restores the traffic light shader constants from a recorded frame: the element of the
         car light's state index is 2 (lit), w is twice the pedestrian light's state index.
  \param restoredata  The recorded frames (the first one is used).
  \param percent      The position between the frames (unused).
*/
void WorldPresentation::DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent)
{
    const DataSystem::IRestoreable::RestoreData::FrameRestoreData &nextFrame = restoredata.mRestoreDataContainer[1];
    const DataSystem::IRestoreable::RestoreData::FrameRestoreData &frame = restoredata.mRestoreDataContainer[0];

    // DoSubmit submits with 16-byte alignment: the data starts at the block's first 16-byte boundary.
    const rw::math::vpu::Vector4 trafficLightStates =
        *reinterpret_cast<const rw::math::vpu::Vector4 *>((reinterpret_cast<unsigned int>(frame.pdata) + 15) & ~15u);

    const rw::math::vpu::VecFloat lit(2.0f);
    m_TrafficLightsStatus_1 = rw::math::vpu::GetVector4_Zero();
    m_TrafficLightsStatus_1.SetComponent((int)trafficLightStates.GetComponent(0), lit);
    m_TrafficLightsStatus_1.SetComponent(3, lit * trafficLightStates.GetComponent(1));
    m_TrafficLightsStatus_2 = rw::math::vpu::GetVector4_Zero();
    m_TrafficLightsStatus_2.SetComponent((int)trafficLightStates.GetComponent(2), lit);
    m_TrafficLightsStatus_2.SetComponent(3, lit * trafficLightStates.GetComponent(3));
}

} // namespace Sk8

// No PDB source line; formerly in the generator's copy of the unit file (gamepresentation_lib.cpp).
/// Maximum frame delta of the world presentation (.rdata 0x82167F9C).
static const float WORLD_MAX_FRAME_DELTA = 15.0f;
/// Comparison tolerance (.rdata 0x8216C58C).
static const float TOLERANCE = 0.00100000005f;
