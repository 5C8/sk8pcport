// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::MusicSystem's iPod mode: the iPod triggers, the iPod stream state and the iPod map.
/// Compiled in the audio bulk unit (audio_lib) after musicsystem.cpp, whose static kEnableMusic it reads.
#include "musicsystem.h"
#include "audio/audioassetmanager.h"
#include "fe/fe.h"
#include "path/ipathtoreal.h"

#include <string.h>

/// The iPod map's slot in the music bank (PrepareStream file ID, AudioAssetManager::UnLoadImp sfx ID).
#define MUSIC_FILE_IPOD 2
/// Key of the play list whose entries carry the iPod songs' resume nodes (its name is not in the binary).
#define MUSIC_IPOD_RESUME_PLAYLIST_KEY 0xFB6F3EEEB355D7E6ull
/// PATH event that starts the stream at the "resumenode" named value (event ID from the binary).
#define MUSIC_PATH_EVENT_START 0x0416D750u

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > FrontEndManagerSingleton;

/**
  \brief Takes an iPod trigger: sets the target state to the iPod mode with the song to play (the music system
         then moves to it), unless a chase plays, the music is off by default, or the iPod default mode is
         asked for another play list.
  \param trigger     IPOD_START, IPOD_START_PLAYLIST (the play list's first song), IPOD_RESTART (play the song
                     again) or IPOD_STOP; IPOD_MAX starts unless the iPod mode is already the target.
  \param song        The song; -1 stops.
  \param playlist    The play list key.
  \param resumenode  Node to resume the song at.
*/
// 0x828DE4C8
#line 5
void MusicSystem::IPodTrigger(MusicSystem::eIPodTrigger trigger, ePart_ipod song, unsigned __int64 playlist, int resumenode)
{
    if (!kEnableMusic)
        return;

    RecordTrigger(MUSIC_IPOD, trigger);

    if (mCurrentState.mMode == MUSIC_CHASE)
        return;




    if (mDefaultMode == MUSIC_NONE)
        return;

    if (mDefaultMode == MUSIC_IPOD && playlist != 0)
        return;

    if (trigger == IPOD_MAX)
    {
        if (mTargetState.mMode == MUSIC_IPOD)
            return;
        trigger = IPOD_START;
    }

    if (song == (ePart_ipod)-1)
    {
        song = IPOD_INVALID;
        trigger = IPOD_STOP;
    }














    MusicSystem::MusicIPodData ipodData;
    ipodData.song = song;
    ipodData.resumenode = resumenode;

    switch (trigger)
    {
        case IPOD_STOP:
            ipodData.song = IPOD_INVALID;
            break;

        case IPOD_START:
            // No song: go back to the iPod song that was interrupted.
            if (song == IPOD_INVALID && mReturnState.mMode == MUSIC_IPOD)
            {
                ipodData.song = mReturnState.mStateData.ipod.song;
                ipodData.resumenode = mReturnState.mStateData.ipod.resumenode;
            }









            if (playlist != mCurrentPlayList.GetBase().GetCollection())
            {
                SetPlayList(0, -1);
            }
            break;

        case IPOD_START_PLAYLIST:
            SetPlayList(playlist, 0);
            ChooseSong(0, true);
            ipodData.song = (ePart_ipod)GetCurrentSongID();
            if (playlist == MUSIC_IPOD_RESUME_PLAYLIST_KEY)
            {
                Attrib::Gen::aud_playlists attribPlayList(playlist, 0);
                ipodData.resumenode = attribPlayList.ipod_playlist(mCurrentPlayIndex).replay_start_node;
            }
            break;

        case IPOD_RESTART:
            // A current song that differs from the target makes the music system start it again.
            mCurrentState.mStateData.ipod = ipodData;
            mCurrentState.mStateData.ipod.song = IPOD_INVALID;
            break;

        default:
            break;
    }







    if (mCurrentState.mMode == MUSIC_IPOD && mTargetState.mMode == MUSIC_IPOD && mCurrentState.mStateData.ipod.Equals(ipodData))
        return;

    mTargetState.SetMode(MUSIC_IPOD);

    mStateReady = false;
    mTargetState.mStateData.ipod = ipodData;
}

/**
  \brief Moves the iPod stream to the target song: a new target song stops the stream and starts the song at its
         resume node; when the playing song ended, starts the next one (of the current play list, or the front
         end's music player play list).
  \return  Whether the target song changed.
*/
// 0x828F06E8
#line 105
bool MusicSystem::UpdateIPodState()
{
    static bool wasPlaying;

    bool stateChanged = false;
    const ePart_ipod song = mTargetState.mStateData.ipod.song;

    // A stream plays while it has a current node.
    bool playing = mCurrentNodeID >= 0;
    if (mCurrentState.mStateData.ipod.song != song)
    {
        stateChanged = true;
        PATH_lock("MusicSystem::UpdateIPodState", kMusicPathLockWaitForever);

        if (playing)
        {
            StopStream();
            playing = false;
        }

        if (!playing)
        {
            const int playIndex = FindIPodSongPlayIndex(song);
            if (playIndex >= 0)
            {
                MapStreamChannels(mpStreamImp, STEREO_NORMAL);
                ResetStream();
                char variable[] = "ipod";
                char resumename[] = "resumenode";
                PATH_setnamedvalue(kMusicTrackIPod, variable, playIndex);
                PATH_setnamedvalue(kMusicTrackIPod, resumename, mTargetState.mStateData.ipod.resumenode);
                PATH_event(kMusicTrackIPod, MUSIC_PATH_EVENT_START);
                LogToJuice(MUSIC_IPOD, mTargetState.mStateData.ipod.song, -1, -1, -1);
            }
        }

        PATH_unlock();
    }
    else
    {
        // The song stopped (or ended): play the next one.
        if (song != IPOD_INVALID && (playing != wasPlaying || (!playing && mSongOver)) && !playing)
        {






            // The next song of the current play list, else of the front end's music player.
            if (GetCurrentSongID() != 0)
            {
                ChooseSong(0, false);
                const ePart_ipod nextSong = (ePart_ipod)GetCurrentSongID();
                IPodTrigger(IPOD_START, nextSong, mCurrentPlayList.GetBase().GetCollection(), -1);
            }
            else
            {
                const ePart_ipod nextSong = FrontEndManagerSingleton::Instance().GetMusicPlayerManager().GetNextSongInCurrentPlaylist(song);
                IPodTrigger(IPOD_START, nextSong, 0, -1);
            }



            // The same song again: make it restart.
            if (mCurrentState.mStateData.ipod.song == mTargetState.mStateData.ipod.song)
                mCurrentState.mStateData.ipod.song = IPOD_INVALID;
            mSongOver = false;
            mStateReady = false;
        }
    }












    wasPlaying = playing;

    return stateChanged;
}

/**
  \brief Prepares the iPod map's stream, loading the map unless it is loaded.
  \param modeSwitch  Whether the stream starts a new music mode.
  \param subbank     The sub bank to stream from.
  \return            Whether the stream is ready.
*/
// 0x828FEA30
#line 192
bool MusicSystem::LoadIPodData(bool modeSwitch, int subbank)
{
    static char iPodMapFileName[] = "data\\audio/music/ipod.mpf";


















    return PrepareStream(modeSwitch, (mpIPodMapfile == NULL) ? iPodMapFileName : NULL, kMusicTrackIPod, MUSIC_FILE_IPOD, subbank);
}

/**
  \brief Stops the iPod stream, destroys its track and unloads the iPod map.
  \return  Whether no music task is pending any more.
*/
// 0x828FC830
#line 217
bool MusicSystem::UnloadIPodData()
{

    StopStream();


    PATH_destroy(kMusicTrackIPod);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Music, MUSIC_FILE_IPOD);

    mpIPodMapfile = NULL;
    return !CheckPendingTasks();
}

} // namespace Audio
} // namespace Sk8
