// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Online progression (race and trick skill): the Fesl achievement sequence, stat, achievements
/// and skill of each progression level, and the evaluation of the player's own progression.

#include "netprogression.h"

#include "net.h"
#include "netachievements.h"
#include "nettest.h"
#include "fesl/hubsingle.h"
#include "fesl/servicehub.h"
#include "fesl/achievementmanager/achievementlevel.h"
#include "fesl/achievementmanager/achievementmanager.h"

/// The achievement granted on reaching each level of a progression (none for PL_Unknown).
static const Sk8::Net::AchievementType kProgressionAchievements[2][4] = { { Sk8::Net::AT_Count, Sk8::Net::AT_AmateurRacer, Sk8::Net::AT_ProRacer, Sk8::Net::AT_IconRacer }, { Sk8::Net::AT_Count, Sk8::Net::AT_AmateurTrickster, Sk8::Net::AT_ProTrickster, Sk8::Net::AT_IconTrickster } };
/// The skill a player needs for each progression level (the same for every progression).
static const float kProgressionGrantLevels[4] = { 0.0f, 100.0f, 300.0f, 600.0f };
namespace Sk8 {
namespace Net {

typedef SingletonHolder<Network, DynamicMemorySingletonTypeTraits<Network> > TheNetwork;

/// Fesl achievement sequence id of each progression.
const char *kProgressionIds[2] = { "Race", "Trick" };
/// Fesl id of each progression level (nettest.h declares it).
const char *kProgressionLevelIds[2][4] = { { "Unknown_Race", "Amateur_Race", "Pro_Race", "Icon_Race" }, { "Unknown_Trick", "Amateur_Trick", "Pro_Trick", "Icon_Trick" } };
/// Skill stat of each progression.
const char *kProgressionStats[2] = { "SKILL_RACE", "SKILL_TRICK" };

// (Each function body starts on its line of the original file (#line), so the asserts and prints
// report the binary's lines.)

/**
  \brief The Fesl achievement sequence id of a progression.
*/
// 0x82CC7250
const char *GetProgressionId(ProgressionType type)
#line 72
{
    XCORE_ASSERT(type < PT_Count);
    return kProgressionIds[type];
}

/**
  \brief The progression whose sequence id is id (case-insensitive).
  \return  PT_Count if there is none.
*/
// 0x82CC72C0
ProgressionType GetProgressionType(const char *id)
#line 80
{
    for (int i = 0; i < PT_Count; ++i)
    {
        ProgressionType type = static_cast<ProgressionType>(i);
        if (xcore::stricmp(id, GetProgressionId(type)) == 0)
            return type;
    }

    return PT_Count;
}

/**
  \brief The Fesl id of a progression level.
*/
// 0x82CC7368
const char *GetProgressionLevelId(ProgressionType type, ProgressionLevel level)
#line 94
{
    XCORE_ASSERT(type < PT_Count);
    XCORE_ASSERT(level < PL_Count);
    return kProgressionLevelIds[type][level];
}

/**
  \brief The achievement granted on reaching a progression level (AT_Count: none).
*/
// 0x82CC7400
AchievementType GetAchievementForProgression(ProgressionType type, ProgressionLevel level)
#line 104
{
    XCORE_ASSERT(type < PT_Count);
    XCORE_ASSERT(level < PL_Count);
    return kProgressionAchievements[type][level];
}

/**
  \brief The skill stat of a progression.
*/
// 0x82CC7488
const char *GetStatForProgression(ProgressionType type)
#line 113
{
    XCORE_ASSERT(type < PT_Count);
    return kProgressionStats[type];
}

/**
  \brief The skill a player needs for a progression level.
*/
// 0x82CC74F8
float GetSkillForProgressionLevel(ProgressionType type, ProgressionLevel level)
#line 121
{
    XCORE_ASSERT(type < PT_Count);
    XCORE_ASSERT(level < PL_Count);
    return kProgressionGrantLevels[level];
}

/**
  \brief Has Fesl evaluate the player's achievement sequence of a progression (promotes the player
         when the skill stat is high enough).
*/
// 0x82CC7590
void EvaluateProgression(ProgressionType type)
#line 130
{
    Fesl::AchievementManager *achievementManager = Fesl::HubSingle::Instance()->GetAchievementManager();

    if (achievementManager != NULL)
    {
        Fesl::AchievementLevelSequence *sequence = achievementManager->GetMySequenceById(GetProgressionId(type));
        if (sequence != NULL)
        {
            sequence->Evaluate();
        }
        else
            XCORE_PRINT("Plasma", "Warning: Can't find achievement sequence %s\n", GetProgressionId(type));
    }
}

/**
  \brief Grants the achievements of every level of a progression up to the player's own that are
         not granted yet.
*/
// 0x82D04970
void EvaluateAchievements(ProgressionType type)
#line 149
{
    ProgressionLevel myLevel = GetMyProgression(type);

    for (int level = PL_Unknown; level < PL_Count; ++level)
    {
        AchievementType achievement = GetAchievementForProgression(type, static_cast<ProgressionLevel>(level));
        if (achievement != AT_Count)
        {
            bool granted = IsAchievementGranted(achievement);
            if (level <= myLevel && !granted)
                TheNetwork::Get().PostEvent(InputEvent_GrantAchievement(achievement));
        }
    }
}

/**
  \brief The progression level of a Fesl sequence level (-1: none yet).
*/
// 0x82CC7698
ProgressionLevel GetProgressionLevelFromSequenceLevel(int seqLevel)
#line 170
{
    if (seqLevel == -1)
        return PL_Unknown;
    else
        return static_cast<ProgressionLevel>(seqLevel + 1);
}

/**
  \brief The player's own level of a progression, from the Fesl achievement sequence.
  \return  PL_Unknown when there is no achievement manager, no sequence or no level yet.
*/
// 0x82CC76B8
ProgressionLevel GetMyProgression(ProgressionType type)
#line 177
{
    Fesl::AchievementManager *achievementManager = Fesl::HubSingle::Instance()->GetAchievementManager();

    if (achievementManager != NULL)
    {
        Fesl::AchievementLevelSequence *sequence = achievementManager->GetMySequenceById(GetProgressionId(type));
        if (sequence != NULL)
        {
            return GetProgressionLevelFromSequenceLevel(sequence->GetCurrentLevel());
        }
        else
            XCORE_PRINT("Plasma", "Warning: Can't find achievement sequence %s\n", GetProgressionId(type));
    }

    return PL_Unknown;
}

} // namespace Net
} // namespace Sk8
