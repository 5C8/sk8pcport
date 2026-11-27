// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::MusicPlayerManager: front-end music player (playlists, shuffle, song info).

#ifndef FE_FE_MUSICPLAYERMAN_H
#define FE_FE_MUSICPLAYERMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_profile.h"
#include "generated/attribsys/classes/aud_playlists.h"

namespace Sk8 {
namespace FE {

/// Plays the in-game playlists defined by the aud_playlists attribute class (the "iPod" songs).
class MusicPlayerManager
{
    Attrib::Gen::aud_playlists mIPodAttrib;

public:
    MusicPlayerManager();

    ~MusicPlayerManager()
    {
    }

    void PlayPlaylist(int playlistId, int songIndex);

    void Stop();

    void SetIsShuffle(bool bShuffle);

    bool GetIsShuffle() const;

    void PlayNextSong();

    void PlayPrevSong();

    void Play(ePart_ipod songId);

    void RestorePlaylist(int playlistId);

    void GetSongInfo(ePart_ipod songId, char *artist, char *title, char *album);

    void GetCurrentSongInfo(char *artist, char *title, char *album);

    ePart_ipod GetCurrentSongID() const;

    int GetCurrentSongIndex() const;

    ePart_ipod GetNextSongInCurrentPlaylist(ePart_ipod songId);

    ePart_ipod GetSongIDFromIndex(int index) const;

    int GetNumTotalSongs() const;

    void SetPlaylistOrder(int playlistId, int order, ePart_ipod songId);

    void SetNumSongsInPlaylist(int playlistId, int numSongs);

    void SwitchMusicMode(Sk8::BE::ProfileBackEnd::eMusicMode mode);

    void RevertMusicMode();

private:
    void ShufflePlaylist(int playlistId);

    void SortPlaylist(int playlistId);

    ePart_ipod GetNextSong(int playlistId, ePart_ipod songId);

    ePart_ipod GetPrevSong(int playlistId, ePart_ipod songId);
};

} // namespace FE
} // namespace Sk8

#endif // FE_FE_MUSICPLAYERMAN_H
