// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::SkateReelManager: the skate reel entries the online front end shows.

#ifndef FE_ONLINE_COMMON_SKATEREELMANAGER_H
#define FE_ONLINE_COMMON_SKATEREELMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace FE {

/// The skate reel's top rated, top downloaded and most recent photo and video (thumbnail and media IDs, each with a
/// flag saying whether it is known; ID 0 = none) and whether the media browser is open. GetThumbnails loads the six
/// thumbnails into the front end's picture once all are known.
class SkateReelManager
{
    bool mTopRatedPhotoSet;
    bool mTopRatedReplaySet;
    bool mTopDownloadedPhotoSet;
    bool mTopDownloadedReplaySet;
    bool mMostRecentPhotoSet;
    bool mMostRecentReplaySet;
    __int64 mTRPhotoThumbNailID;
    __int64 mTRPhotoID;
    __int64 mTRVideoThumbNailID;
    __int64 mTRVideoID;
    __int64 mTDPhotoThumbNailID;
    __int64 mTDPhotoID;
    __int64 mTDVideoThumbNailID;
    __int64 mTDVideoID;
    __int64 mMRPhotoThumbNailID;
    __int64 mMRPhotoID;
    __int64 mMRVideoThumbNailID;
    __int64 mMRVideoID;
    bool mBCMediaOpen;

public:
    SkateReelManager();

    ~SkateReelManager();

    void SetTopRatedPhoto(__int64 thumbnailID, __int64 photoID);

    void SetNoTopRatedPhoto();

    void SetTopRatedVideo(__int64 thumbnailID, __int64 videoID);

    void SetNoTopRatedVideo();

    void SetTopDownloadedPhoto(__int64 thumbnailID, __int64 photoID);

    void SetNoTopDownloadedPhoto();

    void SetTopDownloadedVideo(__int64 thumbnailID, __int64 videoID);

    void SetNoTopDownloadedVideo();

    void SetMostRecentPhoto(__int64 thumbnailID, __int64 photoID);

    void SetNoMostRecentPhoto();

    void SetMostRecentVideo(__int64 thumbnailID, __int64 videoID);

    void SetNoMostRecentVideo();

    const __int64 GetTopRatedPhotoThumbnailID() const;

    const __int64 GetTopRatedPhotoID() const;

    const __int64 GetTopRatedVideoThumbnailID() const;

    const __int64 GetTopRatedVideoID() const;

    const __int64 GetTopDownloadedPhotoThumbnailID() const;

    const __int64 GetTopDownloadedPhotoID() const;

    const __int64 GetTopDownloadedVideoThumbnailID() const;

    const __int64 GetTopDownloadedVideoID() const;

    const __int64 GetMostRecentPhotoThumbnailID() const;

    const __int64 GetMostRecentPhotoID() const;

    const __int64 GetMostRecentVideoThumbnailID() const;

    const __int64 GetMostRecentVideoID() const;

    void Reset();

    void GetThumbnails();

    void SetBCMediaOpen(bool bcopen)
    {
        mBCMediaOpen = bcopen;
    }

    bool GetBCMediaOpen()
    {
        return mBCMediaOpen;
    }

    void Clear();
};

} // namespace FE
} // namespace Sk8

#endif // FE_ONLINE_COMMON_SKATEREELMANAGER_H
