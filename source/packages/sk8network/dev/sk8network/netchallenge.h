// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The online challenge table: each challenge type's name, skill and stat keys, and the stat keys
/// of the skills and overall rankings.

#ifndef NETCHALLENGE_H
#define NETCHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netmessages.h"    // ChallengeType, ChallengeSkillType, ChallengeInfo

namespace Sk8 {
namespace Net {

ChallengeType GetChallengeType(const char *challengeName);

const char *GetChallengeName(ChallengeType type);

ChallengeSkillType GetChallengeSkillType(ChallengeType type);

const char *GetChallengeOverallStatKey(ChallengeType type);

const char *GetChallengeNumStatKey(ChallengeType type);

const char *GetChallengeTopStatKey(ChallengeType type);

const char *GetSkillStatKey(ChallengeSkillType type);

const char *GetNumRankedStatKey(ChallengeSkillType type);

const char *GetNumUnrankedStatKey(ChallengeSkillType type);

const char *GetNumWinsStatKey(ChallengeSkillType type);

const char *GetOverallSkillStatKey();

const char *GetOverallWinsStatKey();

const char *GetNumSessionsStatKey();

const char *GetStreakStatKey();

extern ChallengeInfo kOnlineChallengeInfo[10];

/**
  \brief Steps a challenge type to the next one (loops over the challenge types).
  \param type  The challenge type to advance.
  \return      type, advanced.
*/
// 0x82CBE220
inline ChallengeType &operator++(ChallengeType &type)
{
    type = static_cast<ChallengeType>(type + 1);
    return type;
}

} // namespace Net
} // namespace Sk8

#endif // NETCHALLENGE_H
