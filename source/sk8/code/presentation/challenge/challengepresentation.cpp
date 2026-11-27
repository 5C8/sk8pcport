// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ChallengePresentation: the challenge system's presentation (its replay manager; it draws,
/// submits and restores nothing itself).

#include "challengepresentation.h"

#include "dataman/dataprovider.h"

namespace Sk8 {

// 0x82DF9A88
ChallengePresentation::ChallengePresentation()
{
}

// 0x82DF9AD8
ChallengePresentation::~ChallengePresentation()
{
}

// 0x82DF1EF0
void ChallengePresentation::Draw()
{
}

// 0x82DF1EF8
void ChallengePresentation::DoSubmit(DataSystem::DataProvider *provider, const Challenge::Sk8ChallengeSystem *obj_) const
{
}

// 0x82DF1F00
void ChallengePresentation::DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent)
{
}

} // namespace Sk8
