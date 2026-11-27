// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::RAIN::Passage: a way through an intersection (pegasus tRAINPassage), its curve and vehicles.
#include "passage.h"

#include "debug/debugoverlay.h"
#include "scaffold/core/confman/consolevar.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/// Number of points intersection passage curves are debug-drawn with.
static cVarIntRef kDebugDrawIntersectionCurveResolution("AI_RAIN", "kDebugDrawIntersectionCurveResolution", "Intersection Curve Resolution", 3, 2, 20, NULL);

/**
  \brief Wraps a pegasus passage: its curve, no vehicles, not valid until Init.
  \param pPegasusPassage  The passage.
*/
// 0x82B6E3A0
Passage::Passage(pegasus::tRAINPassage *pPegasusPassage)
    : mpPegasusPassage(pPegasusPassage),
      mCurve(&pPegasusPassage->m_Curve),
      mValid(false)
{
}

// 0x82B6B578
Passage::~Passage()
{
    Deinit();
}

/// Marks the passage valid.
// 0x82B5B058
void Passage::Init()
{
    mValid = true;
}

/// Removes every vehicle from the passage and marks it invalid.
// 0x82B69528
void Passage::Deinit()
{
    mVehicleList.clear();
    mValid = false;
}

/**
  \brief Debug-draws the passage's curve and its speed limit above the curve's midpoint.
  \param dT  Frame time.
*/
// 0x82B6B610
void Passage::Update(float dT)
{
    Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();
    mCurve.Update(dT, kDebugDrawIntersectionCurveResolution);

    // The speed limit is written one unit above the middle of the curve's end points.
    const rw::math::vpu::Vector3 up(0.0f, 1.0f, 0.0f);
    debugOverlay.DrawText3D((mCurve.CalculatePointFromArcLength(rw::math::vpu::VecFloat(0.0f)) + mCurve.CalculatePointFromArcLength(rw::math::vpu::VecFloat(mCurve.GetLength()))) * 0.5f + up,
                            100.0f, xcore::tRGBA::kOrange, ">> %f <<", GetMaxPassageSpeed());
}

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8
