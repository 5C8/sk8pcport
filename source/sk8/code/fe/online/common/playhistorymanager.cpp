// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::PlayHistoryManager: the play history rows (event, challenge type, location, placement, score) the
/// online front end shows.

#include "playhistorymanager.h"

#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

namespace Sk8 {
namespace FE {









// 0x8381EC30
PlayHistoryManager::PlayHistoryManager()
{
    Reset();
}





// 0x8381EC78
PlayHistoryManager::~PlayHistoryManager()
{
}
// 0x8381ECA0
void PlayHistoryManager::Reset()
{
    mData.clear();
    mIsReady = false;
    mIsShown = false;
}






// 0x8381ECE0
const sPlayHistoryEntry PlayHistoryManager::GetEntry(unsigned int index)
{
    XCORE_ASSERT_MSG(index < mData.size(), "PlayHistoryManager::GetPlayHistoryEntry index out of range");
    return mData[index];
}
// 0x8381ED68
void PlayHistoryManager::AddEntry(sPlayHistoryEntry entry)
{
    mData.push_back(entry);
}
// 0x8381EDA0
void PlayHistoryManager::Print()
{
    XCORE_PRINT("FE", "[ PlayHistory ]: %d entries\n", mData.size());
    for (unsigned int i = 0; i < mData.size(); ++i)
    {
        // One line per row.
        XCORE_PRINT("FE", "[ PlayHistory ]: eventName=%s, challengeType=%s, location=%s, placement=%s,score=%s \n", mData[i].mEventName.c_str(), mData[i].mChallengeType.c_str(), mData[i].mLocation.c_str(), mData[i].mPlacement.c_str(), mData[i].mScoreString.c_str());
    }
}

} // namespace FE
} // namespace Sk8
