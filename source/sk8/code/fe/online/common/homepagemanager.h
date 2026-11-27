// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The online homepage: featured skaters, top-rated photo and video.

#ifndef FE_ONLINE_COMMON_HOMEPAGEMANAGER_H
#define FE_ONLINE_COMMON_HOMEPAGEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"
#include "xcore/impl/memory.h"

#include <string.h>

namespace Sk8 {
namespace FE {

/// A skater shown on the online homepage: user ID and skater name.
struct sSkaterInfo
{
    __int64 mUserId;
    eastl::basic_string<char,eastl::allocator> mSkaterName;

    // 0x82C4B620
    sSkaterInfo(__int64 userId, eastl::basic_string<char,eastl::allocator> skaterName)
        : mUserId(userId), mSkaterName(skaterName) {}

    // 0x8383A160 (mUserId is left uninitialized)
    sSkaterInfo() {}
};

/// The online homepage the Sidekick menus show: best overall/race/trick skaters, top-rated photo and
/// video (owner and IDs) and the TV featured skater, each with a flag saying whether it is set.
class HomepageManager
{
    sSkaterInfo mBestOverallSkater;
    sSkaterInfo mBestRaceSkater;
    sSkaterInfo mBestTrickSkater;
    sSkaterInfo mTopRatedPhotoOwner;
    sSkaterInfo mTopRatedVideoOwner;
    sSkaterInfo mTVFeaturedSkater;
    bool mOverallSkaterSet;
    bool mRaceSkaterSet;
    bool mTrickSkaterSet;
    bool mTopRatedPhotoSet;
    bool mTopRatedReplaySet;
    bool mTVFeaturedSkaterSet;
    bool mIsShown;
    bool mHomepageFocusOnMenu;
    __int64 mPhotoThumbNailID;
    __int64 mPhotoID;
    __int64 mVideoThumbNailID;
    __int64 mVideoID;

public:
    HomepageManager();

    ~HomepageManager();

    // 0x82C5DEF0
    const sSkaterInfo GetBestOverallSkater()
    {
        return mBestOverallSkater;
    }

    void SetBestOverallSkater(sSkaterInfo skater);

    void SetNoBestOverallSkater();

    // 0x82C5DF30
    const sSkaterInfo GetBestRaceSkater()
    {
        return mBestRaceSkater;
    }

    void SetBestRaceSkater(sSkaterInfo skater);

    void SetNoBestRaceSkater();

    // 0x82C5DF78
    const sSkaterInfo GetBestTrickSkater()
    {
        return mBestTrickSkater;
    }

    void SetBestTrickSkater(sSkaterInfo skater);

    void SetNoBestTrickSkater();

    // 0x82C5DFC0
    const sSkaterInfo GetTopRatedPhotoOwner()
    {
        return mTopRatedPhotoOwner;
    }

    void SetTopRatedPhoto(sSkaterInfo skater, __int64 thumbnailID, __int64 photoID);

    void SetNoTopRatedPhoto();

    // 0x82C5E008
    const sSkaterInfo GetTopRatedVideoOwner()
    {
        return mTopRatedVideoOwner;
    }

    void SetTopRatedVideo(sSkaterInfo skater, __int64 thumbnailID, __int64 videoID);

    void SetNoTopRatedVideo();

    const __int64 GetPhotoThumbnailID() const;

    // 0x82C1AC88
    const __int64 GetPhotoID() const
    {
        return mPhotoID;
    }

    const __int64 GetVideoThumbnailID() const;

    // 0x82C1AC98
    const __int64 GetVideoID() const
    {
        return mVideoID;
    }

    // 0x82C5E050
    const sSkaterInfo GetTVFeaturedSkater()
    {
        return mTVFeaturedSkater;
    }

    void SetTVFeaturedSkater(sSkaterInfo skater);

    void SetNoTVFeaturedSkater();

    void Reset();

    const bool GetIsReady() const;

    // 0x82C1ACA8
    const bool GetIsShown() const
    {
        return mIsShown;
    }

    // 0x83835728
    void SetIsShown(bool flag)
    {
        mIsShown = flag;
    }

    // 0x83835740
    bool IsFocusOnMenu()
    {
        return mHomepageFocusOnMenu;
    }

    void SetFocusOnMenu(bool flag);

    void GetThumbnails();

    void Clear();
};

} // namespace FE
} // namespace Sk8

#endif // FE_ONLINE_COMMON_HOMEPAGEMANAGER_H
