// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::MusicPlayerCmdTranslator: the "MusicPlayer" Apt command translator, which gives the Flash music player
/// screens the playlists and songs of the profile and drives the front end's music player manager.

#include "musicplayercmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/main/bestate_partyplay.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "be/missions/be_missionmanager.h"
#include "fe/fe.h"

namespace Sk8 {
namespace FE {

/// The front-end manager singleton (owner of the music player manager).
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The back-end state manager singleton (owner of the party play and sidekick states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *MusicPlayerCmdTranslator::psMethod_GetNumPlaylists;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_GetPlaylist;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_SetPlaylistOrder;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_SetNumSongsInPlaylist;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_GetMusicMode;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_SetMusicMode;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_GetIsShuffle;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_SetIsShuffle;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_Stop;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_Play;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_PlayPlaylist;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_PlayNextSong;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_PlayPrevSong;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_GetCurrentSongId;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_GetCurrentSongIndex;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_GetSongInfo;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_GetCurrentSongInfo;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_GetCurrentPlaylistId;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_RestorePlaylist;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_SetMusicVolume;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_GetMusicVolume;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_OpenOneSongPopup;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_OpenSavePlaylistPopup;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_GetNumTotalSongs;
AptNativeFunction *MusicPlayerCmdTranslator::psMethod_GetDefaultSongList;

// 0x837DCFB8
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void MusicPlayerCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetNumPlaylists);
    APT_REGISTER_METHOD(GetPlaylist);
    APT_REGISTER_METHOD(SetPlaylistOrder);
    APT_REGISTER_METHOD(SetNumSongsInPlaylist);

    APT_REGISTER_METHOD(GetMusicMode);
    APT_REGISTER_METHOD(SetMusicMode);
    APT_REGISTER_METHOD(GetIsShuffle);
    APT_REGISTER_METHOD(SetIsShuffle);

    APT_REGISTER_METHOD(Stop);
    APT_REGISTER_METHOD(Play);

    APT_REGISTER_METHOD(PlayPlaylist);
    APT_REGISTER_METHOD(PlayNextSong);
    APT_REGISTER_METHOD(PlayPrevSong);
    APT_REGISTER_METHOD(GetCurrentSongId);
    APT_REGISTER_METHOD(GetCurrentSongIndex);
    APT_REGISTER_METHOD(GetSongInfo);

    APT_REGISTER_METHOD(GetCurrentSongInfo);
    APT_REGISTER_METHOD(GetCurrentPlaylistId);
    APT_REGISTER_METHOD(RestorePlaylist);

    APT_REGISTER_METHOD(OpenOneSongPopup);
    APT_REGISTER_METHOD(OpenSavePlaylistPopup);

    APT_REGISTER_METHOD(GetNumTotalSongs);
    APT_REGISTER_METHOD(GetDefaultSongList);

    APT_REGISTER_METHOD(SetMusicVolume);
    APT_REGISTER_METHOD(GetMusicVolume);
}

// 0x837DD4F0
/**
  \brief The number of playlists of the profile.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
#line 62
AptValue *MusicPlayerCmdTranslator::sMethod_GetNumPlaylists(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    XCORE_ASSERT(profileBackEnd);

    return AptValueFactory::CreateInteger(profileBackEnd->GetNumPlaylists());
}

// 0x837DD558
/**
  \brief The song ids of one playlist of the profile.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the playlist id.
  \return         The ids as an array of integers, or undefined when the array could not be allocated.
*/
#line 70
AptValue *MusicPlayerCmdTranslator::sMethod_GetPlaylist(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    XCORE_ASSERT(profileBackEnd);

    int playlistId = GetIntParam(0);
    const ePart_ipod *pSongArr = profileBackEnd->GetPlaylist(playlistId);

    AptValue **pSongs = NULL;
    AptValue *retval = NULL;

    // CreateArray copies the values, so the temporary list is freed again below.
    int numSongs = profileBackEnd->GetNumSongsInPlaylist(playlistId);
    pSongs = new (kMemCategory_FE, "Apt-Param", EA::Allocator::MEM_PERM) AptValue *[numSongs];
    XCORE_ASSERT(pSongs);

    for (int i = 0; i < profileBackEnd->GetNumSongsInPlaylist(playlistId); ++i)
    {
        pSongs[i] = AptValueFactory::CreateInteger(pSongArr[i]);
    }

    if (pSongs == NULL)
    {
        retval = AptValueFactory::CreateUndefined();
    }
    else
    {
        retval = AptValueFactory::CreateArray(numSongs, pSongs);
        delete[] pSongs;
    }

    return retval;
}

// 0x837DD708
/**
  \brief Moves a song of a playlist to another position.
  \param pThis    Unused.
  \param nParams  Unused; params 0-2 are the playlist id, the new position and the song id.
  \return         Undefined.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_SetPlaylistOrder(AptValue *pThis, int nParams)
{
    int playlistId = GetIntParam(0);
    int songIndex = GetIntParam(1);
    int songId = GetIntParam(2);

    TheFrontEndManager::Instance().GetMusicPlayerManager().SetPlaylistOrder(playlistId, songIndex, (ePart_ipod)songId);

    return AptValueFactory::CreateUndefined();
}

// 0x837DD770
/**
  \brief Sets the number of songs of a playlist.
  \param pThis    Unused.
  \param nParams  Unused; params 0-1 are the playlist id and the song count.
  \return         Undefined.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_SetNumSongsInPlaylist(AptValue *pThis, int nParams)
{
    int playlistId = GetIntParam(0);
    int numSongs = GetIntParam(1);

    TheFrontEndManager::Instance().GetMusicPlayerManager().SetNumSongsInPlaylist(playlistId, numSongs);
    return AptValueFactory::CreateUndefined();
}

// 0x837DD7E0
/**
  \brief The music mode: the party play state's in a party play mission, else the profile's.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The BE::ProfileBackEnd::eMusicMode as an integer.
*/
#line 123
AptValue *MusicPlayerCmdTranslator::sMethod_GetMusicMode(AptValue *pThis, int nParams)
{
    if (!BE::MissionBackEndManager::IsPartyPlayMission())
    {
        BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
        XCORE_ASSERT(profileBackEnd);

        return AptValueFactory::CreateInteger(profileBackEnd->GetMusicMode());
    }
    else
    {
        BackEndState_PartyPlay *be_pp = static_cast<BackEndState_PartyPlay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay));
        return AptValueFactory::CreateInteger(be_pp->GetMusicMode());
    }
}

// 0x837DD878
/**
  \brief Switches the music player to another music mode.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the BE::ProfileBackEnd::eMusicMode.
  \return         Undefined.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_SetMusicMode(AptValue *pThis, int nParams)
{
    int mode = GetIntParam(0);

    TheFrontEndManager::Instance().GetMusicPlayerManager().SwitchMusicMode((BE::ProfileBackEnd::eMusicMode)mode);

    return AptValueFactory::CreateUndefined();
}

// 0x837DD8C8
/**
  \brief Whether the music player shuffles.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The flag as a boolean.
*/
#line 148
AptValue *MusicPlayerCmdTranslator::sMethod_GetIsShuffle(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    XCORE_ASSERT(profileBackEnd); // only asserted: the flag comes from the music player manager

    return AptValueFactory::CreateBoolean(TheFrontEndManager::Instance().GetMusicPlayerManager().GetIsShuffle());
}

// 0x837DD930
/**
  \brief Turns shuffling of the music player on or off.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the new flag.
  \return         Undefined.
*/
#line 156
AptValue *MusicPlayerCmdTranslator::sMethod_SetIsShuffle(AptValue *pThis, int nParams)
{
    bool bShuffle = GetBoolParam(0);

    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    XCORE_ASSERT(profileBackEnd);

    TheFrontEndManager::Instance().GetMusicPlayerManager().SetIsShuffle(bShuffle);

    return AptValueFactory::CreateUndefined();
}

// 0x837DD9B8
/**
  \brief Stops the music.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_Stop(AptValue *pThis, int nParams)
{
    TheFrontEndManager::Instance().GetMusicPlayerManager().Stop();
    return AptValueFactory::CreateUndefined();
}

// 0x837DD9F0
/**
  \brief Plays one song.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the song id.
  \return         Undefined.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_Play(AptValue *pThis, int nParams)
{
    int songId = GetIntParam(0);

    TheFrontEndManager::Instance().GetMusicPlayerManager().Play((ePart_ipod)songId);

    return AptValueFactory::CreateUndefined();
}

// 0x837DDA40
/**
  \brief Plays a playlist from its first song.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the playlist id.
  \return         Undefined.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_PlayPlaylist(AptValue *pThis, int nParams)
{
    int playlistId = GetIntParam(0);

    TheFrontEndManager::Instance().GetMusicPlayerManager().PlayPlaylist(playlistId, 0);

    return AptValueFactory::CreateUndefined();
}

// 0x837DDA98
/**
  \brief Skips to the next song.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_PlayNextSong(AptValue *pThis, int nParams)
{
    TheFrontEndManager::Instance().GetMusicPlayerManager().PlayNextSong();
    return AptValueFactory::CreateUndefined();
}

// 0x837DDAD0
/**
  \brief Goes back to the previous song.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_PlayPrevSong(AptValue *pThis, int nParams)
{
    TheFrontEndManager::Instance().GetMusicPlayerManager().PlayPrevSong();
    return AptValueFactory::CreateUndefined();
}

// 0x837DDB08
/**
  \brief The id of the song playing.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The id as an integer.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_GetCurrentSongId(AptValue *pThis, int nParams)
{
    int songId = TheFrontEndManager::Instance().GetMusicPlayerManager().GetCurrentSongID();

    return AptValueFactory::CreateInteger(songId);
}

// 0x837DDB48
/**
  \brief The position of the song playing in its playlist.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The index as an integer.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_GetCurrentSongIndex(AptValue *pThis, int nParams)
{
    int songId = TheFrontEndManager::Instance().GetMusicPlayerManager().GetCurrentSongIndex(); // the index (PDB name)

    return AptValueFactory::CreateInteger(songId);
}

// 0x837DDB88
/**
  \brief The artist, title and album of one song.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the song id.
  \return         The three texts as an array of strings.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_GetSongInfo(AptValue *pThis, int nParams)
{
    int songId = GetIntParam(0);
    char artist[64];
    char title[64];
    char album[64];

    TheFrontEndManager::Instance().GetMusicPlayerManager().GetSongInfo((ePart_ipod)songId, artist, title, album);

    AptValue *retval = NULL;
    AptValue *songInfoArray[3];

    // Tests the buffers' addresses, which are never NULL: the undefined branch is dead.
    if (artist && title)
    {
        songInfoArray[0] = AptValueFactory::CreateString(artist);
        songInfoArray[1] = AptValueFactory::CreateString(title);
        songInfoArray[2] = AptValueFactory::CreateString(album);
    }
    else
    {
        return AptValueFactory::CreateUndefined();
    }

    retval = AptValueFactory::CreateArray(3, songInfoArray);

    return retval;
}

// 0x837DDC40
/**
  \brief The artist, title and album of the song playing.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The three texts as an array of strings.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_GetCurrentSongInfo(AptValue *pThis, int nParams)
{
    char artist[64];
    char title[64];
    char album[64];

    TheFrontEndManager::Instance().GetMusicPlayerManager().GetCurrentSongInfo(artist, title, album);

    AptValue *retval = NULL;
    AptValue *songInfoArray[3];

    // Tests the buffers' addresses, which are never NULL: the undefined branch is dead.
    if (artist && title)
    {
        songInfoArray[0] = AptValueFactory::CreateString(artist);
        songInfoArray[1] = AptValueFactory::CreateString(title);
        songInfoArray[2] = AptValueFactory::CreateString(album);
    }
    else
    {
        return AptValueFactory::CreateUndefined();
    }

    retval = AptValueFactory::CreateArray(3, songInfoArray);

    return retval;
}

// 0x837DDCE8
/**
  \brief The id of the profile's current playlist.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The id as an integer.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_GetCurrentPlaylistId(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    return AptValueFactory::CreateInteger(profileBackEnd->GetCurrentPlaylist());
}

// 0x837DDD28
/**
  \brief Restores a playlist's saved song order.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the playlist id.
  \return         Undefined.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_RestorePlaylist(AptValue *pThis, int nParams)
{
    int playlistId = GetIntParam(0);

    TheFrontEndManager::Instance().GetMusicPlayerManager().RestorePlaylist(playlistId);

    return AptValueFactory::CreateUndefined();
}

// 0x837DDD78
/**
  \brief Sets the profile's music volume.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the volume.
  \return         Undefined.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_SetMusicVolume(AptValue *pThis, int nParams)
{
    float volume = GetFloatParam(0);
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    profileBackEnd->SetMusicVolume(volume);

    return AptValueFactory::CreateUndefined();
}

// 0x837DDDC8
/**
  \brief The profile's music volume.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The volume as a float.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_GetMusicVolume(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    float volume = profileBackEnd->GetMusicVolume();

    return AptValueFactory::CreateFloat(volume);
}

// 0x837DDE10
/**
  \brief Opens the sidekick's one-song popup.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_OpenOneSongPopup(AptValue *pThis, int nParams)
{
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Sidekick));
    be_sk->OpenOneSongPopup();

    return AptValueFactory::CreateUndefined();
}

// 0x837DDE50
/**
  \brief Opens the sidekick's save-playlist popup.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_OpenSavePlaylistPopup(AptValue *pThis, int nParams)
{
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Sidekick));
    be_sk->OpenSavePlaylistPopup();

    return AptValueFactory::CreateUndefined();
}

// 0x837DDE90
/**
  \brief The number of songs the music player knows.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *MusicPlayerCmdTranslator::sMethod_GetNumTotalSongs(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(TheFrontEndManager::Instance().GetMusicPlayerManager().GetNumTotalSongs());
}

// 0x837DDEC8
/**
  \brief The ids of every song the music player knows, in its default order.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The ids as an array of integers, or undefined when the array could not be allocated.
*/
#line 331
AptValue *MusicPlayerCmdTranslator::sMethod_GetDefaultSongList(AptValue *pThis, int nParams)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    XCORE_ASSERT(profileBackEnd);

    AptValue **pSongs = NULL;
    AptValue *retval = NULL;

    // CreateArray copies the values, so the temporary list is freed again below.
    int numSongs = TheFrontEndManager::Instance().GetMusicPlayerManager().GetNumTotalSongs();
    pSongs = new (kMemCategory_FE, "Apt-Param", EA::Allocator::MEM_PERM) AptValue *[numSongs];
    XCORE_ASSERT(pSongs);

    for (int i = 0; i < numSongs; ++i)
    {
        pSongs[i] = AptValueFactory::CreateInteger(TheFrontEndManager::Instance().GetMusicPlayerManager().GetSongIDFromIndex(i));
    }

    if (pSongs == NULL)
    {
        retval = AptValueFactory::CreateUndefined();
    }
    else
    {
        retval = AptValueFactory::CreateArray(numSongs, pSongs);
        delete[] pSongs;
    }

    return retval;
}

} // namespace FE
} // namespace Sk8
