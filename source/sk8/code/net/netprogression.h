// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net progression helpers: ids, stats, achievements and skill of each online progression (race, trick) and level,
/// and the functions that evaluate them through the Fesl achievement manager.

#ifndef NET_NETPROGRESSION_H
#define NET_NETPROGRESSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netmessages.h"
#include "net/netpresencecomm.h"

namespace Sk8 {
namespace Net {

const char *GetProgressionId(ProgressionType type);

ProgressionType GetProgressionType(const char *id);

const char *GetProgressionLevelId(ProgressionType type, ProgressionLevel level);

AchievementType GetAchievementForProgression(ProgressionType type, ProgressionLevel level);

const char *GetStatForProgression(ProgressionType type);

float GetSkillForProgressionLevel(ProgressionType type, ProgressionLevel level);

void EvaluateProgression(ProgressionType type);

void EvaluateAchievements(ProgressionType type);

ProgressionLevel GetProgressionLevelFromSequenceLevel(int seqLevel);

ProgressionLevel GetMyProgression(ProgressionType type);

extern const char *kProgressionIds[2];
extern const char *kProgressionStats[2];

} // namespace Net
} // namespace Sk8

#endif // NET_NETPROGRESSION_H
