// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateOnlineProfile: the online flow state of a player's profile pages (home, stats, photos, videos).

#ifndef MAIN_FLOW_STATES_STATEONLINEPROFILE_H
#define MAIN_FLOW_STATES_STATEONLINEPROFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateOnlineBase.h"

namespace Sk8 {
namespace Flow {

class Manager;

} // namespace Flow

namespace Net {

class OutputEvent;

} // namespace Net

namespace Flow {

/// Shows a player's online profile on the smartphone screens: loads the profile, browses, downloads, uploads,
/// saves and deletes its shared photos and videos, and opens the gamer card; entered from the front end, the
/// messenger, the guide or a media screen.
class StateOnlineProfile : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 46,
    };

    /// Profile media pages, shared media selections and the page the profile returns to.
    enum eProfileSelections
    {
        ePS_VIDEOS = 0,
        ePS_PHOTOS = 1,
        ePS_MAX = 2,
    };

    enum eProfileMySharedMediaSelection
    {
        ePSMEDIA_NONE = 0,
        ePSMEDIA_PHOTOS = 1,
        ePSMEDIA_FOOTAGE = 2,
        ePSMEDIA_MAX = 3,
    };

    enum eProfilePreviousState
    {
        ePPS_Home = 0,
        ePPS_Stats = 1,
        ePPS_Videos = 2,
        ePPS_Photos = 3,
        ePPS_LocalPhotos = 4,
    };

    /// One media slot of the player's online profile: the uploaded blob and whether the slot is used.
    struct sSlotStatus
    {
        __int64 blobId;
        bool isUsed;

        // 0x82C242C8
        sSlotStatus()
        : isUsed(false)
        {
        }
    };

    /// The recipe, photo and video the player's profile home page shows, and whether they changed.
    struct sHomepageSlots
    {
        __int64 recipeId;
        __int64 photoId;
        __int64 videoId;
        bool isUpdated;

        // 0x82C242D8
        sHomepageSlots()
        : recipeId(0)
        , photoId(0)
        , videoId(0)
        {
        }

        // 0x82C242F8
        void Reset()
        {
            recipeId = 0;
            photoId = 0;
            videoId = 0;
            isUpdated = false;
        }
    };

private:
    bool mMessengerOpen;
    bool mGoBack;
    bool mSelectionPending;
    int mSelectedIndex;
    bool mOptionPressed;
    bool mDataReady;
    bool mOpenReplay;
    bool mNewProfile;
    bool mBrowseMedia;
    bool mDeleteMedia;
    bool mDeleteMediaComplete;
    bool mFromMessenger;
    bool mFromOTS;
    StateOnlineProfile::eProfileMySharedMediaSelection mGotoMediaSelection;
    bool mFromGuide;
    eSmartphoneScreens mCurrentScreen;
    int mSelectedSlot;
    bool mStartDownload;
    bool mStartMemCardFlow;
    __int64 mCurrentUser;
    Sk8::Net::ContentType mCurrentContentType;
    int mNumPictures;
    bool mSubstateExiting;
    bool mDoRating;
    bool mIsWaitingForData;
    eastl::vector<StateOnlineProfile::sSlotStatus,eastl::allocator> mPhotoSlots;
    eastl::vector<StateOnlineProfile::sSlotStatus,eastl::allocator> mReplaySlots;
    StateOnlineProfile::sHomepageSlots mHomepageSlots;
    Sk8::Net::Ptr<StateMessage_Memcard_Start_Flow> mpMemcardMsg;
    StateOnlineProfile::eProfilePreviousState mPreviousState;
    bool mViewGamerCard;

public:
    // 0x82C7A758
    virtual StateType GetType() const
    {
        return STATE_OnlineProfile;
    }

    virtual const char *GetName() const
    {
        return "StateOnlineProfile";
    }

    StateOnlineProfile(Manager *manager);

    bool DoProfile(__int64 userId, const char *profileName, bool fromMessenger, bool fromOTS);

    bool DoProfileFromGuide(__int64 userId, const char *profileName, bool gotoFootage, bool fromMessenger, bool gotoPhotos);

    bool DoProfileFromMedia(__int64 userId, const char *profileName, bool gotoFootage, bool fromMessenger, bool gotoPhotos);

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void OnEnterState();

    virtual void OnLeaveState();

private:
    void ProfileHome(EventType event);

    void ProfilePhotos(EventType event);

    void ProfileVideos(EventType event);

    void ProfileStats(EventType event);

    void WaitingForProfile(EventType event);

    void ViewPhotos(EventType event);

    void ViewVideos(EventType event);

    void BrowseUploadPhotos(EventType event);

    void BrowseUploadVideos(EventType event);

    void UploadingPhotoState(EventType event);

    void UploadingVideoState(EventType event);

    void DownloadingPhotoState(EventType event);

    void DownloadingVideoState(EventType event);

    void SavingPhotoState(EventType event);

    void MessengerOpenState(EventType event);

    void ExitSubStateAndTransitionToUpload();

    void Reset();

    void LoadScreen(eSmartphoneScreens screen);

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    void ShowGamerCard();
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEONLINEPROFILE_H
