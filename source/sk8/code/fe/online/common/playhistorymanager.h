// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The online play history: the events the player took part in, as shown in the Sidekick menus.

#ifndef FE_ONLINE_COMMON_PLAYHISTORYMANAGER_H
#define FE_ONLINE_COMMON_PLAYHISTORYMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"
#include "EASTL/vector.h"
#include "xcore/impl/memory.h"

#include <string.h>

namespace Sk8 {
namespace FE {

/// One play history row: the event, its challenge type and location, the placement and the score text.
struct sPlayHistoryEntry
{
    eastl::basic_string<char,eastl::allocator> mEventName;
    eastl::basic_string<char,eastl::allocator> mChallengeType;
    eastl::basic_string<char,eastl::allocator> mLocation;
    eastl::basic_string<char,eastl::allocator> mPlacement;
    eastl::basic_string<char,eastl::allocator> mScoreString;

    // 0x82C4B310
    sPlayHistoryEntry(eastl::basic_string<char,eastl::allocator> eventName, eastl::basic_string<char,eastl::allocator> challengeType, eastl::basic_string<char,eastl::allocator> location, eastl::basic_string<char,eastl::allocator> placement, eastl::basic_string<char,eastl::allocator> score)
        : mEventName(eventName), mChallengeType(challengeType), mLocation(location), mPlacement(placement), mScoreString(score) {}

    sPlayHistoryEntry();
};

/// The play history list the Sidekick menus show (filled from the online service, see AddEntry).
class PlayHistoryManager
{
    eastl::vector<sPlayHistoryEntry,eastl::allocator> mData;
    bool mIsReady;
    bool mIsShown;

public:
    PlayHistoryManager();
    ~PlayHistoryManager();

    const sPlayHistoryEntry GetEntry(unsigned int index);
    void AddEntry(sPlayHistoryEntry entry);
    void Reset();
    void Clear();

    const bool GetIsReady() const { return mIsReady; }
    void SetIsReady(bool flag) { mIsReady = flag; }

    const bool GetIsShown() const { return mIsShown; }
    void SetIsShown(bool flag) { mIsShown = flag; }

    const int GetNumEntries() const { return mData.size(); }

    void Print();
};

} // namespace FE
} // namespace Sk8

#endif // FE_ONLINE_COMMON_PLAYHISTORYMANAGER_H
