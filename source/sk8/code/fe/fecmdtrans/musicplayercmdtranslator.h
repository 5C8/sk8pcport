// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::MusicPlayerCmdTranslator: the "MusicPlayer" Apt command translator (soundtrack playlists and playback).

#ifndef FE_FECMDTRANS_MUSICPLAYERCMDTRANSLATOR_H
#define FE_FECMDTRANS_MUSICPLAYERCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions the Flash front end's music player calls to edit playlists, pick the music
/// mode and control song playback and volume.
class MusicPlayerCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetNumPlaylists;
    static AptNativeFunction *psMethod_GetPlaylist;
    static AptNativeFunction *psMethod_SetPlaylistOrder;
    static AptNativeFunction *psMethod_SetNumSongsInPlaylist;
    static AptNativeFunction *psMethod_GetMusicMode;
    static AptNativeFunction *psMethod_SetMusicMode;
    static AptNativeFunction *psMethod_GetIsShuffle;
    static AptNativeFunction *psMethod_SetIsShuffle;
    static AptNativeFunction *psMethod_Stop;
    static AptNativeFunction *psMethod_Play;
    static AptNativeFunction *psMethod_PlayPlaylist;
    static AptNativeFunction *psMethod_PlayNextSong;
    static AptNativeFunction *psMethod_PlayPrevSong;
    static AptNativeFunction *psMethod_GetCurrentSongId;
    static AptNativeFunction *psMethod_GetCurrentSongIndex;
    static AptNativeFunction *psMethod_GetSongInfo;
    static AptNativeFunction *psMethod_GetCurrentSongInfo;
    static AptNativeFunction *psMethod_GetCurrentPlaylistId;
    static AptNativeFunction *psMethod_RestorePlaylist;
    static AptNativeFunction *psMethod_OpenOneSongPopup;
    static AptNativeFunction *psMethod_OpenSavePlaylistPopup;
    static AptNativeFunction *psMethod_GetNumTotalSongs;
    static AptNativeFunction *psMethod_GetDefaultSongList;
    static AptNativeFunction *psMethod_SetMusicVolume;
    static AptNativeFunction *psMethod_GetMusicVolume;

    MusicPlayerCmdTranslator()
    : AptBaseCmdTranslator("MusicPlayer")
    {
    }

    virtual ~MusicPlayerCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetNumPlaylists(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPlaylist(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetPlaylistOrder(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetNumSongsInPlaylist(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMusicMode(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetMusicMode(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsShuffle(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetIsShuffle(AptValue *pThis, int nParams);

    static AptValue *sMethod_Stop(AptValue *pThis, int nParams);

    static AptValue *sMethod_Play(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPlaylist(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayNextSong(AptValue *pThis, int nParams);

    static AptValue *sMethod_PlayPrevSong(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentSongId(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentSongIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSongInfo(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentSongInfo(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentPlaylistId(AptValue *pThis, int nParams);

    static AptValue *sMethod_RestorePlaylist(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenOneSongPopup(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenSavePlaylistPopup(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumTotalSongs(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetDefaultSongList(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetMusicVolume(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMusicVolume(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_FECMDTRANS_MUSICPLAYERCMDTRANSLATOR_H
