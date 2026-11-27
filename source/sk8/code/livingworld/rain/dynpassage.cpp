// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::RAIN::DynPassage: a passage built at run time (lane change curve) between two pin lanes.
#include "dynpassage.h"

#include "scaffold/core/confman/consolevar.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/// Number of segments a lane change curve is debug-drawn with.
static cVarIntRef kDebugDrawLaneChangeCurveResolution("AI_RAIN", "kDebugDrawLaneChangeCurveResolution", "Lane Change Curve Resolution", 5, 2, 20, NULL);

/// Constructs an empty passage: identity curve, zero speed and parameter range, pin 0 lane 0 at both ends.
// 0x82B69598
DynPassage::DynPassage()
    : mMaxPassageSpeed(0.0f),
      mParamStartPos(0.0f),
      mParamEndPos(0.0f),
      mOriginPinIndex(0),
      mOriginLane(0),
      mDestPinIndex(0),
      mDestLane(0),
      mInitialized(false),
      mValid(false)
{
}

// 0x82B696D8
DynPassage::~DynPassage()
{
    Deinit();
}

/// Marks the passage initialized and valid.
// 0x82B5B068
void DynPassage::Init()
{
    mValid = true;
    mInitialized = true;
}

/// Resets the passage: zero speed and parameter range, no pins or lanes (-1), empty curve arc length table.
// 0x82B60C40
void DynPassage::Deinit()
{
    SetMaxPassageSpeed(rw::math::vpu::VecFloat(0.0f));
    SetParamStartPos(rw::math::vpu::VecFloat(0.0f));
    SetParamEndPos(rw::math::vpu::VecFloat(0.0f));
    SetOriginPinIndex(-1);
    SetOriginLane(-1);
    SetDestPinIndex(-1);
    SetDestLane(-1);
    mCurve.Deinit();
    SetValid(false);
    SetInitialized(false);
}

/**
  \brief Debug-draws the passage's curve.
  \param dT  Frame time.
*/
// 0x82B60D08
void DynPassage::Update(float dT)
{
    mCurve.Update(dT, kDebugDrawLaneChangeCurveResolution);
}

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8
