// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net achievements: the achievement table (Plasma award ids, Xbox 360 achievement ids and
/// points) and granting or removing an achievement through the Plasma achievement manager.

#include "netachievements.h"

#include "net/NetUtil.h"
#include "netmessages.h"
#include "fesl/achievementmanager/achievementaward.h"
#include "fesl/achievementmanager/achievementmanager.h"
#include "xcore/impl/assert.h"

#include <xtl.h>

/// Each achievement's Plasma award id, string id, Xbox 360 achievement id and gamerscore points,
/// indexed by AchievementType.
static const Sk8::Net::AchievementInfo kAchievmentInfo[44] = {
    { "Fasionista", "A_SP_FASIONISTA", 7, 5 },
    { "OnYourWay", "A_SP_ONYOURWAY", 8, 5 },
    { "TheGraduate", "A_SP_THEGRADUATE", 12, 5 },
    { "FootyEqualsFootage", "A_SP_FOOTYEQUALSFOOTAGE", 16, 5 },
    { "AfternoonFreeskater", "A_SP_AFTERNOONFREESKATER", 17, 5 },
    { "Fanboy", "A_SP_FANBOY", 24, 50 },
    { "AccessSanVanelona", "A_SP_ACCESSSANVANELONA", 26, 5 },
    { "YearsBest", "A_SP_YEARSBEST", 32, 25 },
    { "SkateroftheYear", "A_SP_SKATEROFTHEYEAR", 33, 25 },
    { "XGamesGold", "A_SP_XGAMESGOLD", 35, 20 },
    { "UrbanLegend", "A_SP_URBANLEGEND", 36, 30 },
    { "HalfwayThere", "A_SP_HALFWAYTHERE", 38, 25 },
    { "TrickedOut", "A_SP_TRICKEDOUT", 39, 25 },
    { "KeepPlaying", "A_SP_KEEPPLAYING", 40, 75 },
    { "MasterFlicker", "A_SP_MASTERFLICKER", 41, 100 },
    { "AmateurRacer", "A_MP_AMATEURRACER", 42, 10 },
    { "AmateurTrickster", "A_MP_AMATEURTRICKSTER", 43, 10 },
    { "ProRacer", "A_MP_PRORACER", 44, 30 },
    { "ProTrickster", "A_MP_PROTRICKSTER", 45, 30 },
    { "IconRacer", "A_MP_ICONRACER", 46, 100 },
    { "IconTrickster", "A_MP_ICONTRICKSTER", 47, 100 },
    { "OnlineAddict", "A_MP_ONLINEADDICT", 48, 25 },
    { "TryOnline", "A_MP_TRYONLINE", 49, 5 },
    { "Voyeur", "A_MP_VOYEUR", 50, 5 },
    { "Exhibitionist", "A_MP_EXHIBITIONIST", 51, 5 },
    { "SkatesTopModel", "A_MP_SKATESTOPMODEL", 52, 5 },
    { "SkateCelebrity", "A_MP_SKATECELEBRITY", 54, 10 },
    { "WarmingUp", "A_MP_WARMINGUP", 55, 5 },
    { "EnFuego", "A_MP_ENFUEGO", 56, 15 },
    { "EnduringIcon", "A_MP_ENDURINGICON", 57, 20 },
    { "Youreawinner", "A_MP_YOUREAWINNER", 58, 20 },
    { "HostwiththeMost", "A_MP_HOSTWITHTHEMOST", 60, 5 },
    { "KeystotheCity", "A_SP_KEYSTOTHECITY", 61, 30 },
    { "Headhunter", "A_SP_HEADHUNTER", 62, 5 },
    { "FlowAndStyle", "A_SP_FLOWANDSTYLE", 63, 5 },
    { "Rocketman", "A_SP_ROCKETMAN", 64, 5 },
    { "AmSkater", "A_SP_AMSKATER", 65, 10 },
    { "HookedUp", "A_SP_HOOKEDUP", 66, 15 },
    { "ProSkater", "A_SP_PROSKATER", 67, 20 },
    { "WithoutFootageitsFiction", "A_SP_WITHOUTFOOTAGEITSFICTION", 68, 20 },
    { "KingoftheHighway", "A_SP_KINGOFTHEHIGHWAY", 69, 20 },
    { "ContestPro", "A_SP_CONTESTPRO", 70, 20 },
    { "Photogenic", "A_SP_PHOTOGENIC", 71, 20 },
    { "Uninsurable", "A_SP_UNINSURABLE", 72, 25 }
};

namespace Sk8 {
namespace Net {

/**
  \brief The Plasma award id of an achievement.
*/
// 0x82CC6CF8
const char *GetAchievementId(AchievementType type)
{
#line 38
    XCORE_ASSERT(type < AT_Count);
    return kAchievmentInfo[type].name;
}

/**
  \brief The display name of an achievement (the binary returns the award id, not friendlyName).
*/
// 0x82CC6D70
const char *GetAchievementDisplayName(AchievementType type)
{
#line 46
    XCORE_ASSERT(type < AT_Count);
    return kAchievmentInfo[type].name;
}

/**
  \brief The achievement with a Plasma award id (case-insensitive).
  \return The achievement, AT_Invalid when no achievement has that id.
*/
// 0x82CC6DE8
AchievementType GetAchievementType(const char *name)
{
    for (int type = 0; type < AT_Count; ++type)
    {
        if (xcore::stricmp(name, GetAchievementId((AchievementType)type)) == 0)
        {
            return (AchievementType)type;
        }
    }

    return AT_Invalid;
}

/**
  \brief The Plasma award group of an achievement (all are offline awards).
*/
// 0x82CC6E88
const char *GetAchievementGroup(AchievementType type)
{
#line 69
    XCORE_ASSERT(type < AT_Count);
    return "Offline";
}

/**
  \brief The Xbox 360 achievement id of an achievement.
*/
// 0x82CC6F08
int GetAchievementPlatformId(AchievementType type)
{
#line 78
    XCORE_ASSERT(type < AT_Count);
    return kAchievmentInfo[type].platformId;
}

/**
  \brief Whether the local user has an achievement (false without an achievement manager or
         when Plasma does not know the award).
*/
// 0x82CC6F80
bool IsAchievementGranted(AchievementType type)
{
    Fesl::AchievementManager *achievementManager = GetAchievementManager();
    if (achievementManager != NULL)
    {
        Fesl::AchievementAward *award = achievementManager->GetMyAwardById(GetAchievementId(type));
        if (award != NULL)
        {
            return award->IsGranted();
        }
    }

    return false;
}

/**
  \brief Grants an achievement the local user does not have yet.
  \param type     The achievement.
  \param delayMS  How long to hold back the system's achievement notification, in milliseconds
                  (0: no delay).
  \return         Whether the award was granted.
*/
// 0x82CC7048
bool GrantAchievement(AchievementType type, unsigned int delayMS)
{
    Fesl::AchievementManager *achievementManager = GetAchievementManager();
    if (achievementManager == NULL)
    {
        return false;
    }

    Fesl::AchievementAward *award = achievementManager->GetMyAwardById(GetAchievementId(type));
    if (award == NULL || award->IsGranted())
    {
        return false;
    }

    if (delayMS != 0)
    {
        XNotifyDelayUI(delayMS);
    }
    award->Grant();
    return true;
}

/**
  \brief Removes an achievement the local user has.
  \return Whether the award was removed.
*/
// 0x82CC7158
bool RemoveAchievement(AchievementType type)
{
    Fesl::AchievementManager *achievementManager = GetAchievementManager();
    if (achievementManager == NULL)
    {
        return false;
    }

    Fesl::AchievementAward *award = achievementManager->GetMyAwardById(GetAchievementId(type));
    if (award == NULL || !award->IsGranted())
    {
        return false;
    }

    award->Remove();
    return true;
}

} // namespace Net
} // namespace Sk8
