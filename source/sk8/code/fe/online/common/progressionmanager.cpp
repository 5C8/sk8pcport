// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::ProgressionManager: the local user's online trick and race progression levels and points.

#include "progressionmanager.h"

#include "netmessages.h"
#include "net/netprogression.h"

namespace Sk8 {
namespace FE {











// 0x8381FFB0
ProgressionManager::ProgressionManager()
{
    Reset();
}





// 0x8381FFE0
ProgressionManager::~ProgressionManager()
{
}
// 0x8381FFE8
void ProgressionManager::Reset()
{
    mTrickProgressionLevel = Sk8::Net::PL_Unknown;
    mRaceProgressionLevel = Sk8::Net::PL_Unknown;
    mCurrentTrickPoints = -1.0f;
    mCurrentRacePoints = -1.0f;
    mTrickPointsToNextLevel = -1.0f;
    mRacePointsToNextLevel = -1.0f;

}
// 0x83820058
const bool ProgressionManager::GetIsReady() const
{

    return mCurrentTrickPoints >= 0.0f && mCurrentRacePoints >= 0.0f;
}
// 0x838200B0
float ProgressionManager::GetPointsToNextRaceLevel()
{
    if (mRaceProgressionLevel >= Sk8::Net::PL_Icon)
    {
        // Icon is the top level.
        return 0.0f;
    }

    float numPointsforNextLevel = Sk8::Net::GetSkillForProgressionLevel(Sk8::Net::PT_Race, GetNextRaceLevel());

    return numPointsforNextLevel - mCurrentRacePoints;

}
// 0x83820118
float ProgressionManager::GetPointsToNextTrickLevel()
{
    if (mTrickProgressionLevel >= Sk8::Net::PL_Icon)
    {

        return 0.0f;
    }

    float numPointsforNextLevel = Sk8::Net::GetSkillForProgressionLevel(Sk8::Net::PT_Trick, GetNextTrickLevel());

    return numPointsforNextLevel - mCurrentTrickPoints;
}

} // namespace FE
} // namespace Sk8
