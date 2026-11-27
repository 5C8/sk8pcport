// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::HomepageManager: what the online homepage shows (best skaters, top rated photo and video, TV featured
/// skater) and the thumbnails of the top rated photo and video.

#include "homepagemanager.h"

#include "fe/apt/aptintegration.h"
#include "fe/fe.h"
#include "net/xbox2/netutil.h"

namespace Sk8 {
namespace FE {

/// The front-end manager singleton.
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The Apt integration singleton.
typedef SingletonHolder<AptIntegration, DynamicMemorySingletonTypeTraits<AptIntegration> > TheAptIntegration;

/// String ID hash of the text shown for an entry the homepage has none for (the string itself is not known).
enum
{
    kLocIdNoEntry = 0x71DA5CF9
};




// 0x8381EED8
HomepageManager::HomepageManager()
{
    Clear();
}





// 0x8381EF48
HomepageManager::~HomepageManager()
{
}
// 0x8381EFB0
void HomepageManager::Reset()
{
    Clear();







}
// 0x8381EFD8
void HomepageManager::Clear()
{
    mOverallSkaterSet = false;
    mRaceSkaterSet = false;
    mTrickSkaterSet = false;
    mTopRatedPhotoSet = false;
    mTopRatedReplaySet = false;
    mTVFeaturedSkaterSet = false;

    mIsShown = false;
    mHomepageFocusOnMenu = true;

    mPhotoThumbNailID = 0;
    mPhotoID = 0;
    mVideoThumbNailID = 0;
    mVideoID = 0;
}






// 0x8381F070
void HomepageManager::SetBestOverallSkater(sSkaterInfo skater)
{
    mBestOverallSkater = skater;
    mOverallSkaterSet = true;
}
// 0x8381F0B8
void HomepageManager::SetBestRaceSkater(sSkaterInfo skater)
{
    mBestRaceSkater = skater;
    mRaceSkaterSet = true;
}
// 0x8381F100
void HomepageManager::SetBestTrickSkater(sSkaterInfo skater)
{
    mBestTrickSkater = skater;
    mTrickSkaterSet = true;
}
// 0x8381F148
void HomepageManager::SetTVFeaturedSkater(sSkaterInfo skater)
{
    mTVFeaturedSkater = skater;
    mTVFeaturedSkaterSet = true;
}
// 0x8381F190
void HomepageManager::SetTopRatedPhoto(sSkaterInfo skater, __int64 thumbnailID, __int64 photoID)
{
    mTopRatedPhotoOwner = skater;
    mPhotoThumbNailID = thumbnailID;
    mPhotoID = photoID;
    mTopRatedPhotoSet = true;
    GetThumbnails();
}
// 0x8381F200
void HomepageManager::SetTopRatedVideo(sSkaterInfo skater, __int64 thumbnailID, __int64 videoID)
{
    mTopRatedVideoOwner = skater;
    mVideoThumbNailID = thumbnailID;
    mVideoID = videoID;
    mTopRatedReplaySet = true;
    GetThumbnails();
}
// 0x8381F270
/// \brief Whether the three best skaters are known (set, or set to none).
const bool HomepageManager::GetIsReady() const
{








    return mOverallSkaterSet && mRaceSkaterSet && mTrickSkaterSet;
}
// 0x8381F2C0
void HomepageManager::SetFocusOnMenu(bool flag)
{
    mHomepageFocusOnMenu = flag;

    AptIntegration &aptInt = TheAptIntegration::Instance();

    if (mHomepageFocusOnMenu)
    {
        aptInt.CallFunction(eASCall_FocusHomepageMenu, true, NULL, NULL, 0);
    }
    else
    {
        aptInt.CallFunction(eASCall_FocusHomepageNews, true, NULL, NULL, 0);
    }
}
// 0x8381F348
void HomepageManager::SetNoBestOverallSkater()
{
    unsigned int loc_id = 0;
    char buffer[32];
    // The binary zeroes loc_id, stores the string ID hash and tests it: probably a localization macro's expansion.
    loc_id = kLocIdNoEntry;
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::GetPackedString(buffer, sizeof(buffer), loc_id, true);
    }

    mBestOverallSkater.mSkaterName.sprintf(buffer);
    mOverallSkaterSet = true;
}
// 0x8381F3B8
void HomepageManager::SetNoBestRaceSkater()
{
    unsigned int loc_id = 0;
    char buffer[32];

    loc_id = kLocIdNoEntry;
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::GetPackedString(buffer, sizeof(buffer), loc_id, true);
    }

    mBestRaceSkater.mSkaterName.sprintf(buffer);
    mRaceSkaterSet = true;
}
// 0x8381F428
void HomepageManager::SetNoBestTrickSkater()
{
    unsigned int loc_id = 0;
    char buffer[32];

    loc_id = kLocIdNoEntry;
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::GetPackedString(buffer, sizeof(buffer), loc_id, true);
    }

    mBestTrickSkater.mSkaterName.sprintf(buffer);
    mTrickSkaterSet = true;
}
// 0x8381F498
void HomepageManager::SetNoTopRatedPhoto()
{
    unsigned int loc_id = 0;
    char buffer[32];

    loc_id = kLocIdNoEntry;
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::GetPackedString(buffer, sizeof(buffer), loc_id, true);
    }

    mTopRatedPhotoOwner.mSkaterName.sprintf(buffer);
    mPhotoThumbNailID = 0;
    mPhotoID = 0;
    mTopRatedPhotoSet = true;

    GetThumbnails();
}
// 0x8381F528
void HomepageManager::SetNoTopRatedVideo()
{
    unsigned int loc_id = 0;
    char buffer[32];

    loc_id = kLocIdNoEntry;
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::GetPackedString(buffer, sizeof(buffer), loc_id, true);
    }

    mTopRatedVideoOwner.mSkaterName.sprintf(buffer);
    mVideoThumbNailID = 0;
    mVideoID = 0;
    mTopRatedReplaySet = true;

    GetThumbnails();
}
// 0x8381F5B8
void HomepageManager::SetNoTVFeaturedSkater()
{
    unsigned int loc_id = 0;

    loc_id = kLocIdNoEntry;
    if (loc_id != 0)
    {
        char buffer[32];
        EA::Localizer::LocalizerManager::GetPackedString(buffer, sizeof(buffer), loc_id, true);
        mTVFeaturedSkater.mSkaterName = buffer;
    }
    mTVFeaturedSkaterSet = true;
}
// 0x8381F628
void HomepageManager::GetThumbnails()
{
    if (mTopRatedReplaySet && mTopRatedPhotoSet)
    {
        FrontEndPicture *fePic = TheFrontEndManager::Get().GetPicture();

        fePic->Reset();


        // Content the user may not view gets no thumbnail (ID 0).
        if (!Sk8::Net::CanUserViewPlayerCreatedContent(Sk8::Net::Xbox2_GetUserIndex(), mTopRatedVideoOwner.mUserId))
        {



            mVideoThumbNailID = 0;
        }

        if (!Sk8::Net::CanUserViewPlayerCreatedContent(Sk8::Net::Xbox2_GetUserIndex(), mTopRatedPhotoOwner.mUserId))
        {



            mPhotoThumbNailID = 0;
        }
        fePic->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FEOnlineJPEGTexture(mVideoThumbNailID));
        fePic->AddPicture(new (kMemCategory_FE, "FEOnlineJPEGTexture", 0) FEOnlineJPEGTexture(mPhotoThumbNailID));
        fePic->Setup(2);
    }
}

} // namespace FE
} // namespace Sk8
