// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::WorldPresentation: the static world of the presentation (its model instances, sky box,
/// traffic light and animation shader constants).
#ifndef PRESENTATION_WORLD_WORLDPRESENTATION_H
#define PRESENTATION_WORLD_WORLDPRESENTATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "dataman/irestoreable.h"
#include "presentation/renderpresentation.h"

namespace DataSystem {

class DataProvider;

} // namespace DataSystem

namespace Sk8 {
namespace LivingWorld {

class RAINMan;

} // namespace LivingWorld

class WorldPresEntity;
template <typename T>
class PresentationObj;

/// Renders the world: one WorldPresEntity per world model instance (added through a queue),
/// the sky box, and the shader constants for animation time, traffic lights and the proxy clip.
class WorldPresentation : private RenderPresentation
{
    friend class PresentationObj<WorldPresentation>;
    typedef LivingWorld::RAINMan SourceObject;
    typedef eastl::hash_map<assman::cAssetID,WorldPresEntity *,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,eastl::allocator,0> worldInstances_t;
public:
    rw::math::vpu::Vector4 m_fAnimationTime;
    rw::math::vpu::Vector4 m_TrafficLightsStatus_1;
    rw::math::vpu::Vector4 m_TrafficLightsStatus_2;
    rw::math::vpu::Vector4 m_vProxyClipXZ;
private:
    eastl::hash_map<assman::cAssetID,WorldPresEntity *,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,eastl::allocator,0> m_WorldInstances;
    float mPrevFrame;
    float mPrevDelta;
    WorldPresEntity *mSkyBox;
    eastl::hash_map<assman::cAssetID,WorldPresEntity *,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,eastl::allocator,0> m_QueuedWorldInstances;

    // 0x82E48160
    unsigned int GetMaxBufferSize() const
    {
        return 16;
    }

    void DoSubmit(DataSystem::DataProvider *provider, const LivingWorld::RAINMan *obj_) const;

    void DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent);

public:
    WorldPresentation();

    virtual ~WorldPresentation();

    void AddRenderInstance(pegasus::tInstance *pInstance);

    void AddRenderInstanceToQueue(pegasus::tInstance *pInstance);

    void FlushQueue();

    void RemRenderInstance(pegasus::tInstance *pInstance);

    void Update(float dT);

    void ProxyUpdate(const rw::math::vpu::Vector4 &proxyPos);

    void Flush();

    // 0x82DF1580
    void SetSkyBox(WorldPresEntity *skyEntity)
    {
        mSkyBox = skyEntity;
    }

    // 0x82DF1590
    void RemoveSkyBox()
    {
        mSkyBox = NULL;
    }

private:
    bool RenderInstanceIsGood(pegasus::tInstance *pInstance);
};

} // namespace Sk8

#endif // PRESENTATION_WORLD_WORLDPRESENTATION_H
