// (c) Electronic Arts. All Rights Reserved.

/// \file
/// OtherCollector: the score2 collector for states no other collector scores (nothing is scored there).

#include "othercollector.h"

#include "globalmetrics.h"
#include "scoreholder.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_scoring2.h"

namespace Sk8 {
namespace Score {

/**
  \brief Creates the collector bound to the skater's physics output and score holder.
*/
// 0x82F97110
OtherCollector::OtherCollector(Sk8::Physics::PhysOut *physOut, GlobalMetrics *globalMetrics, ScoreHolder *scoreHolder)
: Nursary(physOut, globalMetrics, scoreHolder)
{
    Reset();
}

// 0x82F8CC50
OtherCollector::~OtherCollector()
{
}

// 0x82F8CCA8
void OtherCollector::Reset()
{
    Nursary::Reset();
}

// 0x82F8CCC8
void OtherCollector::Enter()
{
    Nursary::Enter();
}

// 0x82F8A910
void OtherCollector::Exit(bool scoreTricksInProgress)
{
}

// 0x82F8A918
void OtherCollector::Update2_TrickAnalysis()
{
}

// 0x82F8A920
bool OtherCollector::IsActivitySequenceWorthy(bool wasInSequence) const
{
    return false;
}

// 0x82F8A930
float OtherCollector::GetLineDecrimentFraction() const
{
    return 1.0f;
}

// 0x82F8A940
float OtherCollector::GetMomentumDecrimentFraction() const
{
    return 1.0f;
}

// 0x82F8A950
void OtherCollector::FillPhysOut()
{
    mPhysOut->GetScoring2()->SetIsInState_Other(true);
}

// 0x82F8A970
void OtherCollector::DebugDraw(int textX, int &outTextY) const
{
}

} // namespace Score
} // namespace Sk8
