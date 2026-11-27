// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The online challenge table: each challenge type's name and skill, the challenge stat keys (built
/// on first use), and the stat keys of the skill and overall rankings.

#include "netchallenge.h"

#include "netmessages.h"

#include <stdio.h>
#include <string.h>

namespace Sk8 {
namespace Net {

/// The challenges in ChallengeType order; the stat keys start empty and are built on first use.
ChallengeInfo kOnlineChallengeInfo[10] =
{
    { Challenge_SKATE, Skill_Trick, "SKATE", "", "", "" },
    { Challenge_BestTrick, Skill_Trick, "BestTrick", "", "", "" },
    { Challenge_OwnTheSpot, Skill_Trick, "OwnTheSpot", "", "", "" },
    { Challenge_Lap, Skill_Race, "Lap", "", "", "" },
    { Challenge_Gate, Skill_Race, "Gate", "", "", "" },
    { Challenge_Jam, Skill_Trick, "Jam", "", "", "" },
    { Challenge_SpotRace, Skill_Race, "SpotRace", "", "", "" },
    { Challenge_DeathRace, Skill_Race, "DeathRace", "", "", "" },
    { Challenge_LastManStanding, Skill_Trick, "LastManStanding", "", "", "" },
    { Challenge_OnlineFreeSkate, Skill_Ignore, "OnlineFreeSkate", "", "", "" }
};

/**
  \brief Looks up a challenge type by its name (case-sensitive).
  \param challengeName  The challenge's name, as in kOnlineChallengeInfo.
  \return               The challenge type, or Challenge_Invalid when no challenge has that name.
*/
// 0x833B2158
ChallengeType GetChallengeType(const char *challengeName)
{
    for (ChallengeType type = Challenge_Begin; type < Challenge_Count; ++type)
    {
        if (strcmp(challengeName, kOnlineChallengeInfo[type].name) == 0)
        {
            return kOnlineChallengeInfo[type].type;
        }
    }

    return Challenge_Invalid;
}

/**
  \brief Gets a challenge's name.
  \param type  The challenge type (below Challenge_Count).
  \return      Its name.
*/
// 0x833B21C8
// (#line: body on lines 53-56 as in the original file; the assert reports line 54.)
const char *GetChallengeName(ChallengeType type)
#line 53
{
    XCORE_ASSERT(type < Challenge_Count);
    return kOnlineChallengeInfo[type].name;
}

/**
  \brief Gets the skill a challenge ranks.
  \param type  The challenge type (below Challenge_Count).
  \return      Its skill (Skill_Ignore for free skate).
*/
// 0x833B2228
// (#line: body on lines 61-64 as in the original file; the assert reports line 62.)
ChallengeSkillType GetChallengeSkillType(ChallengeType type)
#line 61
{
    XCORE_ASSERT(type < Challenge_Count);
    return kOnlineChallengeInfo[type].skill;
}

/**
  \brief Gets the key of a challenge's overall stat, "EVENT_<type>_OVERALL".
  \param type  The challenge type (below Challenge_Count).
  \return      The key, written into the challenge's entry on the first call.
*/
// 0x833B2288
// (#line: body from line 69 as in the original file; the assert reports line 70.)
const char *GetChallengeOverallStatKey(ChallengeType type)
#line 69
{
    XCORE_ASSERT(type < Challenge_Count);
    char *key = kOnlineChallengeInfo[type].overallStatKey;
    if (key[0] == '\0')
    {
        _snprintf(key, sizeof(kOnlineChallengeInfo[type].overallStatKey), "EVENT_%d_OVERALL", type);
    }

    return key;
}

/**
  \brief Gets the key of a challenge's play count stat, "EVENT_<type>_NUM".
  \param type  The challenge type (below Challenge_Count).
  \return      The key, written into the challenge's entry on the first call.
*/
// 0x833B2300
// (#line: body from line 81 as in the original file; the assert reports line 82.)
const char *GetChallengeNumStatKey(ChallengeType type)
#line 81
{
    XCORE_ASSERT(type < Challenge_Count);
    char *key = kOnlineChallengeInfo[type].numStatKey;
    if (key[0] == '\0')
    {
        _snprintf(key, sizeof(kOnlineChallengeInfo[type].numStatKey), "EVENT_%d_NUM", type);
    }

    return key;
}

/**
  \brief Gets the key of a challenge's top score stat, "EVENT_<type>_TOP".
  \param type  The challenge type (below Challenge_Count).
  \return      The key, written into the challenge's entry on the first call.
*/
// 0x833B2378
// (#line: body from line 93 as in the original file; the assert reports line 94.)
const char *GetChallengeTopStatKey(ChallengeType type)
#line 93
{
    XCORE_ASSERT(type < Challenge_Count);
    char *key = kOnlineChallengeInfo[type].topStatKey;
    if (key[0] == '\0')
    {
        _snprintf(key, sizeof(kOnlineChallengeInfo[type].topStatKey), "EVENT_%d_TOP", type);
    }

    return key;
}

/**
  \brief Gets the key of a skill's ranking stat.
  \param type  The skill.
  \return      "SKILL_RACE" or "SKILL_TRICK"; empty for Skill_Ignore.
*/
// 0x833B23F0
const char *GetSkillStatKey(ChallengeSkillType type)
{
    switch (type)
    {
        case Skill_Trick:
            return "SKILL_TRICK";
        case Skill_Race:
            return "SKILL_RACE";
        default:
            return "";
    }
}

/**
  \brief Gets the key of a skill's ranked game count stat.
  \param type  The skill.
  \return      "NUM_RANKED_RACE" or "NUM_RANKED_TRICK"; empty for Skill_Ignore.
*/
// 0x833B2428
const char *GetNumRankedStatKey(ChallengeSkillType type)
{
    switch (type)
    {
        case Skill_Trick:
            return "NUM_RANKED_TRICK";
        case Skill_Race:
            return "NUM_RANKED_RACE";
        default:
            return "";
    }
}

/**
  \brief Gets the key of a skill's unranked game count stat.
  \param type  The skill.
  \return      "NUM_UNRANKED_RACE" or "NUM_UNRANKED_TRICK"; empty for Skill_Ignore.
*/
// 0x833B2460
const char *GetNumUnrankedStatKey(ChallengeSkillType type)
{
    switch (type)
    {
        case Skill_Trick:
            return "NUM_UNRANKED_TRICK";
        case Skill_Race:
            return "NUM_UNRANKED_RACE";
        default:
            return "";
    }
}

/**
  \brief Gets the key of a skill's win count stat.
  \param type  The skill.
  \return      "WINS_RACE" or "WINS_TRICK"; empty for Skill_Ignore.
*/
// 0x833B2498
const char *GetNumWinsStatKey(ChallengeSkillType type)
{
    switch (type)
    {
        case Skill_Trick:
            return "WINS_TRICK";
        case Skill_Race:
            return "WINS_RACE";
        default:
            return "";
    }
}

/**
  \brief Gets the key of the overall skill ranking stat.
  \return  "SKILL_OVERALL".
*/
// 0x833B24D0
const char *GetOverallSkillStatKey()
{
    return "SKILL_OVERALL";
}

/**
  \brief Gets the key of the overall win count stat.
  \return  "WINS_OVERALL".
*/
// 0x833B24E0
const char *GetOverallWinsStatKey()
{
    return "WINS_OVERALL";
}

/**
  \brief Gets the key of the session count stat.
  \return  "NUM_SESSIONS".
*/
// 0x833B24F0
const char *GetNumSessionsStatKey()
{
    return "NUM_SESSIONS";
}

/**
  \brief Gets the key of the streak stat.
  \return  "STREAK".
*/
// 0x833B2500
const char *GetStreakStatKey()
{
    return "STREAK";
}

} // namespace Net
} // namespace Sk8
