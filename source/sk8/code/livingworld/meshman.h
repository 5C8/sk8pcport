// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The living world navigation mesh manager.

#ifndef LIVINGWORLD_MESHMAN_H
#define LIVINGWORLD_MESHMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector2.h"

namespace Pathogen {

class MeshStore;
class NavRigValidator;
class Solver;
struct tNavPath;

} // namespace Pathogen

namespace Sk8 {
namespace Debug {

class DebugOverlay;

} // namespace Debug

namespace LivingWorld {
namespace RAIN {

class Road;

} // namespace RAIN

/// Owns the living world navigation mesh: the Pathogen mesh store, path solver and nav rig validator, plus
/// their debug drawing.
class MeshMan
{
public:
    static const float mDebugHeight;
private:
    Pathogen::MeshStore *mMeshStore;
    Pathogen::Solver *mPathSolver;
    Pathogen::NavRigValidator *mNavRigValidator;

public:
    static void DEBUGDRAW_ROAD(RAIN::Road &road, Sk8::Debug::DebugOverlay &overlay);

    static void DEBUGDRAW_PATH(Pathogen::tNavPath &navClient, Sk8::Debug::DebugOverlay &overlay, float yOffset);

    void PRESENTATIONSIDE_DEBUGRENDER();

    void NavMeshAnalyzer();

    void NavTileEdgeAnalyzer();

    MeshMan();

    virtual ~MeshMan();

    void PreInit(rw::math::vpu::Vector2 offset, rw::math::vpu::Vector2 width);

    void Init();

    void DeInit();

    void Update();

    void FrameBegin();

    void FrameEnd();

    // 0x82A3BE90
    Pathogen::MeshStore &GetMeshStore()
    {
        return *mMeshStore;
    }

    // 0x82B73338
    Pathogen::Solver &GetSolver()
    {
        return *mPathSolver;
    }

    // 0x82AC7438
    Pathogen::NavRigValidator &GetNavRigValidator()
    {
        return *mNavRigValidator;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_MESHMAN_H
