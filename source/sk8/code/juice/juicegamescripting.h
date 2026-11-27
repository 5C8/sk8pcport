// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice::Scripting::JuiceGameScripting: the "Skate" script commands of the game.

#ifndef JUICE_JUICEGAMESCRIPTING_H
#define JUICE_JUICEGAMESCRIPTING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scripting/juicescripting.h"

namespace rw {
namespace core {
namespace filesys {

class DirectoryEntry;

} // namespace filesys
} // namespace core
} // namespace rw

namespace Juice {
namespace Scripting {

/// The script commands of the "Skate" namespace (GetNamespaceName): the music tracks and hooks (number of tracks, track name,
/// in game duration, hook levels by group and channel), frame rate events, memory logging (LogMemAvail, LogCategoryStats,
/// ValidateHeaps) and having the player follow or ignore an AI path.
class JuiceGameScripting : public ICommands
{
    char mTrackName[100];
    int mMemMetricsLogId;

public:
    JuiceGameScripting();

    virtual ~JuiceGameScripting();

    const int GetNumberOfTracks(VarArgs &args);

    const char *GetTrackNameFromData(VarArgs &args);

    const int GetInGameDuration(VarArgs &args);

    const int SetHookLevel(VarArgs &args);

    const int SetHookLevelByGroup(VarArgs &args);

    const int SetHookLevelByChannel(VarArgs &args);

    const int GetNumberOfHookGroups(VarArgs &args);

    const int GetNumberOfHookChannels(VarArgs &args);

    const int GetNumberOfHookLevels(VarArgs &args);

    const int EnableFPSEvents(VarArgs &args);

    const int LogMemAvail(VarArgs &args);

    const int LogCategoryStats(VarArgs &args);

    const int SetPlayerToFollowPath(VarArgs &args);

    const int SetPlayerToIgnorePath(VarArgs &args);

    const int ValidateHeaps(VarArgs &args);

protected:
    virtual void AutoRegister() const;

    virtual const char *GetNamespaceName() const;
};

} // namespace Scripting
} // namespace Juice

// True when the directory entry's name contains "_Textures".
bool IsTextureEntryCheck(rw::core::filesys::DirectoryEntry &entry);

// Opens the track directory: data\world\*.rx2.
void GetTrackDirectory(rw::core::filesys::DirectoryEntry &entry);

#endif // JUICE_JUICEGAMESCRIPTING_H
