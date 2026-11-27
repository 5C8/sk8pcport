// (c) Electronic Arts. All Rights Reserved.
/// \file worldparticlemanager.cpp
/// Sk8::Particle::cWorldParticleManager: the world's steam and camera flash particle effects at the
/// waypoints near the local skater.

#include "worldparticlemanager.h"

#include "particlepresentity.h"
#include "lionrec/lionrecmanager.h"
#include "presentation/presentation.h"
#include "receffects/stateman.h"
#include "render/debugdraw.h"
#include "render/materials/gameeffects.h"
#include "render/renderman.h"
#include "render/RenderView.h"

#include <string.h>
#include <xtl.h>

#line 2
static cVarBoolRef kRenderDebugParticleActiveWaypoints("Render_Debug_Particle", "kRenderDebugParticleActiveWaypoints", "Show Active Waypoints", false, NULL);

namespace Sk8 {
namespace Particle {

typedef xcore::xhash_map<unsigned __int64, cParticlePresEntity *, 33, 0, eastl::hash<unsigned __int64>, eastl::equal_to<unsigned __int64>, 0> tParticleActiveWaypointMap;
typedef xcore::xfixed_vector<cParticlePresEntity *, 64, 33, 0, 0> tParticleEntityVector;
typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

enum
{
    kMaxSteamWaypoints = 10,    ///< Steam waypoints looked up per update.
    kMaxFlashWaypoints = 40,    ///< Camera flash waypoints looked up per update.
    kWaypointBufferSize = 52,   ///< Size of the waypoint search buffers.
};

/// No active waypoint effects.
// 0x82E446E8
#line 8
cWorldParticleManager::cWorldParticleManager()
{
    mParticleActiveWaypointMap.clear();
}

// 0x82E43378
#line 12
cWorldParticleManager::~cWorldParticleManager()
{
    mParticleActiveWaypointMap.clear();
}

/**
  \brief Starts an effect at every steam and camera flash waypoint within range of the local
         skater's board that has none yet, then updates the effects and removes those out of their
         range (all of them without a local skater).
  \param dT  Frame time.
*/
// 0x82E46EE0
#line 16
void cWorldParticleManager::Update(float dT)
{
    const AudioPresentation::SkaterData *pLocal = Presentation::Get()->GetAudioPresentation().GetLocalSkater();
    if (pLocal != NULL)
    {
        unsigned int numWaypointsFound = 0;
        pegasus::tWayPoint *pWaypointList[kWaypointBufferSize];
        float distance[kWaypointBufferSize];
        cWaypointManager &waypointManager = Presentation::Get()->GetParticlePresentation().GetWaypointManager();

        rw::math::vpu::Vector2 skaterXZ(pLocal->boardPos.GetX(), pLocal->boardPos.GetZ());
        float steamDistance = mSettings.ps_steam_distance();
        waypointManager.GetSteamWaypointsWithinRange(skaterXZ, steamDistance, kMaxSteamWaypoints, pWaypointList, distance, numWaypointsFound);
        rw::math::vpu::Matrix44Affine waypointTransform(rw::math::vpu::GetMatrix44Affine_Identity());

        for (unsigned int i = 0; i < numWaypointsFound; ++i)
        {
            pegasus::tWayPoint *pWaypoint = pWaypointList[i];

            unsigned __int64 guid = pWaypoint->m_Group.Pointer->m_uiGuidLocal;
            tParticleActiveWaypointMap::iterator particleIDIter = mParticleActiveWaypointMap.find(guid);
            if (particleIDIter == mParticleActiveWaypointMap.end())
            {
                // Steam: world smoke, alive while within twice the lookup range (plus a metre).
                waypointTransform.WAxis() = pWaypoint->m_Position;
                cParticlePresEntity *pParticleEntity = CreateParticleEntity(kParticleDef_world_smoke, waypointTransform);
                if (pParticleEntity != NULL)
                {
                    pParticleEntity->SetTimerEnable(false);
                    pParticleEntity->SetGUID(guid);
                    pParticleEntity->SetMaxDistance(steamDistance * 2.0f + 1.0f);
                    mParticleActiveWaypointMap[guid] = pParticleEntity;
                }
            }
        }

        float flashDistance = mSettings.ps_cameraflash_distance();
        waypointManager.GetFlashWaypointsWithinRange(skaterXZ, flashDistance, kMaxFlashWaypoints, pWaypointList, distance, numWaypointsFound);
        waypointTransform = rw::math::vpu::GetMatrix44Affine_Identity();

        for (unsigned int i = 0; i < numWaypointsFound; ++i)
        {
            pegasus::tWayPoint *pWaypoint = pWaypointList[i];

            unsigned __int64 guid = pWaypoint->m_Group.Pointer->m_uiGuidLocal;
            tParticleActiveWaypointMap::iterator particleIDIter = mParticleActiveWaypointMap.find(guid);
            if (particleIDIter == mParticleActiveWaypointMap.end())
            {
                // The flash waypoint's group key gives the direction the flashes face.
                unsigned __int64 groupKey = pWaypoint->m_Group.Pointer->m_AttribKey.m_InstanceKey;
                eParticleDef flashDef = kParticleDef_world_flashlights_n;
                waypointTransform.WAxis() = pWaypoint->m_Position;
                if (groupKey == waypointManager.GetEastFlashKey())
                {
                    flashDef = kParticleDef_world_flashlights_e;
                }
                else if (groupKey == waypointManager.GetWestFlashKey())
                {
                    flashDef = kParticleDef_world_flashlights_w;
                }
                else if (groupKey == waypointManager.GetSouthFlashKey())
                {
                    flashDef = kParticleDef_world_flashlights_s;
                }

                cParticlePresEntity *pParticleEntity = CreateParticleEntity(flashDef, waypointTransform);
                if (pParticleEntity != NULL)
                {
                    pParticleEntity->SetTimerEnable(false);
                    pParticleEntity->SetGUID(guid);
                    pParticleEntity->SetMaxDistance(flashDistance * 2.0f + 1.0f);
                    mParticleActiveWaypointMap[guid] = pParticleEntity;
                }
            }
        }
    }

    LionRECManager &lionManager = Presentation::Get()->GetParticlePresentation().GetLionManager();
    for (tParticleEntityVector::iterator it = mParticleEntityVector.begin(); it != mParticleEntityVector.end(); )
    {
        cParticlePresEntity *pParticleEntity = *it;

        bool outOfRange = pLocal == NULL || rw::math::vpu::MagnitudeSquared(pLocal->boardPos - pParticleEntity->GetPosition()) > pParticleEntity->GetMaxDistanceSquared();
        if (outOfRange)
        {
            pParticleEntity->DestroyFromLion(lionManager);

            mParticleActiveWaypointMap.erase(pParticleEntity->GetGUID());

            it = mParticleEntityVector.erase(it);
            delete pParticleEntity;
        }
        else
        {
            pParticleEntity->Update(lionManager, dT);
            ++it;
        }
    }
}

/**
  \brief Draws every waypoint in memory and, with kRenderDebugParticleActiveWaypoints, a red sphere
         at every active effect.
*/
// 0x82E42478
#line 116
void cWorldParticleManager::DebugDrawWaypoints()
{
    PIXBeginNamedEvent(0xFFFFFFFF, "Draw Waypoints\n");


    Presentation::Get()->GetParticlePresentation().GetWaypointManager().DebugDrawAllWaypointsInMemory();
    if (kRenderDebugParticleActiveWaypoints)
    {
        tParticleEntityVector::iterator it = mParticleEntityVector.begin();
        tParticleEntityVector::iterator itEnd = mParticleEntityVector.end();
        xcore::tRGBA colour = xcore::tRGBA::kRed;
        for (; it != itEnd; ++it)
        {
            cParticlePresEntity *pParticleEntity = *it;
            AutoDepthState depthState(States::ZTestEnable_ZWriteDisable);
            AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
            Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
            Render::Debug::WireSphere wiresphere(rw::math::vpu::Matrix44(pParticleEntity->GetTransform()), 1.0f, colour);
            wiresphere.Draw();
        }
    }

    PIXEndNamedEvent();
}

} // namespace Particle
} // namespace Sk8
