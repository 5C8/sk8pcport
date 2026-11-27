// (c) Electronic Arts. All Rights Reserved.
/// \file
/// tAnimData: the hierarchy indices of the bones the living world's simulation LOD looks up.
#include "livingworldanimdata.h"

namespace Sk8 {
namespace LivingWorld {

int tAnimData::SimLODBoneLookupID[7] = { -1, -1, -1, -1, -1, -1, -1 };

/**
  \brief Looks up the pedestrian hierarchy's index of each eAnimBoneLookup bone by name.
  \param hierarchy  The pedestrian hierarchy.
*/
// 0x82AFE4F0
void tAnimData::InitSimLODBoneLookupIDs(const Anim::HierarchyData *hierarchy)
#line 17
{
    SimLODBoneLookupID[eAnimBoneLookup_Head] = hierarchy->GetBone(Util::FastString<30>("Head"));
    SimLODBoneLookupID[eAnimBoneLookup_RightForeArm] = hierarchy->GetBone(Util::FastString<30>("RightForeArm"));
    SimLODBoneLookupID[eAnimBoneLookup_RightHand] = hierarchy->GetBone(Util::FastString<30>("RightHand"));
    SimLODBoneLookupID[eAnimBoneLookup_LeftForeArm] = hierarchy->GetBone(Util::FastString<30>("LeftForeArm"));
    SimLODBoneLookupID[eAnimBoneLookup_LeftHand] = hierarchy->GetBone(Util::FastString<30>("LeftHand"));
    SimLODBoneLookupID[eAnimBoneLookup_Hips] = hierarchy->GetBone(Util::FastString<30>("Hips"));
    SimLODBoneLookupID[eAnimBoneLookup_Spine1] = hierarchy->GetBone(Util::FastString<30>("Spine1"));
}

} // namespace LivingWorld
} // namespace Sk8
