// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The living world pedestrian animation viewer (debug).

#ifndef LIVINGWORLD_ANIMVIEWER_LIVINGWORLDANIMVIEWER_H
#define LIVINGWORLD_ANIMVIEWER_LIVINGWORLDANIMVIEWER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_list.h"
#include "EASTL/map.h"
#include "rw/math/vpu/matrix44affine.h"
#include "util/WorldPainter/layerman.h"
namespace Anim {

class cPedestrianAnim;

} // namespace Anim

namespace Sk8 {

class MotionGraph;
class Pedestrian;

namespace LivingWorld {

class cLivingWorldAnimViewerTestingEntity;

/// The debug pedestrian animation viewer: plays animations on a test entity or the spawned pedestrians
/// (each with its starting orientation), with its own timer and forced spawning.
class cLivingWorldAnimViewer
{
public:
    /// A pedestrian's state saved while the viewer runs: its starting orientation and whether it could be culled.
    struct tPedAnimViewerData
    {
        rw::math::vpu::Matrix44Affine StartingOrientation;
        bool AllowCulling;
    };

    typedef eastl::map<unsigned int,cLivingWorldAnimViewer::tPedAnimViewerData,eastl::less<unsigned int>,eastl::allocator> tAnimViewerInfoMap;
private:
    eastl::map<unsigned int,cLivingWorldAnimViewer::tPedAnimViewerData,eastl::less<unsigned int>,eastl::allocator> AnimViewerInfoMap;
    bool Running;
    bool ForceSpawnCharacters;
    bool ResetSequence;
    Sk8::MotionGraph *TestMotionGraph;
    cLivingWorldAnimViewerTestingEntity *TestEntity;
    Anim::cPedestrianAnim *TestEntityAnim;
    float TimerCount;

public:
    cLivingWorldAnimViewer();

    virtual ~cLivingWorldAnimViewer();

    void ChangeEntity(unsigned __int64 entityKey);

    // 0x82BEC570
    bool IsViewerRunning() const
    {
        return Running;
    }

    void ToggleViewer();

    // 0x82BEC580
    bool IsForceSpawnCharacters() const
    {
        return ForceSpawnCharacters;
    }

    void ToggleForceSpawnCharacters();

    void StartAnimViewer();

    void StopAnimViewer();

    bool HasViewerTimerExpired();

    void ResetViewerTimer(float time);

private:
    void SavePedestrianInfo(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrians);

public:
    // 0x82BEC590
    void ResetCurrentSequence()
    {
        ResetSequence = true;
    }

    void Update(float dT, eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrians, unsigned int &animCommandBufferSize, char *animCommandBuffer);

    void RebuildFullSkeletonAnimBuffer(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrians, unsigned int &animCommandBufferSize, char *animCommandBuffer);

    void EvaluateSimLODInfo(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrians);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_ANIMVIEWER_LIVINGWORLDANIMVIEWER_H
