// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MusicPlayerManager: the front end's music player (the profile's playlists of iPod songs, next/previous,
/// shuffle and sort, and switching between world music, the music player and silence).

#include "fe_musicplayerman.h"

#include "fe.h"
#include "audio/music/musicsystem.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/main/bestate_partyplay.h"
#include "be/missions/be_missionmanager.h"
#include "rw/math/random.h"

/// Attrib key of the aud_playlists collection that lists every iPod song (Attrib::StringToKey("ipod_playlist")).
#define IPOD_PLAYLIST_COLLECTION_KEY 0xE7CC11BB107155ECull

/// Random swaps ShufflePlaylist makes in a playlist.
enum { kNumShuffleSwaps = 100 };

namespace Sk8 {
namespace FE {

/// The music system singleton.
typedef SingletonHolder<Sk8::Audio::MusicSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::MusicSystem> > TheMusicSystem;
/// The front-end manager singleton.
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The back-end state manager singleton.
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

// 0x838020B0
/**
  \brief Binds the attribute reader to the collection of every iPod song.
*/
MusicPlayerManager::MusicPlayerManager()
: mIPodAttrib((const Attrib::Collection *)NULL, 0)
{
    mIPodAttrib.Change(IPOD_PLAYLIST_COLLECTION_KEY);
}

// 0x83802100
/**
  \brief Makes a playlist current and starts it, at a song when the index is in range, else at its first song.
  \param playlistId  The profile playlist.
  \param songIndex   Index of the song to start at (out of range: the first song).
*/
void MusicPlayerManager::PlayPlaylist(int playlistId, int songIndex)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);

    profileBackEnd->SetCurrentPlaylist(playlistId);
    profileBackEnd->SetCurrentSongIndex(0);

    ePart_ipod songId = profileBackEnd->GetPlaylist(playlistId)[0];

    if (songIndex >= 0 && songIndex < profileBackEnd->GetNumSongsInPlaylist(playlistId))
    {
        profileBackEnd->SetCurrentSongIndex(songIndex);
        songId = profileBackEnd->GetPlaylist(playlistId)[songIndex];
    }

    Sk8::Audio::MusicSystem &musicSystem = TheMusicSystem::Instance();
    musicSystem.IPodTrigger(Sk8::Audio::MusicSystem::IPOD_START, songId, 0, -1);
}

// 0x838021D0
/**
  \brief Stops the music player's song.
*/
void MusicPlayerManager::Stop()
{
    Sk8::Audio::MusicSystem &musicSystem = TheMusicSystem::Instance();
    musicSystem.IPodTrigger(Sk8::Audio::MusicSystem::IPOD_STOP, IPOD_INVALID, 0, -1);
}

// 0x83802210
/**
  \brief Plays the song after the current one in the current playlist (wrapping to its start).
*/
void MusicPlayerManager::PlayNextSong()
{
    Sk8::Audio::MusicSystem &musicSystem = TheMusicSystem::Instance();
    ePart_ipod songId = musicSystem.CurrentSongID();

    const Sk8::BE::ProfileBackEnd *profileBackEnd = (const Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
    ePart_ipod nextSongId = GetNextSong(profileBackEnd->GetCurrentPlaylist(), songId);
    musicSystem.IPodTrigger(Sk8::Audio::MusicSystem::IPOD_START, nextSongId, 0, -1);
}

// 0x83802290
/**
  \brief Plays the song before the current one in the current playlist (wrapping to its end).
*/
void MusicPlayerManager::PlayPrevSong()
{
    Sk8::Audio::MusicSystem &musicSystem = TheMusicSystem::Instance();
    ePart_ipod songId = musicSystem.CurrentSongID();

    const Sk8::BE::ProfileBackEnd *profileBackEnd = (const Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
    ePart_ipod prevSongId = GetPrevSong(profileBackEnd->GetCurrentPlaylist(), songId);
    musicSystem.IPodTrigger(Sk8::Audio::MusicSystem::IPOD_START, prevSongId, 0, -1);
}

// 0x83802310
/**
  \brief Plays a song (restarting it, and showing its chyron again, when it is already playing) and makes its
         place in the current playlist the current song index (-1 when the playlist lacks it).
  \param songId  The song.
*/
void MusicPlayerManager::Play(ePart_ipod songId)
{
    Sk8::Audio::MusicSystem &musicSystem = TheMusicSystem::Instance();

    if (songId == musicSystem.CurrentSongID())
    {
        musicSystem.IPodTrigger(Sk8::Audio::MusicSystem::IPOD_RESTART, songId, 0, -1);

        TheFrontEndManager::Instance().GetChyron().Display(songId);
    }
    else
    {
        musicSystem.IPodTrigger(Sk8::Audio::MusicSystem::IPOD_START, songId, 0, -1);
    }

    Sk8::BE::ProfileBackEnd *profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
    int playlistId = profileBackEnd->GetCurrentPlaylist();
    ePart_ipod *songArray = profileBackEnd->GetPlaylist(playlistId);

    int currentIndex = -1;

    for (int i = 0; i < profileBackEnd->GetNumSongsInPlaylist(playlistId); ++i)
    {
        if (songId == songArray[i])
        {
            currentIndex = i;
            break;
        }
    }

    profileBackEnd->SetCurrentSongIndex(currentIndex);
}

// 0x83802438
/**
  \brief Refills a playlist with every iPod song, in the attribute collection's order.
  \param playlistId  The profile playlist.
*/
void MusicPlayerManager::RestorePlaylist(int playlistId)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);

    int numSongs = TheMusicSystem::Instance().GetNumIPodSongs();
    Sk8::Audio::IPodSongInfo ipodSongInfo;

    for (int j = 0; j < numSongs; ++j)
    {
        ipodSongInfo = mIPodAttrib.ipod_playlist(j);
        profileBackEnd->SetPlaylist(playlistId, j, ipodSongInfo.song);
    }

    profileBackEnd->SetNumSongsInPlaylist(playlistId, numSongs);
}

// 0x83802520
/**
  \brief Gets a song's artist, title and album.
  \param songId  The song.
  \param artist  Receives the artist.
  \param title   Receives the title.
  \param album   Receives the album.
*/
void MusicPlayerManager::GetSongInfo(ePart_ipod songId, char *artist, char *title, char *album)
{
    Sk8::Audio::MusicSystem &musicSystem = TheMusicSystem::Instance();
    musicSystem.GetSongInfo(songId, artist, title, album);
}

// 0x83802570
/**
  \brief Gets the playing song's artist, title and album.
  \param artist  Receives the artist.
  \param title   Receives the title.
  \param album   Receives the album.
*/
void MusicPlayerManager::GetCurrentSongInfo(char *artist, char *title, char *album)
{
    GetSongInfo(GetCurrentSongID(), artist, title, album);
}

// 0x838025C0
/**
  \brief The song the music system is playing.
*/
ePart_ipod MusicPlayerManager::GetCurrentSongID() const
{
    Sk8::Audio::MusicSystem &musicSystem = TheMusicSystem::Instance();
    ePart_ipod songId = musicSystem.CurrentSongID();
    return songId;
}

// 0x838025F8
/**
  \brief The profile's current song index.
*/
int MusicPlayerManager::GetCurrentSongIndex() const
{
    const Sk8::BE::ProfileBackEnd *profileBackEnd = (const Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);

    return profileBackEnd->GetCurrentSongIndex();
}

// 0x83802630
/**
  \brief The song after a song in the current playlist (also makes it the current song index).
  \param songId  The song.
*/
ePart_ipod MusicPlayerManager::GetNextSongInCurrentPlaylist(ePart_ipod songId)
{
    const Sk8::BE::ProfileBackEnd *profileBackEnd = (const Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);

    return GetNextSong(profileBackEnd->GetCurrentPlaylist(), songId);
}

// 0x83802688
/**
  \brief The song after a song in a playlist, wrapping to its start, and makes it the current song index.
         A song the playlist lacks counts as the current song index.
  \param playlistId  The profile playlist.
  \param songId      The song.
  \return            The next song.
*/
ePart_ipod MusicPlayerManager::GetNextSong(int playlistId, ePart_ipod songId)
{
    // The binary checks the playlist id against the song count limit (MAX_SONGS_IN_PLAYLISTS), not
    // MAX_PLAYLISTS. Kept as shipped.
#line 188
    XCORE_ASSERT(playlistId >= 0 && playlistId < Sk8::BE::ProfileBackEnd::MAX_SONGS_IN_PLAYLISTS);

    Sk8::BE::ProfileBackEnd *profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
    int currentIndex = profileBackEnd->GetCurrentSongIndex();
    ePart_ipod *songArray = profileBackEnd->GetPlaylist(playlistId);

    for (int i = 0; i < profileBackEnd->GetNumSongsInPlaylist(playlistId); ++i)
    {
        if (songId == songArray[i])
        {
            currentIndex = i;
            break;
        }
    }

    ++currentIndex;
    if (currentIndex >= profileBackEnd->GetNumSongsInPlaylist(playlistId))
    {
        currentIndex = 0;
    }

    profileBackEnd->SetCurrentSongIndex(currentIndex);

    return songArray[currentIndex];
}

// 0x838027B0
/**
  \brief The song before a song in a playlist, wrapping to its end, and makes it the current song index.
         A song the playlist lacks counts as the current song index.
  \param playlistId  The profile playlist.
  \param songId      The song.
  \return            The previous song.
*/
ePart_ipod MusicPlayerManager::GetPrevSong(int playlistId, ePart_ipod songId)
{
    // Same song-count bound as GetNextSong (shipped).
#line 219
    XCORE_ASSERT(playlistId >= 0 && playlistId < Sk8::BE::ProfileBackEnd::MAX_SONGS_IN_PLAYLISTS);

    Sk8::BE::ProfileBackEnd *profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
    int currentIndex = profileBackEnd->GetCurrentSongIndex();
    ePart_ipod *songArray = profileBackEnd->GetPlaylist(playlistId);

    for (int i = 0; i < profileBackEnd->GetNumSongsInPlaylist(playlistId); ++i)
    {
        if (songId == songArray[i])
        {
            currentIndex = i;
            break;
        }
    }

    --currentIndex;
    if (currentIndex < 0)
    {
        currentIndex = profileBackEnd->GetNumSongsInPlaylist(playlistId) - 1;
    }

    profileBackEnd->SetCurrentSongIndex(currentIndex);

    return songArray[currentIndex];
}

// 0x838028D8
/**
  \brief Shuffles a playlist by swapping random pairs of its songs.
  \param playlistId  The profile playlist.
*/
void MusicPlayerManager::ShufflePlaylist(int playlistId)
{
#line 249
    XCORE_ASSERT(playlistId >= 0 && playlistId < Sk8::BE::ProfileBackEnd::MAX_PLAYLISTS);

    Sk8::BE::ProfileBackEnd *profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
    ePart_ipod *songArray = profileBackEnd->GetPlaylist(playlistId);

    for (int i = 0; i < kNumShuffleSwaps; ++i)
    {
        int index1 = rw::math::Random() % profileBackEnd->GetNumSongsInPlaylist(playlistId);
        int index2 = rw::math::Random() % profileBackEnd->GetNumSongsInPlaylist(playlistId);

        ePart_ipod temp = songArray[index1];
        songArray[index1] = songArray[index2];
        songArray[index2] = temp;
    }
}

// 0x83802A18
/**
  \brief Puts a playlist's songs back in the attribute collection's order.
  \param playlistId  The profile playlist.
*/
void MusicPlayerManager::SortPlaylist(int playlistId)
{
#line 268
    XCORE_ASSERT(playlistId >= 0 && playlistId < Sk8::BE::ProfileBackEnd::MAX_PLAYLISTS);

    Sk8::BE::ProfileBackEnd *profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
    ePart_ipod *songArray = profileBackEnd->GetPlaylist(playlistId);

    // Walk every iPod song in collection order; each one the playlist has is swapped into the next sorted slot.
    int count = 0;
    for (int i = count; i < GetNumTotalSongs(); ++i)
    {
        ePart_ipod song = GetSongIDFromIndex(i);

        for (int j = 0; j < profileBackEnd->GetNumSongsInPlaylist(playlistId); ++j)
        {
            if (songArray[j] == song)
            {
                ePart_ipod temp = songArray[count];
                songArray[count] = song;
                songArray[j] = temp;
                ++count;
                break;
            }
        }
    }
}

// 0x83802B70
/**
  \brief The iPod song at an index of the attribute collection.
  \param index  Index in the collection.
*/
ePart_ipod MusicPlayerManager::GetSongIDFromIndex(int index) const
{
#line 299
    XCORE_ASSERT(index >=0 && index <= GetNumTotalSongs());
    Sk8::Audio::IPodSongInfo ipodSongInfo = mIPodAttrib.ipod_playlist(index);

    return ipodSongInfo.song;
}

// 0x83802C30
/**
  \brief Number of iPod songs in the attribute collection.
*/
int MusicPlayerManager::GetNumTotalSongs() const
{
    return mIPodAttrib.Num_ipod_playlist();
}

// 0x83802C58
/**
  \brief Puts a song at a place in a playlist.
  \param playlistId  The profile playlist.
  \param order       Place in the playlist.
  \param songId      The song.
*/
void MusicPlayerManager::SetPlaylistOrder(int playlistId, int order, ePart_ipod songId)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
#line 313
    XCORE_ASSERT(profileBackEnd);
    profileBackEnd->SetPlaylist(playlistId, order, songId);
}

// 0x83802CD0
/**
  \brief Sets a playlist's song count, clearing the slots past it, and for the current playlist finds the
         playing song's new index (-1 when it is gone).
  \param playlistId  The profile playlist.
  \param numSongs    New number of songs.
*/
void MusicPlayerManager::SetNumSongsInPlaylist(int playlistId, int numSongs)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
#line 320
    XCORE_ASSERT(profileBackEnd);
    profileBackEnd->SetNumSongsInPlaylist(playlistId, numSongs);

    if (numSongs < GetNumTotalSongs())
    {
        for (int i = numSongs; i < GetNumTotalSongs(); ++i)
        {
            profileBackEnd->SetPlaylist(playlistId, i, IPOD_INVALID);
        }
    }

    if (playlistId != profileBackEnd->GetCurrentPlaylist())
        return;

    ePart_ipod *songArray = profileBackEnd->GetPlaylist(playlistId);
    int currentIndex = -1;

    for (int i = 0; i < profileBackEnd->GetNumSongsInPlaylist(playlistId); ++i)
    {
        if (GetCurrentSongID() == songArray[i])
        {
            currentIndex = i;
            break;
        }
    }

    profileBackEnd->SetCurrentSongIndex(currentIndex);
}

// 0x83802E30
/**
  \brief Switches the music mode: world music, silence or the music player (which restarts the current
         playlist at the current song), and stores it in the party-play state during a party-play mission,
         else in the profile.
  \param mode  The new music mode.
*/
void MusicPlayerManager::SwitchMusicMode(Sk8::BE::ProfileBackEnd::eMusicMode mode)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
#line 353
    XCORE_ASSERT(profileBackEnd);

    Sk8::BE::ProfileBackEnd::eMusicMode musicMode = mode;

    Sk8::Audio::MusicSystem &musicSystem = TheMusicSystem::Instance();

    if (musicMode == Sk8::BE::ProfileBackEnd::eMusicMode_World)
    {
        musicSystem.SetDefaultMode(Sk8::Audio::MusicSystem::MUSIC_ENVIRONMENT);
    }
    else if (musicMode == Sk8::BE::ProfileBackEnd::eMusicMode_Off)
    {
        musicSystem.SetDefaultMode(Sk8::Audio::MusicSystem::MUSIC_NONE);
    }
    else if (musicMode == Sk8::BE::ProfileBackEnd::eMusicMode_MusicPlayer)
    {
        musicSystem.SetDefaultMode(Sk8::Audio::MusicSystem::MUSIC_IPOD);
        PlayPlaylist(profileBackEnd->GetCurrentPlaylist(), profileBackEnd->GetCurrentSongIndex());
    }

    if (!Sk8::BE::MissionBackEndManager::IsPartyPlayMission())
    {
        profileBackEnd->SetMusicMode(mode);
    }
    else
    {
        Sk8::BackEndState_PartyPlay *be_pp = (Sk8::BackEndState_PartyPlay *)TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay);
        be_pp->SetMusicMode(mode);
    }
}

// 0x83802F50
/**
  \brief Sets the music system's default mode back to the profile's music mode.
*/
void MusicPlayerManager::RevertMusicMode()
{
    const Sk8::BE::ProfileBackEnd *profileBackEnd = (const Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
#line 391
    XCORE_ASSERT(profileBackEnd);
    Sk8::BE::ProfileBackEnd::eMusicMode musicMode = profileBackEnd->GetMusicMode();

    Sk8::Audio::MusicSystem &musicSystem = TheMusicSystem::Instance();

    if (musicMode == Sk8::BE::ProfileBackEnd::eMusicMode_World)
    {
        musicSystem.SetDefaultMode(Sk8::Audio::MusicSystem::MUSIC_ENVIRONMENT);
    }
    else if (musicMode == Sk8::BE::ProfileBackEnd::eMusicMode_Off)
    {
        musicSystem.SetDefaultMode(Sk8::Audio::MusicSystem::MUSIC_NONE);
    }
    else if (musicMode == Sk8::BE::ProfileBackEnd::eMusicMode_MusicPlayer)
    {
        musicSystem.SetDefaultMode(Sk8::Audio::MusicSystem::MUSIC_IPOD);
    }
}

// 0x83803008
/**
  \brief Turns playlist shuffle on or off: shuffles or sorts every playlist, finds the playing song's new index
         in the current playlist (-1 when it lacks it) and stores the setting.
  \param bShuffle  Whether to shuffle.
*/
void MusicPlayerManager::SetIsShuffle(bool bShuffle)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
#line 416
    XCORE_ASSERT(profileBackEnd);

    if (profileBackEnd->GetIsPlaylistShuffle() == bShuffle)
        return;

    for (int i = 0; i < Sk8::BE::ProfileBackEnd::MAX_PLAYLISTS; ++i)
    {
        if (bShuffle)
        {
            ShufflePlaylist(i);
        }
        else
        {
            SortPlaylist(i);
        }
    }

    int playlistId = profileBackEnd->GetCurrentPlaylist();
    ePart_ipod *songArray = profileBackEnd->GetPlaylist(playlistId);
    int currentIndex = -1;
    for (int i = 0; i < profileBackEnd->GetNumSongsInPlaylist(playlistId); ++i)
    {
        if (GetCurrentSongID() == songArray[i])
        {
            currentIndex = i;
            break;
        }
    }

    profileBackEnd->SetCurrentSongIndex(currentIndex);

    profileBackEnd->SetIsPlaylistShuffle(bShuffle);
}

// 0x83803168
/**
  \brief Whether the profile's playlists are shuffled.
*/
bool MusicPlayerManager::GetIsShuffle() const
{
    const Sk8::BE::ProfileBackEnd *profileBackEnd = (const Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
#line 455
    XCORE_ASSERT(profileBackEnd);

    return profileBackEnd->GetIsPlaylistShuffle();
}

} // namespace FE
} // namespace Sk8
