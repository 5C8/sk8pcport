// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The profile back end: the saved player profile (progression, settings, music player playlists,
/// photo/replay browser files, magazine covers) and its memory card load and save.

#ifndef BE_BE_PROFILE_H
#define BE_BE_PROFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be.h"
#include "be_online.h"
#include "be_unlockables.h"
#include "be/beMemoryCard/dev/include/imemcardsavable.hpp"
#include "scaffold/util/singletonholder.h"

#include <string.h>




#include "input/inputgroups.h"
#include "util/hashname.h"
#include "realmemcard/system.h"
#include "be/be_unlockables_enums.h"
#include "be/map/be_maptypes.h"
#include "AptStd/aptcxform.h"
namespace JPEG {

struct tImageBuffer;

} // namespace JPEG

namespace xcore {

class MemCategoryID;

} // namespace xcore

namespace Sk8 {
namespace BE {

/// The profile back end (42464 bytes): back-end module BE_MODULE_PROFILE and the memory card savable
/// "SKATER_PROFILE". Holds the progression data of each of the 7 profile slots, the profile data, the
/// settings, the music player and the media browser files.
class ProfileBackEnd : public IBackEndModule, public EA::Memcard::IMemcardSavable
{
public:
    /// Number of challenges whose completion and best scores the progression data keeps.
    enum
    {
        NUM_CHALLENGES = 180,
    };

    /// Hero and anti-hero progression ranks.
    enum eProgressionRank
    {
        eProgressionRank_Unknown = 0,
        eProgressionRank_Amateur = 1,
        eProgressionRank_Pro = 2,
        eProgressionRank_Icon = 3,
    };

    /// The sponsor slots (board, shoe, truck, wheel).
    enum eSponsorType
    {
        eSponsorType_Board = 0,
        eSponsorType_Shoe = 1,
        eSponsorType_Truck = 2,
        eSponsorType_Wheel = 3,
        eSponsorType_Total = 4,
    };

    /// How happy a sponsor is with the player.
    enum eSponsorHappiness
    {
        eSponsorHappiness_None = 0,
        eSponsorHappiness_Unhappy = 1,
        eSponsorHappiness_Happy = 2,
    };

    /// Where the music comes from: off, the world, or the music player playlists.
    enum eMusicMode
    {
        eMusicMode_Off = 0,
        eMusicMode_World = 1,
        eMusicMode_MusicPlayer = 2,
    };

    /// The media browser lists: own and downloaded photos and replays, and FMVs.
    enum eBrowserMode
    {
        eBrowserMode_Photos = 0,
        eBrowserMode_Replays = 1,
        eBrowserMode_Download_Photos = 2,
        eBrowserMode_Download_Replays = 3,
        eBrowserMode_FMVs = 4,
        eBrowserMode_Total = 5,
    };

    /// A magazine cover photo (8 bytes): a COVER_SIZE buffer from the BE memory category holding the
    /// JPEG image, and the size of the image in it.
    struct tMagazineCover
    {
        static const int COVER_SIZE = 76800;
        char *mCover;
        int bufferSize;

        // 0x838E4E88
        tMagazineCover()
        {
            mCover = static_cast<char *>(SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get()
                                             .GetCoreAllocator(kMemCategory_BE)
                                             .Alloc(COVER_SIZE, "BE::MagazineCover", EA::Allocator::MEM_PERM));
            bufferSize = 0;
        }

        // 0x838E5278
        ~tMagazineCover()
        {
            SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get()
                .GetCoreAllocator(kMemCategory_BE)
                .Free(mCover, 0);
        }
    };

    /// The options settings: volumes, brightness, HUD, subtitles, units and so on.
    struct tSettings
    {
        float mSFXVolume;
        float mDialogueVolume;
        float mMusicVolume;
        float mScreenBrightness;
        bool mFunMeter;
        bool mSubtitles;
        bool mMiniMap;
        bool mAutoSave;
        bool mRumble;
        bool mHUD;
        eUnitsType mUnits;
        bool mSilentSignIn;
        eVolumeMode mVolumeMode;

        // 0x838E4CD8
        tSettings()
        {
            Default();
        }

        void Default();
    };

    /// The career progression of one profile slot (2628 bytes): hero/anti-hero points and ranks,
    /// per-challenge completion and best scores, starting location and the sponsors picked.
    struct tProgressionData
    {
        enum
        {
            eSponsorshipDataLength = 32,
            eSponsorshipPathIndex = 31,
            eMaxSponsorshipNameLength = 30,
        };

        bool mInSponsorShipFlow;
        bool mGonzAdidasPromoSent;
        bool mPassedProPool;
        int mHeroPoints;
        int mAntiHeroPoints;
        ProfileBackEnd::eProgressionRank mHeroRank;
        ProfileBackEnd::eProgressionRank mAntiHeroRank;
        float mBestScores_1st[180];
        float mBestScores_2nd[180];
        float mBestScores_3rd[180];
        bool mCompletedChallenges[180];
        char mStartingLocation[128];
        char mSponsor[4][32];
        int mHeroCoverageIndex;
        int mAntiHeroCoverageIndex;
        bool mProAdidasPromoSent;

        // 0x838E4D08
        tProgressionData()
        {
            Default();
        }

        // 0x838E4D38
        void Default()
        {
            mInSponsorShipFlow = false;
            mGonzAdidasPromoSent = false;
            mPassedProPool = false;
            mHeroPoints = 0;
            mAntiHeroPoints = 0;
            mHeroRank = eProgressionRank_Unknown;
            mAntiHeroRank = eProgressionRank_Unknown;
            memset(mCompletedChallenges, 0, sizeof(mCompletedChallenges));
            memset(mBestScores_1st, 0, sizeof(mBestScores_1st));
            memset(mBestScores_2nd, 0, sizeof(mBestScores_2nd));
            memset(mBestScores_3rd, 0, sizeof(mBestScores_3rd));
            mStartingLocation[0] = 0;
            memset(mSponsor, 0, sizeof(mSponsor));
            mHeroCoverageIndex = 0;
            mAntiHeroCoverageIndex = 0;
            mProAdidasPromoSent = false;
        }
    };

    /// The profile itself: cash, names, first-time flags, sponsor status, magazine covers and the
    /// adidas promotion codes.
    struct tProfileData
    {
        int mTotalCash;
        char mProfileName[32];
        char mProfileNickName[32];
        bool mbFirstPersonalBest;
        bool mbFirstTrickPerformed;
        bool mbFirstNewSpotFound;
        bool mbFirstNoSkateZoneFound;
        ProfileBackEnd::eSponsorHappiness mSponsorStatus[4];
        char mInstalledSponsor[4][30];
        int mNewProfile;
        static const int TOTAL_COVERS = 14;
        ProfileBackEnd::tMagazineCover mCovers[14];
        char mAdidasPromoCode[2][64];

        // 0x838E4E40
        tProfileData()
        {
            Default();
        }

        // 0x838E4F18
        void Default()
        {
            mTotalCash = 325;
            mNewProfile = 1;
            mbFirstPersonalBest = true;
            mbFirstTrickPerformed = true;
            mbFirstNewSpotFound = true;
            mbFirstNoSkateZoneFound = true;

            for (int i = 0; i < eSponsorType_Total; ++i)
                mSponsorStatus[i] = eSponsorHappiness_None;
            for (int i = 0; i < eSponsorType_Total; ++i)
                mInstalledSponsor[i][0] = 0;
            for (int i = 0; i < KNUM_ADIDAS_CODE; ++i)
                mAdidasPromoCode[i][0] = 0;
        }
    };

    /// A music player playlist (436 bytes): a name and up to MAX_SONGS_IN_PLAYLISTS songs.
    struct tPlaylist
    {
        char mName[32];
        ePart_ipod mSongs[100];
        int mNumSongs;

        // 0x838E5070
        tPlaylist()
        {
            // The binary stores mNumSongs inside the loop: every playlist starts full, all IPOD_INVALID.
            for (int i = 0; i < MAX_SONGS_IN_PLAYLISTS; ++i)
            {
                mSongs[i] = IPOD_INVALID;
                mNumSongs = MAX_SONGS_IN_PLAYLISTS;
            }
        }
    };

    /// The music player: its MAX_PLAYLISTS playlists, the current one and song, mode and shuffle.
    struct tMusicPlayer
    {
        int mNumPlaylists;
        int mCurrentPlaylistId;
        int mCurrentSongIndex;
        ProfileBackEnd::eMusicMode mMusicMode;
        ProfileBackEnd::tPlaylist mPlaylists[5];
        bool mIsShuffle;

        // 0x838E5028
        tMusicPlayer()
        {
            Default();
        }

        // 0x838E50C8
        void Default()
        {
            mNumPlaylists = 5;
            mCurrentPlaylistId = 0;
            mCurrentSongIndex = 0;
            mMusicMode = eMusicMode_World;
            mIsShuffle = false;
        }
    };

    /// One media browser entry: file name, description, uploader and its online statistics.
    struct tBrowserFileHeader
    {
        char mFileName[64];
        wchar_t mFileDesc[64];
        char mUserName[64];
        int mViews;
        int mVotes;
        int mRating;
        int mDay;
        int mMonth;
        int mYear;
        bool mUsed;
    };

    static const int KMAX_ADIDASCODE_LEN = 64;
    static const int KNUM_ADIDAS_CODE = 2;
    static const int MAX_PLAYLISTS = 5;
    static const int MAX_SONGS_IN_PLAYLISTS = 100;
    static const float kInchesPerFoot;
    static const float kCentimetersPerMeter;
    static const float kCentimetersPerInch;
    static const int MAX_PROFILE_NAMELENGTH = 32;
    static const int MAX_PROFILE_NICKLENGTH = 32;
private:
    static const int kBROWSER_HEADER_STRING_LENGTH = 64;
    ProfileBackEnd::tProgressionData mProgressionData[7];
    ProfileBackEnd::tProfileData mProfileData;
    ProfileBackEnd::tSettings mSettings;
    ProfileBackEnd::tMusicPlayer mMusicPlayer;
    int mBrowserFileCounts[5];
    int mMediaStringAppendVals[5];
    static const int MAX_BROWSER_FILE_COUNT = 15;
    static const int MAX_PHOTOS_FILECOUNT = 12;
    static const int MAX_REPLAYS_FILECOUNT = 8;
    static const int MAX_DLPHOTOS_FILECOUNT = 12;
    static const int MAX_DLREPLAYS_FILECOUNT = 8;
    ProfileBackEnd::tBrowserFileHeader mBrowserFiles[5][15];
    const char *mAdidasCode;
    int mSelectedMovie;

public:
    // 0x838E4C30
    ProfileBackEnd()
        : IBackEndModule(BE_MODULE_PROFILE),
          EA::Memcard::IMemcardSavable("SKATER_PROFILE")
    {
    }

    // 0x838E5158
    virtual ~ProfileBackEnd()
    {
    }

    virtual void Init();

    virtual void Purge();

    virtual void LoadData();

    virtual void SaveData();

    virtual void DefaultData();

    void ResetProfile();

    // 0x828BBF98
    bool IsNewProfile() const
    {
        return mProfileData.mNewProfile != 0;
    }

    // 0x82BE9190
    void ClearNewProfileFlag()
    {
        mProfileData.mNewProfile = 0;
    }

    // 0x82C1AB60
    char *GetProfileName()
    {
        return mProfileData.mProfileName;
    }

    void SetProfileName(const char *name);

    char *GetProfileNickName();

    void SetProfileNickName(const char *nickname);

    void RemoveFromCash(int cash);

    void AddToCash(int cash);

    int GetTotalCash();

    // 0x82F9A218
    bool GetFirstNewSpotFound() const
    {
        return mProfileData.mbFirstNewSpotFound;
    }

    // 0x838EED60
    void SetFirstNewSpotFound(bool state)
    {
        mProfileData.mbFirstNewSpotFound = state;
    }

    // 0x83836A78
    bool GetFirstTrickPerformed() const
    {
        return mProfileData.mbFirstTrickPerformed;
    }

    // 0x83836A88
    void SetFirstTrickPerformed(bool state)
    {
        mProfileData.mbFirstTrickPerformed = state;
    }

    // 0x83836A50
    bool GetFirstPersonalBest() const
    {
        return mProfileData.mbFirstPersonalBest;
    }

    // 0x83836A60
    void SetFirstPersonalBest(bool state)
    {
        mProfileData.mbFirstPersonalBest = state;
    }

    // 0x838369F8
    bool GetFirstNoSkateZoneFound() const
    {
        return mProfileData.mbFirstNoSkateZoneFound;
    }

    // 0x83836A08
    void SetFirstNoSkateZoneFound(bool state)
    {
        mProfileData.mbFirstNoSkateZoneFound = state;
    }

    void SetSponsorStatus(ProfileBackEnd::eSponsorType st, int status);

    ProfileBackEnd::eSponsorHappiness GetSponsorStatus(ProfileBackEnd::eSponsorType st) const;

    void SetInstalledSponsor(ProfileBackEnd::eSponsorType st, const char *sponsorOfPart);

    const char *GetInstalledSponsor(ProfileBackEnd::eSponsorType st) const;

    int GetHeroPoints();

    int GetAntiHeroPoints();

    void SetHeroPoints(int points);

    void SetAntiHeroPoints(int points);

    bool IsGonzAdidasPromoSent();

    bool IsProAdidasPromoSent();

    bool IsInSponsorShipFlow();

    void SetInSponsorShipFlow(bool state);

    void MarkGonzAdidasPromoSent();

    void MarkProAdidasPromoSent();

    bool IsChallengeCompleted(int index);

    void MarkChallengeCompleted(int index, bool val);

    void SetBestScores(int index, float s_1st, float s_2nd, float s_3rd);

    void GetBestScores(int index, float &s_1st, float &s_2nd, float &s_3rd);

    ProfileBackEnd::eProgressionRank GetHeroRank();

    ProfileBackEnd::eProgressionRank GetAntiHeroRank();

    void SetHeroRank(ProfileBackEnd::eProgressionRank rank);

    void SetAntiHeroRank(ProfileBackEnd::eProgressionRank rank);

    bool HasPassedProPool();

    void SetPassedProPool(bool val);

    void ClearTutorialProgression();

    void SetStartingLocation(const char *location);

    const char *GetStartingLocation() const;

    bool IsSponsorPicked(ProfileBackEnd::eSponsorType type) const;

    void SetSponsor(ProfileBackEnd::eSponsorType type, const char *sponsor);

    void SetSponsorPath(ProfileBackEnd::eSponsorType type, eMapProgCategory path);

    const char *GetSponsor(ProfileBackEnd::eSponsorType type) const;

    eMapProgCategory GetSponsorPath(ProfileBackEnd::eSponsorType type) const;

    int GetHeroCoverageIndex() const;

    int GetAntiHeroCoverageIndex() const;

    void IncrementHeroCoverageIndex();

    void IncrementAntiHeroCoverageIndex();

    // 0x838EE3F0
    void SetSFXVolume(float v)
    {
        mSettings.mSFXVolume = v;
    }

    // 0x828BBFB8
    float GetSFXVolume() const
    {
        return mSettings.mSFXVolume;
    }

    // 0x838EE408
    void SetDialogueVolume(float v)
    {
        mSettings.mDialogueVolume = v;
    }

    // 0x829072C8
    float GetDialogueVolume() const
    {
        return mSettings.mDialogueVolume;
    }

    // 0x83835140
    void SetMusicVolume(float v)
    {
        mSettings.mMusicVolume = v;
    }

    // 0x828BBFC8
    float GetMusicVolume() const
    {
        return mSettings.mMusicVolume;
    }

    // 0x838EE420
    void SetScreenBrightness(float sb)
    {
        mSettings.mScreenBrightness = sb;
    }

    // 0x82A93F50
    float GetScreenBrightness() const
    {
        return mSettings.mScreenBrightness;
    }

    // 0x838EE330
    void SetSubtitles(bool flag)
    {
        mSettings.mSubtitles = flag;
    }

    // 0x82A93F60
    bool GetSubtitles() const
    {
        return mSettings.mSubtitles;
    }

    // 0x838EE438
    void SetMiniMap(bool flag)
    {
        mSettings.mMiniMap = flag;
    }

    // 0x82A93F70
    bool GetMiniMap() const
    {
        return mSettings.mMiniMap;
    }

    // 0x838EE450
    void SetHUD(bool flag)
    {
        mSettings.mHUD = flag;
    }

    // 0x82A93F80
    bool GetHUD() const
    {
        return mSettings.mHUD;
    }

    void SetAutoSave(bool flag);

    bool GetAutoSave() const;

    // 0x838EE348
    void SetRumble(bool flag)
    {
        mSettings.mRumble = flag;
    }

    // 0x82A93F90
    bool GetRumble() const
    {
        return mSettings.mRumble;
    }

    // 0x838EE360
    void SetUnits(eUnitsType flag)
    {
        mSettings.mUnits = flag;
    }

    // 0x82A93FA0
    eUnitsType GetUnits() const
    {
        return mSettings.mUnits;
    }

    // 0x838EE378
    void SetSilentSignIn(bool flag)
    {
        mSettings.mSilentSignIn = flag;
    }

    // 0x82A93FB0
    bool GetSilentSignIn()
    {
        return mSettings.mSilentSignIn;
    }

    void SetVolumeMode(eVolumeMode);

    // 0x829072D8
    eVolumeMode GetVolumeMode() const
    {
        return mSettings.mVolumeMode;
    }

    // 0x838EE390
    void SetFunMeter(bool flag)
    {
        mSettings.mFunMeter = flag;
    }

    // 0x82E84370
    bool GetFunMeter()
    {
        return mSettings.mFunMeter;
    }

    float GetDistanceValue(float) const;

    float GetPreciseDistanceValue(float) const;

    static void SetProfileNameCallback(int screenId, const char *buffer);

    // 0x83835110
    int GetNumPlaylists() const
    {
        return mMusicPlayer.mNumPlaylists;
    }

    ePart_ipod *GetPlaylist(int playlistId);

    void SetPlaylist(int playlistId, int index, ePart_ipod songId);

    ProfileBackEnd::eMusicMode GetMusicMode() const;

    void SetMusicMode(ProfileBackEnd::eMusicMode musicMode);

    // 0x83835130
    int GetCurrentPlaylist() const
    {
        return mMusicPlayer.mCurrentPlaylistId;
    }

    void SetCurrentPlaylist(int playlistId);

    int GetNumSongsInPlaylist(int playlistId) const;

    void SetNumSongsInPlaylist(int playlistId, int numSongs);

    // 0x838373F0
    bool GetIsPlaylistShuffle() const
    {
        return mMusicPlayer.mIsShuffle;
    }

    // 0x83837400
    void SetIsPlaylistShuffle(bool bIsShuffle)
    {
        mMusicPlayer.mIsShuffle = bIsShuffle;
    }

    // 0x838373C8
    int GetCurrentSongIndex() const
    {
        return mMusicPlayer.mCurrentSongIndex;
    }

    // 0x838373B0
    void SetCurrentSongIndex(int songIndex)
    {
        mMusicPlayer.mCurrentSongIndex = songIndex;
    }

    char *GetGonzAdidasCode();

    void SetGonzAdidasCode(const char *code);

    char *GetProAdidasCode();

    void SetProAdidasCode(const char *code);

    void AddBrowserFile(ProfileBackEnd::eBrowserMode mode, char *fileName, wchar_t *fileDesc, char *userName, int views, int votes, int rating, int day, int month, int year);

    void ClearBrowserFilesPerMode(ProfileBackEnd::eBrowserMode mode);

    void RemoveBrowserFile(ProfileBackEnd::eBrowserMode mode, int index);

    // 0x82C1AB70
    int GetBrowserFileCount(ProfileBackEnd::eBrowserMode mode) const
    {
        return mBrowserFileCounts[mode];
    }

    int GetMaxBrowserFileCount(ProfileBackEnd::eBrowserMode mode) const;

    int GetMediaStringAppendVal(ProfileBackEnd::eBrowserMode) const;

    // 0x82C1AB88
    void AddMediaStringAppendsVal(ProfileBackEnd::eBrowserMode mode)
    {
        ++mMediaStringAppendVals[mode];
    }

    void SetMediaStringAppendsVal(ProfileBackEnd::eBrowserMode mode, int newVal);

    // 0x82C1ABA8
    char *GetBrowserFileName(ProfileBackEnd::eBrowserMode mode, int index)
    {
        return mBrowserFiles[mode][index].mFileName;
    }

    wchar_t *GetBrowserFileDesc(ProfileBackEnd::eBrowserMode, int);

    // 0x838357A0
    char *GetBrowserFileUserName(ProfileBackEnd::eBrowserMode mode, int index)
    {
        return mBrowserFiles[mode][index].mUserName;
    }

    // 0x838357D8
    int GetBrowserFileViews(ProfileBackEnd::eBrowserMode mode, int index)
    {
        return mBrowserFiles[mode][index].mViews;
    }

    // 0x83835880
    int GetBrowserFileVotes(ProfileBackEnd::eBrowserMode mode, int index)
    {
        return mBrowserFiles[mode][index].mVotes;
    }

    // 0x83835928
    int GetBrowserFileRating(ProfileBackEnd::eBrowserMode mode, int index)
    {
        return mBrowserFiles[mode][index].mRating;
    }

    // 0x838359D0
    int GetBrowserFileDateDay(ProfileBackEnd::eBrowserMode mode, int index)
    {
        return mBrowserFiles[mode][index].mDay;
    }

    // 0x83835A08
    int GetBrowserFileDateMonth(ProfileBackEnd::eBrowserMode mode, int index)
    {
        return mBrowserFiles[mode][index].mMonth;
    }

    // 0x83835A40
    int GetBrowserFileDateYear(ProfileBackEnd::eBrowserMode mode, int index)
    {
        return mBrowserFiles[mode][index].mYear;
    }

    void WriteBrowserFileToChunk(ProfileBackEnd::eBrowserMode mode, int index);

    void ClearMediaFilesPerMode(ProfileBackEnd::eBrowserMode mode);

    // 0x83835B98
    bool IsSlotFull(ProfileBackEnd::eBrowserMode mode, int index)
    {
        return mBrowserFiles[mode][index].mUsed;
    }

    int MapScrollerIndexToSlot(ProfileBackEnd::eBrowserMode mode, int scrollerIndex);

    void ProfileStorePhotoCoverageTexture(JPEG::tImageBuffer *imageData, UnlockablesBackEnd::eUNLOCK_COVERAGETYPES type);

    char *GetMagazineCoveragePhotoBuffer(UnlockablesBackEnd::eUNLOCK_COVERAGETYPES type);

    int GetMagazineCoveragePhotoBufferSize(UnlockablesBackEnd::eUNLOCK_COVERAGETYPES type);

    void ClearMediaFiles();

private:
    void SaveSettings();

    void SaveProfileData();

    void SaveProgressionData();

    void SaveMusicPlayer();

    void SaveMedia();

    void SaveIncomingCalls();

    void SaveTelemetryData();

    void SaveAchievementData();

    void SaveMagazineCover(int index);

    void SavePlaylist(int index);

    void LoadSettings();

    void LoadProfileData();

    void LoadProgressionData();

    void LoadMusicPlayer();

    void LoadIncomingCalls();

    void LoadTelemetryData();

    void LoadAchievementData();

    void LoadMagazineCover(int index);

    void LoadPlaylist(int index);

    void UpdateSponsorStatus(ProfileBackEnd::eSponsorType st);

    int IsFileAlreadyExistsInList(ProfileBackEnd::eBrowserMode mode, char *fileName);
};

} // namespace BE
} // namespace Sk8

#endif // BE_BE_PROFILE_H
