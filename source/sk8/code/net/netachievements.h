// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net achievement functions: ids, names, groups, granted state, grant and remove.

#ifndef NET_NETACHIEVEMENTS_H
#define NET_NETACHIEVEMENTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netmessages.h"
#include "net/netachievementdefs.h"

namespace Sk8 {
namespace Net {

const char *GetAchievementId(AchievementType type);

const char *GetAchievementDisplayName(AchievementType type);

AchievementType GetAchievementType(const char *name);

const char *GetAchievementGroup(AchievementType type);

int GetAchievementPlatformId(AchievementType type);

bool IsAchievementGranted(AchievementType type);

bool GrantAchievement(AchievementType type, unsigned int delayMS);

bool RemoveAchievement(AchievementType type);

} // namespace Net
} // namespace Sk8

#endif // NET_NETACHIEVEMENTS_H
