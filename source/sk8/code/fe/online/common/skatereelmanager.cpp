// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::SkateReelManager: the skate reel's top rated, top downloaded and most recent photo and video (IDs and
/// thumbnails) and whether the media browser is open.

#include "skatereelmanager.h"

#include "fe/fe.h"

namespace Sk8 {
namespace FE {

/// The front-end manager singleton.
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;












// 0x8381F7A8
SkateReelManager::SkateReelManager()
{
    mBCMediaOpen = false;
    Clear();
}





// 0x8381F7E0
SkateReelManager::~SkateReelManager()
{
}
// 0x8381F7E8
void SkateReelManager::Reset()
{
    Clear();
}
// 0x8381F810
void SkateReelManager::Clear()
{
    mTopRatedPhotoSet = false;
    mTopRatedReplaySet = false;
    mTopDownloadedPhotoSet = false;
    mTopDownloadedReplaySet = false;
    mMostRecentPhotoSet = false;
    mMostRecentReplaySet = false;

    mTRPhotoThumbNailID = 0;
    mTRPhotoID = 0;
    mTRVideoThumbNailID = 0;
    mTRVideoID = 0;
    mTDPhotoThumbNailID = 0;
    mTDPhotoID = 0;
    mTDVideoThumbNailID = 0;
    mTDVideoID = 0;
    mMRPhotoThumbNailID = 0;
    mMRPhotoID = 0;
    mMRVideoThumbNailID = 0;
    mMRVideoID = 0;
}





// 0x8381F8F0
void SkateReelManager::SetTopRatedPhoto(__int64 thumbnailID, __int64 photoID)
{
    mTRPhotoThumbNailID = thumbnailID;
    mTRPhotoID = photoID;
    mTopRatedPhotoSet = true;
    GetThumbnails();
}
// 0x8381F948
void SkateReelManager::SetTopRatedVideo(__int64 thumbnailID, __int64 videoID)
{
    mTRVideoThumbNailID = thumbnailID;
    mTRVideoID = videoID;
    mTopRatedReplaySet = true;
    GetThumbnails();
}
// 0x8381F9A0
void SkateReelManager::SetTopDownloadedPhoto(__int64 thumbnailID, __int64 photoID)
{
    mTDPhotoThumbNailID = thumbnailID;
    mTDPhotoID = photoID;
    mTopDownloadedPhotoSet = true;
    GetThumbnails();
}
// 0x8381F9F8
void SkateReelManager::SetTopDownloadedVideo(__int64 thumbnailID, __int64 videoID)
{
    mTDVideoThumbNailID = thumbnailID;
    mTDVideoID = videoID;
    mTopDownloadedReplaySet = true;
    GetThumbnails();
}
// 0x8381FA50
void SkateReelManager::SetMostRecentPhoto(__int64 thumbnailID, __int64 photoID)
{
    mMRPhotoThumbNailID = thumbnailID;
    mMRPhotoID = photoID;
    mMostRecentPhotoSet = true;
    GetThumbnails();
}
// 0x8381FAA8
void SkateReelManager::SetMostRecentVideo(__int64 thumbnailID, __int64 videoID)
{
    mMRVideoThumbNailID = thumbnailID;
    mMRVideoID = videoID;
    mMostRecentReplaySet = true;
    GetThumbnails();
}
// 0x8381FB00
void SkateReelManager::SetNoTopRatedPhoto()
{
    mTRPhotoThumbNailID = 0;
    mTRPhotoID = 0;
    mTopRatedPhotoSet = true;

    GetThumbnails();
}
// 0x8381FB50
void SkateReelManager::SetNoTopRatedVideo()
{
    mTRVideoThumbNailID = 0;
    mTRVideoID = 0;
    mTopRatedReplaySet = true;

    GetThumbnails();
}
// 0x8381FBA0
void SkateReelManager::SetNoTopDownloadedPhoto()
{
    mTDPhotoThumbNailID = 0;
    mTDPhotoID = 0;
    mTopDownloadedPhotoSet = true;

    GetThumbnails();
}
// 0x8381FBF0
void SkateReelManager::SetNoTopDownloadedVideo()
{
    mTDVideoThumbNailID = 0;
    mTDVideoID = 0;
    mTopDownloadedReplaySet = true;

    GetThumbnails();
}
// 0x8381FC40
void SkateReelManager::SetNoMostRecentPhoto()
{
    mMRPhotoThumbNailID = 0;
    mMRPhotoID = 0;
    mMostRecentPhotoSet = true;

    GetThumbnails();
}
// 0x8381FC90
void SkateReelManager::SetNoMostRecentVideo()
{
    mMRVideoThumbNailID = 0;
    mMRVideoID = 0;
    mMostRecentReplaySet = true;

    GetThumbnails();
}
// 0x8381FCE0
void SkateReelManager::GetThumbnails()
{
    if (mTopRatedReplaySet && mTopRatedPhotoSet && mTopDownloadedReplaySet && mTopDownloadedPhotoSet && mMostRecentReplaySet && mMostRecentPhotoSet)
    {
        FrontEndPicture *fePic = TheFrontEndManager::Get().GetPicture();

        fePic->Reset();





























        // Once all six are known: their thumbnails (ID 0 = none).
        fePic->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FEOnlineJPEGTexture(mTRVideoThumbNailID));
        fePic->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FEOnlineJPEGTexture(mTRPhotoThumbNailID));
        fePic->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FEOnlineJPEGTexture(mTDVideoThumbNailID));
        fePic->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FEOnlineJPEGTexture(mTDPhotoThumbNailID));
        fePic->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FEOnlineJPEGTexture(mMRVideoThumbNailID));
        fePic->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FEOnlineJPEGTexture(mMRPhotoThumbNailID));
        fePic->Setup(6);
    }
}

} // namespace FE
} // namespace Sk8
