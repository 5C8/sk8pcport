// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::BE::ProfileBackEnd: the player profile (cash, names, sponsors, per-mode career progression,
/// settings, music player playlists, media browser files, magazine covers) and its memory card
/// chunk (LoadData/SaveData).
#include "be_profile.h"

#include "be_game.h"
#include "be_players.h"
#include "be_replay.h"
#include "be_stats.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "fe/fe.h"
#include "fe/systemhud.hpp"
#include "generated/eventsys/messages/cmsgbrightnessvalue.h"
#include "generated/eventsys/messages/cmsgrumblestate.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "sim/sim.h"

#include <stdlib.h>
#include <string.h>

namespace Sk8 {
namespace BE {

const float ProfileBackEnd::kCentimetersPerInch = 2.53999996f;
const float ProfileBackEnd::kInchesPerFoot = 12.0f;
const float ProfileBackEnd::kCentimetersPerMeter = 100.0f;
static cVarBoolRef kbUnlimitedCash("FE", "kbUnlimitedCash", "Unlimited Cash", false, NULL);

/// Cash GetTotalCash reports with kbUnlimitedCash on; number of eSponsorHappiness values; last byte of a sponsor name: the hero or anti-hero path it came from.
enum { kUnlimitedCash = 10000, kSponsorHappinessCount = 3, kSponsorPathHero = 'h', kSponsorPathAntiHero = 'a' };

// 0x83861810
void ProfileBackEnd::tSettings::Default()
{
    mSFXVolume = 1.0f;
    mDialogueVolume = 1.0f;
    mMusicVolume = 1.0f;
    mScreenBrightness = 0.0f;
    mFunMeter = true;

    FE::LanguageManager::eLanguages currLanguage = FE::LanguageManager::GetCurrentLanguage();
    // Subtitles on by default for the Italian and Spanish versions.
    if (currLanguage == FE::LanguageManager::eLANGUAGE_ITALIAN || currLanguage == FE::LanguageManager::eLANGUAGE_SPANISH)
    {
        mSubtitles = true;
    }
    else
    {
        mSubtitles = false;
    }
    mMiniMap = true;
    mHUD = true;
    mAutoSave = true;
    mRumble = true;
    mUnits = eUnitsType_Imperial;
    mSilentSignIn = true;
    mVolumeMode = eVolumeMode_Full;




}

// 0x83861920
void ProfileBackEnd::Init()
{
}

// 0x83861928
void ProfileBackEnd::Purge()
{
}





// 0x83861930
/// Reads the profile chunk from the memory card, then sends the loaded rumble and brightness settings.
void ProfileBackEnd::LoadData()
{
    LoadSettings();
    LoadProfileData();
    LoadProgressionData();
    LoadMusicPlayer();
    ClearMediaFiles();
    LoadIncomingCalls();
    LoadTelemetryData();
    LoadAchievementData();

    cMsgRumbleState rumbleMsg(GetRumble());
    TheSimulation::Get().GetBroadcaster().SendMsg(rumbleMsg);

    cMsgBrightnessValue brightnessMsg(GetScreenBrightness());
    SK8App->GetPresThreadBroadcaster().SendMsg(brightnessMsg);











}
// 0x83861A28
void ProfileBackEnd::LoadSettings()
{
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::SFXVolume")) ReadFloat(mSettings.mSFXVolume, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::DialogueVolume")) ReadFloat(mSettings.mDialogueVolume, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::MusicVolume")) ReadFloat(mSettings.mMusicVolume, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::ScreenBrightness")) ReadFloat(mSettings.mScreenBrightness, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::Subtitles")) ReadBool(mSettings.mSubtitles, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::MiniMap")) ReadBool(mSettings.mMiniMap, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::HUD")) ReadBool(mSettings.mHUD, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::AutoSave")) ReadBool(mSettings.mAutoSave, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::Rumble")) ReadBool(mSettings.mRumble, true);
    int convertUnitsTypeHolder = mSettings.mUnits;
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::Units")) ReadInt(convertUnitsTypeHolder, true);
    mSettings.mUnits = (eUnitsType)convertUnitsTypeHolder; // enums are read through an int
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::SilentSignIn")) ReadBool(mSettings.mSilentSignIn, true);
    int convertVolumeModeHolder = mSettings.mVolumeMode;
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::VolumeMode")) ReadInt(convertVolumeModeHolder, true);
    mSettings.mVolumeMode = (eVolumeMode)convertVolumeModeHolder;



}
// 0x83861D10
void ProfileBackEnd::LoadProfileData()
{
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::TotalCash")) ReadInt(mProfileData.mTotalCash, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::ProfileName")) ReadString(mProfileData.mProfileName, true);
    SetProfileName(mProfileData.mProfileName);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::ProfileNickName")) ReadString(mProfileData.mProfileNickName, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::NewProfile")) ReadInt(mProfileData.mNewProfile, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::FirstPersonalBest")) ReadBool(mProfileData.mbFirstPersonalBest, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::FirstTrickPerformed")) ReadBool(mProfileData.mbFirstTrickPerformed, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::FirstNewSpotFound")) ReadBool(mProfileData.mbFirstNewSpotFound, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::FirstNoSkateZoneFound")) ReadBool(mProfileData.mbFirstNoSkateZoneFound, true);

    for (int i = 0; i < eSponsorType_Total; ++i)
    {
        int sponsorStatus = eSponsorHappiness_None;
        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mSponsorStatus")) ReadInt(sponsorStatus, true);
        mProfileData.mSponsorStatus[i] = (eSponsorHappiness)sponsorStatus;
    }

    for (int i = 0; i < eSponsorType_Total; ++i)
    {
        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mInstalledSponsor")) ReadString(mProfileData.mInstalledSponsor[i], true);
    }

    for (int i = 0; i < tProfileData::TOTAL_COVERS; ++i)
    {
        LoadMagazineCover(i);
    }

    for (int i = 0; i < eBrowserMode_Total; ++i)
    {
        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mMediaStringAppendVals")) ReadInt(mMediaStringAppendVals[i], true);
    }

    // Profiles saved before the adidas promotion have no codes.
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mAdidasPromCodeGonz"))
        ReadString(mProfileData.mAdidasPromoCode[0], true);
    else
        rw::core::stdc::StringCopy(mProfileData.mAdidasPromoCode[0], "00000000");

    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mAdidasPromCodePro"))
        ReadString(mProfileData.mAdidasPromoCode[1], true);
    else
        rw::core::stdc::StringCopy(mProfileData.mAdidasPromoCode[1], "00000000");
}
// 0x83862128
void ProfileBackEnd::LoadProgressionData()
{
    for (int i = 0; i < CommonBackEnd::GM_TotalModes; ++i)
    {
        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mInSponsorShipFlow")) ReadBool(mProgressionData[i].mInSponsorShipFlow, true);
        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mGonzAdidasPromoSent")) ReadBool(mProgressionData[i].mGonzAdidasPromoSent, true);
        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mPassedProPool")) ReadBool(mProgressionData[i].mPassedProPool, true);

        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mHeroPoints")) ReadInt(mProgressionData[i].mHeroPoints, true);
        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mAntiHeroPoints")) ReadInt(mProgressionData[i].mAntiHeroPoints, true);
        int temp = eProgressionRank_Unknown;
        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mHeroRank")) ReadInt(temp, true);
        mProgressionData[i].mHeroRank = (eProgressionRank)temp;
        temp = eProgressionRank_Unknown;
        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mAntiHeroRank")) ReadInt(temp, true);
        mProgressionData[i].mAntiHeroRank = (eProgressionRank)temp;

        for (int c = 0; c < NUM_CHALLENGES; ++c)
        {
            if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mBestScores_1st")) ReadFloat(mProgressionData[i].mBestScores_1st[c], true);
            if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mBestScores_2nd")) ReadFloat(mProgressionData[i].mBestScores_2nd[c], true);
            if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mBestScores_3rd")) ReadFloat(mProgressionData[i].mBestScores_3rd[c], true);
            if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mCompletedChallenges")) ReadBool(mProgressionData[i].mCompletedChallenges[c], true);
        }

        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mStartingLocation")) ReadString(mProgressionData[i].mStartingLocation, true);

        for (int c = 0; c < eSponsorType_Total; ++c)
        {
            if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mSponsor")) ReadString(mProgressionData[i].mSponsor[c], true);

            // A sponsor saved without its path byte came from the anti-hero path.
            if (mProgressionData[i].mSponsor[c][0] != 0 && mProgressionData[i].mSponsor[c][tProgressionData::eSponsorshipPathIndex] == 0)
            {
                mProgressionData[i].mSponsor[c][tProgressionData::eSponsorshipPathIndex] = kSponsorPathAntiHero;
            }
        }

        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mHeroCoverageIndex")) ReadInt(mProgressionData[i].mHeroCoverageIndex, true);
        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mAntiHeroCoverageIndex")) ReadInt(mProgressionData[i].mAntiHeroCoverageIndex, true);
        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::mProAdidasPromoSent")) ReadBool(mProgressionData[i].mProAdidasPromoSent, true);
    }
}
// 0x83862720
void ProfileBackEnd::LoadMusicPlayer()
{
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::NumPlaylists")) ReadInt(mMusicPlayer.mNumPlaylists, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::CurrentPlaylistId")) ReadInt(mMusicPlayer.mCurrentPlaylistId, true);
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::CurrentSongIndex")) ReadInt(mMusicPlayer.mCurrentSongIndex, true);
    int musicModeForCast = mMusicPlayer.mMusicMode;
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::MusicMode")) ReadInt(musicModeForCast, true);
    mMusicPlayer.mMusicMode = (eMusicMode)musicModeForCast;
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::IsShuffle")) ReadBool(mMusicPlayer.mIsShuffle, true);

    for (int i = 0; i < MAX_PLAYLISTS; ++i)
    {
        LoadPlaylist(i); }

}
// 0x838628A0
void ProfileBackEnd::ClearMediaFiles()
{
    // The photo and replay lists (own and downloaded), not the FMVs.
    for (int i = eBrowserMode_Photos; i < eBrowserMode_FMVs; ++i)
    {
        ClearMediaFilesPerMode((eBrowserMode)i); }
}
// 0x838628F8
void ProfileBackEnd::LoadIncomingCalls()
{
    for (int i = 0; i < FE::eIncomingCalls_Count; ++i)
    {
        int statusForCast = FE::gIncomingCallTemplates[i].mStatus;
        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::IncomingCall")) ReadInt(statusForCast, true);
        FE::gIncomingCallTemplates[i].mStatus = (FE::eIncomingCallStatus)statusForCast; }

}
// 0x838629B0
void ProfileBackEnd::LoadTelemetryData()
{















}
// 0x838629B8
void ProfileBackEnd::LoadAchievementData()
{



















}
// 0x838629C0
void ProfileBackEnd::LoadMagazineCover(int index)
{
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::CoverageMagSize")) ReadInt(mProfileData.mCovers[index].bufferSize, true);
    void *data = NULL;
    unsigned int size = 0;
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::CoverageMagBUFFER"))
    {
        ReadData(data, size, true);
    }

    XCORE_ASSERT_MSG(mProfileData.mCovers[index].bufferSize < tMagazineCover::COVER_SIZE, "SIZE SHOULD BE LESS THEN %dK! It was actually %dK", tMagazineCover::COVER_SIZE / 1024, mProfileData.mCovers[index].bufferSize / 1024);

    rw::core::stdc::MemCopy(mProfileData.mCovers[index].mCover, data, mProfileData.mCovers[index].bufferSize);

    XCORE_PRINT("FE", "Loading Magazine cover %d buffersize is %d and ReadData size is: %d\n", index, mProfileData.mCovers[index].bufferSize, size);
}
// 0x83862B68
void ProfileBackEnd::LoadPlaylist(int index)
{
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::PLIndexName")) ReadString(mMusicPlayer.mPlaylists[index].mName, true);

    for (int i = 0; i < MAX_SONGS_IN_PLAYLISTS; ++i)
    {
        int songId = 0;
        if (ReadHashSkipUnknownHashValues("ProfileBackEnd::Songs")) ReadInt(songId, true);
        mMusicPlayer.mPlaylists[index].mSongs[i] = (ePart_ipod)songId;
    }
    if (ReadHashSkipUnknownHashValues("ProfileBackEnd::NumSongs")) ReadInt(mMusicPlayer.mPlaylists[index].mNumSongs, true);
}
// 0x83862CA8
void ProfileBackEnd::ClearMediaFilesPerMode(ProfileBackEnd::eBrowserMode mode)
{
    ClearBrowserFilesPerMode(mode);
}
// 0x83862CD8
int ProfileBackEnd::MapScrollerIndexToSlot(ProfileBackEnd::eBrowserMode mode, int scrollerIndex)
{
    int count = 0; // the scroller lists only the used files: find the slot of the scrollerIndex-th one
    int actualArrayIndex = 0;
    for (int i = 0; i < GetMaxBrowserFileCount(mode) + 1 && count <= scrollerIndex; ++i)
    {
        if (mBrowserFiles[mode][i].mUsed)
        {
            ++count;
            actualArrayIndex = i;
        }
    }
    return actualArrayIndex;
}









// 0x83862DA0
/// Writes the profile chunk to the memory card.
void ProfileBackEnd::SaveData()
{
    SaveSettings();
    SaveProfileData();
    SaveProgressionData();
    SaveMusicPlayer();
    SaveMedia();
    SaveIncomingCalls();
    SaveTelemetryData();
    SaveAchievementData();
}
// 0x83862E20
void ProfileBackEnd::SaveSettings()
{

    WriteFloatToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::SFXVolume"), mSettings.mSFXVolume);
    WriteFloatToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::DialogueVolume"), mSettings.mDialogueVolume);
    WriteFloatToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::MusicVolume"), mSettings.mMusicVolume);
    WriteFloatToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::ScreenBrightness"), mSettings.mScreenBrightness);
    WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::Subtitles"), mSettings.mSubtitles);
    WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::MiniMap"), mSettings.mMiniMap);
    WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::HUD"), mSettings.mHUD);
    WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::AutoSave"), mSettings.mAutoSave);
    WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::Rumble"), mSettings.mRumble);
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::Units"), mSettings.mUnits);
    WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::SilentSignIn"), mSettings.mSilentSignIn);
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::VolumeMode"), mSettings.mVolumeMode);



}
// 0x83863030
void ProfileBackEnd::SaveProfileData()
{
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::TotalCash"), mProfileData.mTotalCash);
    WriteStringToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::ProfileName"), mProfileData.mProfileName, MAX_PROFILE_NAMELENGTH);
    WriteStringToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::ProfileNickName"), mProfileData.mProfileNickName, MAX_PROFILE_NICKLENGTH);
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::NewProfile"), mProfileData.mNewProfile);
    WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::FirstPersonalBest"), mProfileData.mbFirstPersonalBest);
    WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::FirstTrickPerformed"), mProfileData.mbFirstTrickPerformed);
    WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::FirstNewSpotFound"), mProfileData.mbFirstNewSpotFound);
    WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::FirstNoSkateZoneFound"), mProfileData.mbFirstNoSkateZoneFound);

    for (int i = 0; i < eSponsorType_Total; ++i)
    {
        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mSponsorStatus"), mProfileData.mSponsorStatus[i]);
    }

    for (int i = 0; i < eSponsorType_Total; ++i)
    {
        WriteStringToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mInstalledSponsor"), mProfileData.mInstalledSponsor[i], sizeof(mProfileData.mInstalledSponsor[i]));
    }

    for (int i = 0; i < tProfileData::TOTAL_COVERS; ++i)
    {
        SaveMagazineCover(i);
    }

    for (int i = 0; i < eBrowserMode_Total; ++i)
    {
        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mMediaStringAppendVals"), mMediaStringAppendVals[i]);
    }


    WriteStringToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mAdidasPromCodeGonz"), mProfileData.mAdidasPromoCode[0], KMAX_ADIDASCODE_LEN);
    WriteStringToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mAdidasPromCodePro"), mProfileData.mAdidasPromoCode[1], KMAX_ADIDASCODE_LEN);

}
// 0x83863348
void ProfileBackEnd::SaveProgressionData()
{
    for (int i = 0; i < CommonBackEnd::GM_TotalModes; ++i)
    {
        WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mInSponsorShipFlow"), mProgressionData[i].mInSponsorShipFlow);
        WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mGonzAdidasPromoSent"), mProgressionData[i].mGonzAdidasPromoSent);
        WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mPassedProPool"), mProgressionData[i].mPassedProPool);

        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mHeroPoints"), mProgressionData[i].mHeroPoints);
        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mAntiHeroPoints"), mProgressionData[i].mAntiHeroPoints);
        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mHeroRank"), mProgressionData[i].mHeroRank);
        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mAntiHeroRank"), mProgressionData[i].mAntiHeroRank);

        for (int c = 0; c < NUM_CHALLENGES; ++c)
        {
            WriteFloatToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mBestScores_1st"), mProgressionData[i].mBestScores_1st[c]);
            WriteFloatToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mBestScores_2nd"), mProgressionData[i].mBestScores_2nd[c]);
            WriteFloatToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mBestScores_3rd"), mProgressionData[i].mBestScores_3rd[c]);
            WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mCompletedChallenges"), mProgressionData[i].mCompletedChallenges[c]);
        }

        WriteStringToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mStartingLocation"), mProgressionData[i].mStartingLocation, sizeof(mProgressionData[i].mStartingLocation));

        for (int c = 0; c < eSponsorType_Total; ++c)
        {
            WriteStringToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mSponsor"), mProgressionData[i].mSponsor[c], tProgressionData::eSponsorshipDataLength);
        }

        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mHeroCoverageIndex"), mProgressionData[i].mHeroCoverageIndex);
        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mAntiHeroCoverageIndex"), mProgressionData[i].mAntiHeroCoverageIndex);
        WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::mProAdidasPromoSent"), mProgressionData[i].mProAdidasPromoSent); }

}
// 0x838637B0
void ProfileBackEnd::SaveMusicPlayer()
{
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::NumPlaylists"), mMusicPlayer.mNumPlaylists);
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::CurrentPlaylistId"), mMusicPlayer.mCurrentPlaylistId);
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::CurrentSongIndex"), mMusicPlayer.mCurrentSongIndex);
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::MusicMode"), mMusicPlayer.mMusicMode);
    WriteBoolToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::IsShuffle"), mMusicPlayer.mIsShuffle);

    for (int i = 0; i < MAX_PLAYLISTS; ++i)
    {
        SavePlaylist(i); }

}
// 0x838638D8
void ProfileBackEnd::SaveIncomingCalls()
{
    for (int i = 0; i < FE::eIncomingCalls_Count; ++i)
    {
        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::IncomingCall"), FE::gIncomingCallTemplates[i].mStatus); }

}
// 0x83863960
void ProfileBackEnd::SaveTelemetryData()
{

















}
// 0x83863968
void ProfileBackEnd::SaveAchievementData()
{












}
// 0x83863970
void ProfileBackEnd::SaveMedia()
{

}
// 0x83863978
void ProfileBackEnd::SaveMagazineCover(int index)
{
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::CoverageMagSize"), mProfileData.mCovers[index].bufferSize);
    WriteDataToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::CoverageMagBUFFER"), mProfileData.mCovers[index].mCover, tMagazineCover::COVER_SIZE);
}
// 0x83863A28
void ProfileBackEnd::SavePlaylist(int index)
{
    WriteStringToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::PLIndexName"), mMusicPlayer.mPlaylists[index].mName, sizeof(mMusicPlayer.mPlaylists[index].mName));

    for (int i = 0; i < MAX_SONGS_IN_PLAYLISTS; ++i)
    {
        WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::Songs"), mMusicPlayer.mPlaylists[index].mSongs[i]);
    }

    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::NumSongs"), mMusicPlayer.mPlaylists[index].mNumSongs);
}

// 0x83863B30
void ProfileBackEnd::WriteBrowserFileToChunk(ProfileBackEnd::eBrowserMode mode, int index)
{
    WriteStringToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::FileName"), GetBrowserFileName(mode, index), kBROWSER_HEADER_STRING_LENGTH);
    WriteStringToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::FileUserName"), GetBrowserFileUserName(mode, index), kBROWSER_HEADER_STRING_LENGTH);
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::FileViews"), GetBrowserFileViews(mode, index));
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::FileVotes"), GetBrowserFileVotes(mode, index));
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::FileRating"), GetBrowserFileRating(mode, index));
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::FileDateDay"), GetBrowserFileDateDay(mode, index));
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::FileDateMonth"), GetBrowserFileDateMonth(mode, index));
    WriteIntToChunk(EA::Localizer::LocalizerManager::StringHash("ProfileBackEnd::FileDateYear"), GetBrowserFileDateYear(mode, index));
}

// 0x83863D08
void ProfileBackEnd::DefaultData()
{
    ResetProfile();
}
// 0x83863D38
/// Resets the profile: defaults, region units, rumble from the Xbox profile, default playlists, empty browser lists.
void ProfileBackEnd::ResetProfile()
{
    mProfileData.Default();
    char *nameID = "ID_DEFAULT_PLAYER_NAME";
    char *nicknameID = "ID_DEFAULT_PLAYER_NICKNAME";
    char *name = EA::Localizer::LocalizerManager::GetPackedString(nameID, true);
    SetProfileName(name);
    char *nickname = EA::Localizer::LocalizerManager::GetPackedString(nicknameID, true);
    SetProfileNickName(nickname);

    for (int i = 0; i < CommonBackEnd::GM_TotalModes; ++i)
    {
        mProgressionData[i].Default();
    }
    mSettings.Default();

    if (FE::LanguageManager::IsPALRegion())
    {
        mSettings.mUnits = eUnitsType_Metric;
    }


    int value = XenonSystemHudMonitor::GetSetting(XPROFILE_OPTION_CONTROLLER_VIBRATION);
    if (value >= 0) // negative: the vibration option could not be read
    {

        mSettings.mRumble = XenonSystemHudMonitor::GetSetting(XPROFILE_OPTION_CONTROLLER_VIBRATION) > 0 ? true : false;
        cMsgRumbleState msg(GetRumble());
        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }

    mAdidasCode = NULL;

    mMusicPlayer.Default();

    for (int i = 0; i < eBrowserMode_Total; ++i)
    {
        mBrowserFileCounts[i] = 0;
        mMediaStringAppendVals[i] = 1;
        for (int j = 0; j < MAX_BROWSER_FILE_COUNT; ++j)
        {
            mBrowserFiles[i][j].mFileName[0] = 0;
            mBrowserFiles[i][j].mUsed = false;
        }
    }


    for (int i = 0; i < MAX_PLAYLISTS; ++i)
    {

        Attrib::Gen::aud_playlists mIPodAttrib;
        mIPodAttrib.Change(0xE7CC11BB107155ECull); // Attrib::StringToKey("ipod_playlist")


        Sk8::Audio::IPodSongInfo ipodSongInfo;
        memset(&ipodSongInfo, 0, sizeof(ipodSongInfo));
        int numSongs = (int)mIPodAttrib.Num_ipod_playlist() < MAX_SONGS_IN_PLAYLISTS ? (int)mIPodAttrib.Num_ipod_playlist() : MAX_SONGS_IN_PLAYLISTS;

        for (int j = 0; j < numSongs; ++j)
        {
            ipodSongInfo = mIPodAttrib.ipod_playlist(j);
            mMusicPlayer.mPlaylists[i].mSongs[j] = ipodSongInfo.song;
            mMusicPlayer.mPlaylists[i].mNumSongs = numSongs;
        }
    }
    mSelectedMovie = -1;


    for (int i = 0; i < FE::eIncomingCalls_Count; ++i)
    {
        FE::gIncomingCallTemplates[i].mStatus = FE::eIncomingCallStatus_NotReceived; }

}

// 0x83864150
void ProfileBackEnd::SetProfileName(const char *name)
{

    rw::core::stdc::StringCopy(mProfileData.mProfileName, name);








    PlayersBackEnd *playersBackEnd = (PlayersBackEnd *)BackEndManager::GetInterface(BE_MODULE_PLAYERS);
    playersBackEnd->UpdatePlayerName(0);
}

// 0x838641A0
void ProfileBackEnd::SetProfileNickName(const char *nickname)
{
    rw::core::stdc::StringnCopy(mProfileData.mProfileNickName, nickname, MAX_PROFILE_NICKLENGTH);
}

// 0x838641D8
void ProfileBackEnd::RemoveFromCash(int cash)
{
    mProfileData.mTotalCash -= cash;
    if (mProfileData.mTotalCash < 0)
    {
        mProfileData.mTotalCash = 0;
    }

    StatsBackEnd *statsBackEnd = (StatsBackEnd *)BackEndManager::GetInterface(BE_MODULE_STATS);
    statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Cash_Total_Money_Spent, (float)cash, false);
}
// 0x83864268
void ProfileBackEnd::AddToCash(int cash)
{
    mProfileData.mTotalCash += cash;

    StatsBackEnd *statsBackEnd = (StatsBackEnd *)BackEndManager::GetInterface(BE_MODULE_STATS);
    statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Cash_Total_Money_Earned, (float)cash, false);
    statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Cash_Highest_Bank_Balance, (float)mProfileData.mTotalCash, false);
}

// 0x83864308
int ProfileBackEnd::GetTotalCash()
{
    if (kbUnlimitedCash)
    {
        mProfileData.mTotalCash = kUnlimitedCash;
    }
    return mProfileData.mTotalCash;
}

// 0x83864358
int ProfileBackEnd::GetHeroPoints()
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    return mProgressionData[gameBackEnd->GetGameMode()].mHeroPoints; // progression getters/setters use the current game mode's slot
}

// 0x838643A8
int ProfileBackEnd::GetAntiHeroPoints()
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    return mProgressionData[gameBackEnd->GetGameMode()].mAntiHeroPoints;
}

// 0x838643F8
void ProfileBackEnd::SetHeroPoints(int points)
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    mProgressionData[gameBackEnd->GetGameMode()].mHeroPoints = points;
}

// 0x83864450
void ProfileBackEnd::SetAntiHeroPoints(int points)
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    mProgressionData[gameBackEnd->GetGameMode()].mAntiHeroPoints = points;
}

// 0x838644A8
void ProfileBackEnd::SetSponsorStatus(ProfileBackEnd::eSponsorType st, int status)
{
    if (status >= eSponsorHappiness_None && status < kSponsorHappinessCount && st < eSponsorType_Total)
    {
        mProfileData.mSponsorStatus[st] = (eSponsorHappiness)status;
    }
}

// 0x838644F8
void ProfileBackEnd::SetInstalledSponsor(ProfileBackEnd::eSponsorType st, const char *sponsorOfPart)
{
    if (st < eSponsorType_Total)
    {
        if (sponsorOfPart != NULL && sponsorOfPart[0] != 0)
        {
            rw::core::stdc::Snprintf(mProfileData.mInstalledSponsor[st], tProgressionData::eSponsorshipDataLength, "%s", sponsorOfPart); // a sponsor name's size (32), not this 30-character buffer's
        }
        else
        {
            mProfileData.mInstalledSponsor[st][0] = 0;
        }

        UpdateSponsorStatus(st);
    }
}

// 0x83864598
const char *ProfileBackEnd::GetInstalledSponsor(ProfileBackEnd::eSponsorType st) const
{
    if (st < eSponsorType_Total)
    {
        return mProfileData.mInstalledSponsor[st];
    }
    return NULL;
}
// 0x838645D0
/// The sponsor is happy when the player uses its part, unhappy otherwise; none when no sponsor is picked.
void ProfileBackEnd::UpdateSponsorStatus(ProfileBackEnd::eSponsorType st)
{
    const char *sponsorOfPart = GetInstalledSponsor(st);
    const char *sponsor = GetSponsor(st);

    if (IsSponsorPicked(st))
    {
        if (rw::core::stdc::StringCompare(sponsor, sponsorOfPart) == 0)
        {

            mProfileData.mSponsorStatus[st] = eSponsorHappiness_Happy;
        }
        else
        {
            mProfileData.mSponsorStatus[st] = eSponsorHappiness_Unhappy;
        }
    }
    else
    {
        mProfileData.mSponsorStatus[st] = eSponsorHappiness_None;
    }
}

// 0x83864690
ProfileBackEnd::eSponsorHappiness ProfileBackEnd::GetSponsorStatus(ProfileBackEnd::eSponsorType st) const
{
    if (st < eSponsorType_Total)
    {
        return mProfileData.mSponsorStatus[st];
    }
    else
    {
        return eSponsorHappiness_None;
    }
}

// 0x838646C8
bool ProfileBackEnd::IsGonzAdidasPromoSent()
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    return mProgressionData[gameBackEnd->GetGameMode()].mGonzAdidasPromoSent;
}

// 0x83864718
bool ProfileBackEnd::IsProAdidasPromoSent()
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    return mProgressionData[gameBackEnd->GetGameMode()].mProAdidasPromoSent;
}

// 0x83864768
bool ProfileBackEnd::IsInSponsorShipFlow()
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    return mProgressionData[gameBackEnd->GetGameMode()].mInSponsorShipFlow;
}

// 0x838647B8
void ProfileBackEnd::SetInSponsorShipFlow(bool state)
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    mProgressionData[gameBackEnd->GetGameMode()].mInSponsorShipFlow = state;
}

// 0x83864810
void ProfileBackEnd::MarkGonzAdidasPromoSent()
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    mProgressionData[gameBackEnd->GetGameMode()].mGonzAdidasPromoSent = true;
}

// 0x83864868
void ProfileBackEnd::MarkProAdidasPromoSent()
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    mProgressionData[gameBackEnd->GetGameMode()].mProAdidasPromoSent = true;
}

// 0x838648C0
bool ProfileBackEnd::IsChallengeCompleted(int index)
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    return mProgressionData[gameBackEnd->GetGameMode()].mCompletedChallenges[index];
}

// 0x83864920
void ProfileBackEnd::MarkChallengeCompleted(int index, bool val)
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    mProgressionData[gameBackEnd->GetGameMode()].mCompletedChallenges[index] = val;
}

// 0x83864988
void ProfileBackEnd::SetBestScores(int index, float s_1st, float s_2nd, float s_3rd)
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    mProgressionData[gameBackEnd->GetGameMode()].mBestScores_1st[index] = s_1st;
    mProgressionData[gameBackEnd->GetGameMode()].mBestScores_2nd[index] = s_2nd;
    mProgressionData[gameBackEnd->GetGameMode()].mBestScores_3rd[index] = s_3rd;
}

// 0x83864A50
void ProfileBackEnd::GetBestScores(int index, float &s_1st, float &s_2nd, float &s_3rd)
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    s_1st = mProgressionData[gameBackEnd->GetGameMode()].mBestScores_1st[index];
    s_2nd = mProgressionData[gameBackEnd->GetGameMode()].mBestScores_2nd[index];
    s_3rd = mProgressionData[gameBackEnd->GetGameMode()].mBestScores_3rd[index];
}

// 0x83864B28
ProfileBackEnd::eProgressionRank ProfileBackEnd::GetHeroRank()
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    return mProgressionData[gameBackEnd->GetGameMode()].mHeroRank;
}

// 0x83864B78
ProfileBackEnd::eProgressionRank ProfileBackEnd::GetAntiHeroRank()
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    return mProgressionData[gameBackEnd->GetGameMode()].mAntiHeroRank;
}

// 0x83864BC8
void ProfileBackEnd::SetHeroRank(ProfileBackEnd::eProgressionRank rank)
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    mProgressionData[gameBackEnd->GetGameMode()].mHeroRank = rank;
}

// 0x83864C20
void ProfileBackEnd::SetAntiHeroRank(ProfileBackEnd::eProgressionRank rank)
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    mProgressionData[gameBackEnd->GetGameMode()].mAntiHeroRank = rank;
}

// 0x83864C78
bool ProfileBackEnd::HasPassedProPool()
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    return mProgressionData[gameBackEnd->GetGameMode()].mPassedProPool;
}

// 0x83864CC8
void ProfileBackEnd::SetPassedProPool(bool val)
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    mProgressionData[gameBackEnd->GetGameMode()].mPassedProPool = val;
}

// 0x83864D20
void ProfileBackEnd::ClearTutorialProgression()
{
    mProgressionData[CommonBackEnd::GM_Tutorial].Default();
}

// 0x83864D50
void ProfileBackEnd::SetStartingLocation(const char *location)
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    rw::core::stdc::StringCopy(mProgressionData[gameBackEnd->GetGameMode()].mStartingLocation, location);
}

// 0x83864DB8
const char *ProfileBackEnd::GetStartingLocation() const
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    return mProgressionData[gameBackEnd->GetGameMode()].mStartingLocation;
}

// 0x83864E08
bool ProfileBackEnd::IsSponsorPicked(ProfileBackEnd::eSponsorType type) const
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    if (mProgressionData[gameBackEnd->GetGameMode()].mSponsor[type][0] != 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}
// 0x83864E80
/// Picks a sponsor; the name's last byte keeps the path the sponsor came from.
void ProfileBackEnd::SetSponsor(ProfileBackEnd::eSponsorType type, const char *sponsor)
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);


    char sponsorshipPath = mProgressionData[gameBackEnd->GetGameMode()].mSponsor[type][tProgressionData::eSponsorshipPathIndex];

    XCORE_ASSERT(rw::core::stdc::StringLength( sponsor ) <= tProgressionData::eMaxSponsorshipNameLength);
    rw::core::stdc::StringCopy(mProgressionData[gameBackEnd->GetGameMode()].mSponsor[type], sponsor);

    mProgressionData[gameBackEnd->GetGameMode()].mSponsor[type][tProgressionData::eSponsorshipPathIndex] = sponsorshipPath;

    UpdateSponsorStatus(type);
}

// 0x83864F90
void ProfileBackEnd::SetSponsorPath(ProfileBackEnd::eSponsorType type, eMapProgCategory path)
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);

    switch (path)
    {
        case eMapProgCategory_Hero:

            mProgressionData[gameBackEnd->GetGameMode()].mSponsor[type][tProgressionData::eSponsorshipPathIndex] = kSponsorPathHero;
            break;
        case eMapProgCategory_AntiHero:


            mProgressionData[gameBackEnd->GetGameMode()].mSponsor[type][tProgressionData::eSponsorshipPathIndex] = kSponsorPathAntiHero;
            break;
    }





}

// 0x83865060
const char *ProfileBackEnd::GetSponsor(ProfileBackEnd::eSponsorType type) const
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    return mProgressionData[gameBackEnd->GetGameMode()].mSponsor[type];
}

// 0x838650C0
eMapProgCategory ProfileBackEnd::GetSponsorPath(ProfileBackEnd::eSponsorType type) const
{
    eMapProgCategory path = eMapProgCategory_MAX;
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);

    switch (mProgressionData[gameBackEnd->GetGameMode()].mSponsor[type][tProgressionData::eSponsorshipPathIndex])
    {
        case kSponsorPathHero:

            path = eMapProgCategory_Hero;
            break;
        case kSponsorPathAntiHero:


            path = eMapProgCategory_AntiHero;
            break;
    }






    return path;
}


// 0x83865168
ePart_ipod *ProfileBackEnd::GetPlaylist(int playlistId)
{
    XCORE_ASSERT(playlistId >= 0 && playlistId < MAX_PLAYLISTS);

    return mMusicPlayer.mPlaylists[playlistId].mSongs;
}
// 0x838651D8
void ProfileBackEnd::SetPlaylist(int playlistId, int index, ePart_ipod songId)
{
    XCORE_ASSERT(playlistId >= 0 && playlistId < MAX_PLAYLISTS);
    XCORE_ASSERT(index >= 0 && index < MAX_SONGS_IN_PLAYLISTS);


    mMusicPlayer.mPlaylists[playlistId].mSongs[index] = songId;
}

// 0x83865298
void ProfileBackEnd::SetNumSongsInPlaylist(int playlistId, int numSongs)
{
    XCORE_ASSERT(playlistId >= 0 && playlistId < MAX_PLAYLISTS);
    XCORE_ASSERT(numSongs >= 1 && numSongs <= MAX_SONGS_IN_PLAYLISTS);

    mMusicPlayer.mPlaylists[playlistId].mNumSongs = numSongs;
}
// 0x83865348
int ProfileBackEnd::GetNumSongsInPlaylist(int playlistId) const
{
    XCORE_ASSERT(playlistId >= 0 && playlistId < MAX_PLAYLISTS);

    return mMusicPlayer.mPlaylists[playlistId].mNumSongs;
}
// 0x838653B8
void ProfileBackEnd::SetCurrentPlaylist(int playlistId)
{
    XCORE_ASSERT(playlistId >= 0 && playlistId < MAX_PLAYLISTS);

    mMusicPlayer.mCurrentPlaylistId = playlistId;

    mMusicPlayer.mCurrentSongIndex = 0;
}

// 0x83865428
ProfileBackEnd::eMusicMode ProfileBackEnd::GetMusicMode() const
{
    return mMusicPlayer.mMusicMode;
}

// 0x83865438
void ProfileBackEnd::SetMusicMode(ProfileBackEnd::eMusicMode musicMode)
{
    mMusicPlayer.mMusicMode = musicMode;
}
// 0x83865450
/// Adds a media file to a browser list, in the slot its file name ends with ("_3" or "12").
void ProfileBackEnd::AddBrowserFile(ProfileBackEnd::eBrowserMode mode, char *fileName, wchar_t *fileDesc, char *userName, int views, int votes, int rating, int day, int month, int year)
{
    XCORE_ASSERT_MSG(mBrowserFileCounts[mode] <= MAX_BROWSER_FILE_COUNT, "mode -%d- mBrowserFileCounts:%d is not less than MAX NUM(%d)!", mode, mBrowserFileCounts[mode], MAX_BROWSER_FILE_COUNT);

    eastl::string saveFileName(fileName);
    eastl::string indexNumberStr = saveFileName.substr(saveFileName.length() - 2, saveFileName.length());

    // A one-digit index ("_3"): drop the underscore.
    if (indexNumberStr.find("_", 0) == 0)
    {
        indexNumberStr = indexNumberStr.substr(indexNumberStr.length() - 1, indexNumberStr.length());
    }
    int parsedIndex = atoi(indexNumberStr.c_str());

    if (mBrowserFileCounts[mode] <= MAX_BROWSER_FILE_COUNT)
    {


        rw::core::stdc::StringCopy(mBrowserFiles[mode][parsedIndex].mFileName, fileName);






        memcpy(mBrowserFiles[mode][parsedIndex].mFileDesc, fileDesc, sizeof(mBrowserFiles[mode][parsedIndex].mFileDesc));
        rw::core::stdc::StringCopy(mBrowserFiles[mode][parsedIndex].mUserName, userName);
        mBrowserFiles[mode][parsedIndex].mViews = views;
        mBrowserFiles[mode][parsedIndex].mVotes = votes;
        mBrowserFiles[mode][parsedIndex].mRating = rating;

        mBrowserFiles[mode][parsedIndex].mDay = day;
        mBrowserFiles[mode][parsedIndex].mMonth = month;
        mBrowserFiles[mode][parsedIndex].mYear = year;

        if (!mBrowserFiles[mode][parsedIndex].mUsed)
        {
            mBrowserFileCounts[mode]++;
        }
        mBrowserFiles[mode][parsedIndex].mUsed = true;
    }

}
// 0x838657C0
void ProfileBackEnd::ClearBrowserFilesPerMode(ProfileBackEnd::eBrowserMode mode)
{
    for (int i = 0; i < GetMaxBrowserFileCount(mode); ++i)
    {
        RemoveBrowserFile(mode, i);
    }
    for (int i = 0; i < GetMaxBrowserFileCount(mode); ++i)
    {
        mBrowserFiles[mode][i].mUsed = false; }

}

// 0x83865888
void ProfileBackEnd::RemoveBrowserFile(ProfileBackEnd::eBrowserMode mode, int index)
{
    if (index < GetMaxBrowserFileCount(mode))
    {

        rw::core::stdc::StringCopy(mBrowserFiles[mode][index].mUserName, "");
        if (mBrowserFiles[mode][index].mUsed == true)
        {
            mBrowserFiles[mode][index].mUsed = false;
            mBrowserFileCounts[mode]--;
        }
    }
    else
    {
        XCORE_ASSERT(xFAIL);
    }
}
// 0x83865998
int ProfileBackEnd::GetMaxBrowserFileCount(ProfileBackEnd::eBrowserMode mode) const
{
    int max = 0;
    switch (mode)
    {
        case eBrowserMode_Photos:
            max = MAX_PHOTOS_FILECOUNT;
            break;
        case eBrowserMode_Replays:

            max = MAX_REPLAYS_FILECOUNT;
            break;
        case eBrowserMode_Download_Photos:

            max = MAX_DLPHOTOS_FILECOUNT;
            break;
        case eBrowserMode_Download_Replays:

            max = MAX_DLREPLAYS_FILECOUNT;
            break;
        default:

            max = 0;
            break;
    }

    return max;
}
// 0x83865A28
void ProfileBackEnd::SetProfileNameCallback(int screenId, const char *buffer)
{
    ProfileBackEnd *profileBackEnd = (ProfileBackEnd *)BackEndManager::GetInterface(BE_MODULE_PROFILE);
    profileBackEnd->SetProfileName(buffer);

    // Name entered: save the profile.
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_Memcard_Start_Flow();
    msg->mEntryState = EA::Memcard::MEMCARD_SAVE;
    msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
    manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
}
// 0x83865B20
int ProfileBackEnd::IsFileAlreadyExistsInList(ProfileBackEnd::eBrowserMode mode, char *fileName)
{
    int alreadyExistsIndex = -1;
    for (int i = 0; i < GetBrowserFileCount(mode); ++i)
    {
        if (rw::core::stdc::StringCompare(mBrowserFiles[mode][i].mFileName, fileName) == 0)
        {
            alreadyExistsIndex = i;
        }
    }
    return alreadyExistsIndex;
}
// 0x83865BC0
void ProfileBackEnd::ProfileStorePhotoCoverageTexture(JPEG::tImageBuffer *imageData, UnlockablesBackEnd::eUNLOCK_COVERAGETYPES type)
{
    XCORE_ASSERT_MSG((int)imageData->size < tMagazineCover::COVER_SIZE, "SIZE SHOULD BE LESS THEN %dK! It was actually %dK", tMagazineCover::COVER_SIZE / 1024, imageData->size / 1024);
    XCORE_ASSERT_MSG(type < UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_MAX, "THIS IS NOT A VALID MAG COVER!");

    rw::core::stdc::MemCopy(mProfileData.mCovers[type].mCover, imageData->buffer, imageData->size);
    mProfileData.mCovers[type].bufferSize = imageData->size;

    ReplayBackEnd *replayBackEnd = (ReplayBackEnd *)BackEndManager::GetInterface(BE_MODULE_REPLAY);
    replayBackEnd->FreePhotoBuffer(); // the photo is copied into the cover slot
}
// 0x83865CD0
char *ProfileBackEnd::GetMagazineCoveragePhotoBuffer(UnlockablesBackEnd::eUNLOCK_COVERAGETYPES type)
{
    XCORE_ASSERT_MSG(type < UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_MAX, "THIS IS NOT A VALID MAG COVER!");

    return mProfileData.mCovers[type].mCover;
}
// 0x83865D40
int ProfileBackEnd::GetMagazineCoveragePhotoBufferSize(UnlockablesBackEnd::eUNLOCK_COVERAGETYPES type)
{
    XCORE_ASSERT_MSG(type < UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_MAX, "THIS IS NOT A VALID MAG COVER!");

    return mProfileData.mCovers[type].bufferSize;
}
// 0x83865DB8
bool ProfileBackEnd::GetAutoSave() const
{
    return kbEnableDownloadableDEMO ? false : mSettings.mAutoSave; // never in the downloadable demo
}
// 0x83865E10
void ProfileBackEnd::SetMediaStringAppendsVal(ProfileBackEnd::eBrowserMode mode, int newVal)
{
    if (mMediaStringAppendVals[mode] < newVal)
    {
        mMediaStringAppendVals[mode] = newVal;
    }
}
// 0x83865E58
int ProfileBackEnd::GetHeroCoverageIndex() const
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    return mProgressionData[gameBackEnd->GetGameMode()].mHeroCoverageIndex;
}
// 0x83865EA8
int ProfileBackEnd::GetAntiHeroCoverageIndex() const
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    return mProgressionData[gameBackEnd->GetGameMode()].mAntiHeroCoverageIndex;
}
// 0x83865EF8
void ProfileBackEnd::IncrementHeroCoverageIndex()
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    mProgressionData[gameBackEnd->GetGameMode()].mHeroCoverageIndex++;
}
// 0x83865F60
void ProfileBackEnd::IncrementAntiHeroCoverageIndex()
{
    GameBackEnd *gameBackEnd = (GameBackEnd *)BackEndManager::GetInterface(BE_MODULE_GAME);
    mProgressionData[gameBackEnd->GetGameMode()].mAntiHeroCoverageIndex++;
}
// 0x83865FC8
void ProfileBackEnd::SetAutoSave(bool flag)
{
    mSettings.mAutoSave = flag;
    if (flag)
    {
        EA::Memcard::MemcardManager::Get()->SetAutosave(RealmcIface::AUTOSAVE_ENABLE);
    }
    else
    {
        EA::Memcard::MemcardManager::Get()->SetAutosave(RealmcIface::AUTOSAVE_DISABLE);
    }
}
// 0x83866050
char *ProfileBackEnd::GetGonzAdidasCode()
{
    return mProfileData.mAdidasPromoCode[0];
}
// 0x83866060
void ProfileBackEnd::SetGonzAdidasCode(const char *code)
{
    rw::core::stdc::StringCopy(mProfileData.mAdidasPromoCode[0], code);
}
// 0x83866098
char *ProfileBackEnd::GetProAdidasCode()
{
    return mProfileData.mAdidasPromoCode[1];
}
// 0x838660A8
void ProfileBackEnd::SetProAdidasCode(const char *code)
{
    rw::core::stdc::StringCopy(mProfileData.mAdidasPromoCode[1], code);
}

} // namespace BE
} // namespace Sk8
