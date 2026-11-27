// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "Skate" Juice script commands: music tracks, hook levels, frame rate events, memory logging,
/// heap validation and the player's AI path.

#include "juicegamescripting.h"

#include "juicehookmanager.h"
#include "skatejuiceextension.h"
#include "skatejuicemessaging.h"
#include "rw/core/filesys/directory.h"
#include "rw/core/stdc/string.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include "xcore/impl/xallocator.h"

#include <string.h>

typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;
typedef SingletonHolder<Juice::SkateJuiceExtension, DynamicMemorySingletonTypeTraits<Juice::SkateJuiceExtension> > SkateJuiceExtensionSingleton;
typedef SingletonHolder<Juice::JuiceMessaging::SkateJuiceMessaging, DynamicMemorySingletonTypeTraits<Juice::JuiceMessaging::SkateJuiceMessaging> > SkateJuiceMessagingSingleton;
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;

namespace Juice {
namespace Scripting {

/// Registers the commands with the Juice server.
// 0x82ABDBE8
JuiceGameScripting::JuiceGameScripting()
    : mMemMetricsLogId(0)
{
    AutoRegister();
}

// 0x82A93E08
JuiceGameScripting::~JuiceGameScripting()
{
}

/// Registers each command under its name, with the help text the server shows for it.
// 0x82AB9380
void JuiceGameScripting::AutoRegister() const
{
    Register(this, &JuiceGameScripting::GetNumberOfTracks, "GetNumberOfTracks", "None; numTracks (Returns number of tracks)");
    Register(this, &JuiceGameScripting::GetTrackNameFromData, "GetTrackNameFromData", "int trackIndex; Trackname (Returns the name of the track)");
    Register(this, &JuiceGameScripting::GetInGameDuration, "GetInGameDuration", "None; duration (Returns how long we have been in the backend in seconds)");
    Register(this, &JuiceGameScripting::SetHookLevelByGroup, "SetHookLevelByGroup", "int HookGroup, int HookLevel; boolSuccess (Attempts to set all hooks in the group to the given level)");
    Register(this, &JuiceGameScripting::SetHookLevelByChannel, "SetHookLevelByChannel", "int HookChannel, int HookLevel; boolSuccess (Attempts to set all hooks in the channel to the given level)");
    Register(this, &JuiceGameScripting::SetHookLevel, "SetHookLevel", "int HookGroup, int HookChannel, int HookLevel; boolSuccess (Sets the individual hook level)");
    Register(this, &JuiceGameScripting::GetNumberOfHookLevels, "GetNumberOfHookLevels", "None; numHookLevels (Returns the number of hook levels, so if its 4, then you can use 1-4)");
    Register(this, &JuiceGameScripting::GetNumberOfHookChannels, "GetNumberOfHookChannels", "None;  numHookChannels (Returns the number of hook channels, so if its 4, then you can use 0-3)");
    Register(this, &JuiceGameScripting::GetNumberOfHookGroups, "GetNumberOfHookGroups", "None; numHookGroups (Returns the number of hook groups, so if its 4, then you can use 0-3)");
    Register(this, &JuiceGameScripting::EnableFPSEvents, "EnableFPSEvents", "int enable, string Description; Set to 0 to disable, otherwise enable FPS events. Description to be logged in event hook.)");
    Register(this, &JuiceGameScripting::LogMemAvail, "LogMemAvail", "string Description; boolSuccess (Logs memory metrics into Juice DB)");
    Register(this, &JuiceGameScripting::LogCategoryStats, "LogCategoryStats", "string Description; boolSuccess (Logs memory metrics by category to the Juice DB)");
    Register(this, &JuiceGameScripting::SetPlayerToFollowPath, "SetPlayerToFollowPath", "string AiPathName; boolSuccess (Set player to follow AiPathName)");
    Register(this, &JuiceGameScripting::SetPlayerToIgnorePath, "SetPlayerToIgnorePath", "none; boolSuccess (Set player to now follow AiPath)");
    Register(this, &JuiceGameScripting::ValidateHeaps, "ValidateHeaps", "none; boolSuccess (This test slows down the game. One test per call.)");
}

// 0x82A93E20
const char *JuiceGameScripting::GetNamespaceName() const
{
    return "Skate";
}

} // namespace Scripting
} // namespace Juice

/**
  \brief Whether a directory entry is a texture file rather than a track.
  \param entry  The entry.
  \return       True when its name contains "_Textures".
*/
// 0x82A93E30
bool IsTextureEntryCheck(rw::core::filesys::DirectoryEntry &entry)
{
    const char *name = entry.GetName();
    return strstr(name, "_Textures") != NULL || strstr(name, "_Textures_def") != NULL;
}

/**
  \brief Opens the track directory: the world files, data\\world\\*.rx2.
  \param entry  The entry to open it with.
*/
// 0x82A93EB8
void GetTrackDirectory(rw::core::filesys::DirectoryEntry &entry)
{
    entry.OpenDirectory("data\\world\\", "*" ASSMANEX_ARENA_EXT);
}

namespace Juice {
namespace Scripting {

/**
  \brief Counts the tracks: the world files that are not texture files.
  \param args  No arguments.
  \return      The number of tracks.
*/
// 0x82A9B208
const int JuiceGameScripting::GetNumberOfTracks(VarArgs &args)
{
    int numTracks = 0;

    rw::core::filesys::DirectoryEntry dirEntry;
    GetTrackDirectory(dirEntry);
    while (dirEntry.IsValid())
    {
        if (!IsTextureEntryCheck(dirEntry))
            ++numTracks;
        dirEntry.GetNextFile();
    }

    return numTracks;
}

/**
  \brief Gives the name of a track.
  \param args  The track index.
  \return      The track's file name (kept in mTrackName), or "" when there is no such track.
*/
// 0x82A9B2E0
const char *JuiceGameScripting::GetTrackNameFromData(VarArgs &args)
{
    int trackIndex = -1;
    if (args.GetNumberOfRemainingArgs() >= 1)
        args.GetInt(trackIndex);

    if (trackIndex < 0)
        return "";

    rw::core::filesys::DirectoryEntry dirEntry;
    GetTrackDirectory(dirEntry);

    // The index counts every entry of the directory, texture files included (unlike
    // GetNumberOfTracks).
    for (int index = 0; dirEntry.IsValid(); ++index)
    {
        if (!IsTextureEntryCheck(dirEntry) && index == trackIndex)
        {
            rw::core::stdc::StringnCopy(mTrackName, dirEntry.GetName(), sizeof(mTrackName));
            return mTrackName;
        }
        dirEntry.GetNextFile();
    }

    return "";
}

/**
  \brief How long the game has been running.
  \param args  No arguments.
  \return      SkateJuiceExtension's game duration in seconds.
*/
// 0x82A9EFB8
const int JuiceGameScripting::GetInGameDuration(VarArgs &args)
{
    return SkateJuiceExtensionSingleton::Get().GetGameProgressedDur();
}

/**
  \brief Sets the level of one hook.
  \param args  The hook group, channel and level.
  \return      1 when it was set, 0 when an argument is missing or out of range.
*/
// 0x82A9F050
const int JuiceGameScripting::SetHookLevel(VarArgs &args)
#line 144
{
    int group = 0;
    int channel = 0;
    int level = 0;

    if (args.GetNumberOfRemainingArgs() >= 3)
    {
        args.GetInt(group);
        args.GetInt(channel);
        args.GetInt(level);

        if (group >= HookManager::JuiceGroups::kNUMGROUPS || channel >= HookManager::JuiceChannels::kNUMCHANNELS || level >= HookManager::JuiceLevels::kMAXLEVEL)
        {
            XCORE_PRINT("Juice", "Arguments out of range\n");
            return 0;
        }

        JuiceHookManagerSingleton::Get().SetHookLevel(
            static_cast<HookManager::JuiceGroups::eJuiceGroup>(group),
            static_cast<HookManager::JuiceChannels::eJuiceChannel>(channel),
            static_cast<HookManager::JuiceLevels::eJuiceLevel>(level));
        return 1;
    }
    else
    {
        XCORE_PRINT("Juice", "Not Enough Arguments for SetHookLevel\n");
        return 0;
    }
}

/**
  \brief Sets the level of every hook of a group.
  \param args  The hook group and level.
  \return      1 when it was set, 0 when an argument is missing or out of range.
*/
// 0x82A9F1B0
const int JuiceGameScripting::SetHookLevelByGroup(VarArgs &args)
#line 177
{
    int group = 0;
    int level = 0;

    if (args.GetNumberOfRemainingArgs() >= 2)
    {
        args.GetInt(group);
        args.GetInt(level);

        if (group >= HookManager::JuiceGroups::kNUMGROUPS || level >= HookManager::JuiceLevels::kMAXLEVEL)
        {
            XCORE_PRINT("Juice", "Arguments out of range\n");
            return 0;
        }

        // The arguments are a JuiceGroups and a JuiceLevels enumerator.
        JuiceHookManagerSingleton::Get().SetHookLevelsByGroup(
            static_cast<HookManager::JuiceGroups::eJuiceGroup>(group),
            static_cast<HookManager::JuiceLevels::eJuiceLevel>(level));
        return 1;
    }
    else
    {
        XCORE_PRINT("Juice", "Not Enough Arguments for SetHookLevelByGroup\n");
        return 0;
    }
}

/**
  \brief Sets the level of every hook of a channel.
  \param args  The hook channel and level.
  \return      1 when it was set, 0 when an argument is missing or out of range.
*/
// 0x82A9F2E8
const int JuiceGameScripting::SetHookLevelByChannel(VarArgs &args)
#line 208
{
    int channel = 0;
    int level = 0;

    if (args.GetNumberOfRemainingArgs() >= 2)
    {
        args.GetInt(channel);
        args.GetInt(level);

        if (channel >= HookManager::JuiceChannels::kNUMCHANNELS || level >= HookManager::JuiceLevels::kMAXLEVEL)
        {
            XCORE_PRINT("Juice", "Arguments out of range\n");
            return 0;
        }

        // The arguments are a JuiceChannels and a JuiceLevels enumerator.
        JuiceHookManagerSingleton::Get().SetHookLevelsByChannel(
            static_cast<HookManager::JuiceChannels::eJuiceChannel>(channel),
            static_cast<HookManager::JuiceLevels::eJuiceLevel>(level));
        return 1;
    }
    else
    {
        XCORE_PRINT("Juice", "Not Enough Arguments for SetHookLevelByChannel\n");
        return 0;
    }
}

// 0x82A93ED0
const int JuiceGameScripting::GetNumberOfHookGroups(VarArgs &args)
{
    return HookManager::JuiceGroups::kNUMGROUPS;
}

// 0x82A93EE0
const int JuiceGameScripting::GetNumberOfHookChannels(VarArgs &args)
{
    return HookManager::JuiceChannels::kNUMCHANNELS;
}

/// The levels are kENABLED to kLEVEL3.
// 0x82A93EF0
const int JuiceGameScripting::GetNumberOfHookLevels(VarArgs &args)
{
    return HookManager::JuiceLevels::kMAXLEVEL - 1;
}

/**
  \brief Enables or disables the frame rate events of the simulation and presentation threads.
  \param args  0 to disable them, anything else to enable them; then optionally a description that
               the event hook logs.
  \return      1.
*/
// 0x82AB5498
const int JuiceGameScripting::EnableFPSEvents(VarArgs &args)
{
    int enable = 0;
    args.GetInt(enable);

    char description[128];
    if (args.GetNumberOfRemainingArgs() > 0)
        args.GetString(description, sizeof(description));
    else
        description[0] = '\0';

    SkateJuiceMessagingSingleton::Get().SendSimMessage(JuiceMessaging::kSET_SIM_FPS_EVENTS, rw::math::vpu::GetMatrix44Affine_Zero(), description, enable);
    SkateJuiceMessagingSingleton::Get().SendPresMessage(JuiceMessaging::kSET_PRES_FPS_EVENTS, rw::math::vpu::GetMatrix44Affine_Zero(), description, enable);
    return 1;
}

/**
  \brief Logs the memory available to the Juice database, under the next memory log id.
  \param args  The description of the entry.
  \return      1.
*/
// 0x82AA6300
const int JuiceGameScripting::LogMemAvail(VarArgs &args)
{
    char description[128];
    args.GetString(description, sizeof(description));

    ++mMemMetricsLogId;
    JuiceHookManagerSingleton::Get().LogMemAvail(description, mMemMetricsLogId);
    return 1;
}

/**
  \brief Logs the memory statistics of each category to the Juice database, under the next memory
         log id.
  \param args  The description of the entry.
  \return      1.
*/
// 0x82AA63B0
const int JuiceGameScripting::LogCategoryStats(VarArgs &args)
{
    char description[128];
    args.GetString(description, sizeof(description));

    ++mMemMetricsLogId;
    JuiceHookManagerSingleton::Get().LogCategoryStats(description, mMemMetricsLogId);
    return 1;
}

/**
  \brief Checks every heap of the allocator (slow); asserts when one is corrupt.
  \param args  No arguments.
  \return      1.
*/
// 0x82A9F420
const int JuiceGameScripting::ValidateHeaps(VarArgs &args)
#line 323
{

    XCORE_ASSERT(TheXAllocator::Get().ValidateHeaps());
    return 1;
}

/**
  \brief Has the player follow an AI path.
  \param args  The path name (up to 15 characters).
  \return      What SkateJuiceMessaging::JuiceSetAiPathFollow returns.
*/
// 0x82AB5618
const int JuiceGameScripting::SetPlayerToFollowPath(VarArgs &args)
{
    char pathName[16];
    args.GetString(pathName, sizeof(pathName));
    return SkateJuiceMessagingSingleton::Get().JuiceSetAiPathFollow(pathName);
}

/**
  \brief Has the player stop following its AI path.
  \param args  No arguments.
  \return      1.
*/
// 0x82AB56A0
const int JuiceGameScripting::SetPlayerToIgnorePath(VarArgs &args)
{
    SkateJuiceMessagingSingleton::Get().JuiceSetAiPathUnFollow();
    return 1;
}

} // namespace Scripting
} // namespace Juice
