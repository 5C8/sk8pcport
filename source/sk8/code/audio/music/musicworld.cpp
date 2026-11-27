// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::MusicSystem's environment mode: the environment triggers, the environment stream state and the world map.
/// Compiled in the audio bulk unit (audio_lib) after musicsystem.cpp, whose statics kEnableMusic and
/// kEnableEnvironment it reads and whose Find*SongPlayIndex the unit inlines here.
#include "musicsystem.h"
#include "audio/audioassetmanager.h"
#include "path/ipathtoreal.h"
#include "rw/math/random.h"

#include <string.h>

/// The world map's slot in the music bank (PrepareStream file ID, AudioAssetManager::UnLoad sfx ID).
#define MUSIC_FILE_WORLD 0
/// PATH events that start the environment streams (event IDs from the binary).
#define MUSIC_PATH_EVENT_QUAD 0x01724088u
#define MUSIC_PATH_EVENT_DJ_FIRST 0x01BAEADBu
#define MUSIC_PATH_EVENT_LOCATION 0x01598071u
#define MUSIC_PATH_EVENT_GARAGEBAND 0x01E33E59u
#define MUSIC_PATH_EVENT_IPOD 0x0416D750u
/// A DJ's nodes in the 6-channel map: 152 per DJ (DJ 1 from node 0), the first 25 after node 2 being the ones
/// a returning play list jumps to at random.
#define MUSIC_DJ_NODE_STRIDE 152
#define MUSIC_DJ_JUMP_NODES 25
#define MUSIC_DJ_JUMP_FIRST_NODE 2

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;

/**
  \brief Takes an environment trigger: sets the target state to the environment mode with the play list,
         channel map, location and resume node given (unset values keep the current target's), choosing the
         play list's song; going back to the environment the return state left resumes its song.
  \param type            The environment type.
  \param playlist        The play list key; 0 keeps the target's.
  \param channelmaptype  The channel map; STEREO_NORMAL keeps the target's.
  \param identifier      The location; 0 keeps the target's.
  \param resumenode      Node to resume at; negative keeps the target's.
*/
// 0x828DE798
#line 5
void MusicSystem::EnvironmentTrigger(eEnvironmentType type, unsigned __int64 playlist, eChannelMapPreset channelmaptype, unsigned int identifier, int resumenode)
{
    if (!kEnableMusic)
        return;

    RecordTrigger(MUSIC_ENVIRONMENT, type);

    if (mCurrentState.mMode == MUSIC_CHASE)
        return;

    if (mDefaultMode != MUSIC_ENVIRONMENT)
        return;

    // MusicWorldData::Init's defaults, but for type and playindex (set below).
    MusicSystem::MusicWorldData worldData;
    worldData.playlist = 0;
    worldData.channelmaptype = STEREO_NORMAL;
    worldData.identifier = 0;
    worldData.resumenode = -1;
    worldData.rockStarBeginTime = 0.0;
    if (mTargetState.mMode == MUSIC_ENVIRONMENT)
        worldData = mTargetState.mStateData.world;

    worldData.type = type;
    worldData.playindex = -1;

    if (playlist != 0)
        worldData.playlist = playlist;
    if (channelmaptype != STEREO_NORMAL)
        worldData.channelmaptype = channelmaptype;
    if (identifier != 0)
        worldData.identifier = identifier;
    if (resumenode >= 0)
        worldData.resumenode = resumenode;

    if (mCurrentState.mMode != MUSIC_ENVIRONMENT || mTargetState.mMode != MUSIC_ENVIRONMENT)
    {
        // Back to the song the environment was left at.
        if (mReturnState.mMode == MUSIC_ENVIRONMENT && worldData.playlist != 0)
        {



            if (type == mReturnState.mStateData.world.type && worldData.playlist == mReturnState.mStateData.world.playlist
                && mReturnState.mStateData.world.playindex == -1 && worldData.channelmaptype == mReturnState.mStateData.world.channelmaptype)
            {
                worldData.resumenode = mReturnState.mStateData.world.resumenode;
                worldData.rockStarBeginTime = mReturnState.mStateData.world.rockStarBeginTime;
            }
        }

        if (worldData.playlist != 0)
            worldData.playindex = ChooseSong(worldData.playlist, true);
    }

    if (mCurrentState.mMode == MUSIC_ENVIRONMENT && mTargetState.mMode == MUSIC_ENVIRONMENT && mCurrentState.mStateData.world.Equals(worldData))
        return;

    mTargetState.SetMode(MUSIC_ENVIRONMENT);
    mTargetState.mStateData.world = worldData;
    mStateReady = false;
}

/**
  \brief Moves the environment stream to the target: a new environment type or channel map switches the stream
         track (the iPod map's for QUAD_FROMIPOD and DJLOCATION_2CHAN) and waits for it; a new song starts the play
         list's part of the channel map's kind (quad, DJ, location, garage band or iPod) through its PATH named
         values and event; when the playing song ended, the next song of the play list is chosen.
  \return  Whether a new song was started.
*/
// 0x828FEA78
#line 73
bool MusicSystem::UpdateEnvironmentState()
{
    static bool wasPlaying;

    if (!kEnableEnvironment)
        return false;

    MusicSystem::MusicWorldData &target = mTargetState.mStateData.world;
    MusicSystem::MusicWorldData &current = mCurrentState.mStateData.world;
    bool stateChanged = false;

    if (current.type != target.type || current.channelmaptype != target.channelmaptype)
    {
        mStateReady = false;

        // A streamed environment (ENV_DJ .. ENV_QUAD).
        if ((unsigned int)(target.type - ENV_DJ) <= ENV_QUAD - ENV_DJ)
        {
            // The quad maps that play iPod songs stream from the iPod map's track.
            int trackhandle = kMusicTrackWorld;
            if (target.channelmaptype == QUAD_FROMIPOD || target.channelmaptype == DJLOCATION_2CHAN)
                trackhandle = kMusicTrackIPod;

            MusicTask *task = SwitchStreamTask(trackhandle, mpStreamImp);
            if (task != NULL)
                mPendingTasks.push_back(task);

            mStateReady = IsStateReallyReady();
        }

        current.type = target.type;
        if (!mStateReady)
            return false;
    }

    // A stream plays while it has a current node.
    bool playing = mCurrentNodeID >= 0;

    if (current.playlist != target.playlist || current.playindex != target.playindex || current.channelmaptype != target.channelmaptype
        || current.identifier != target.identifier)
    {
        Attrib::Gen::aud_playlists playListAttrib(target.playlist, 0);
        char resumename[] = "resumenode";

        stateChanged = true;
        PATH_lock("MusicSystem::UpdateEnvironmentState", kMusicPathLockWaitForever);

        if (playing)
        {
            StopStream();
            playing = false;
        }

        // A play list with no history yet starts its DJ at the beginning (MUSIC_PATH_EVENT_DJ_FIRST).
        const bool firstPlay = GetPlayHistory(target.playlist, false) == NULL;
        SetPlayList(target.playlist, target.playindex);

        if (target.playlist != 0 && target.playindex < 0)
        {
            target.playindex = ChooseSong(0, true);
            if (target.playindex < 0)
            {
                // The binary passes the key first and the index second, against the format's order.
#line 147
                XCORE_PRINT("AudioMusic", "[MUSIC] playlist error: ChooseStartSong returned %d (playListKey=0x%X)\n", target.playlist, target.playindex);
            }
        }

        if (!playing)
        {
            MapStreamChannels(mpStreamImp, playListAttrib.channelmaptype());

            switch (playListAttrib.channelmaptype())
            {
                case QUAD_NORMAL:
                case QUAD_FAKESURROUND:
                {
                    const ePart_quad song = playListAttrib.quad_playlist(target.playindex).song;
                    const int partIndex = FindQuadSongPlayIndex(song);
                    if (partIndex >= 0)
                    {
                        char contestname[] = "quadpart";
                        PATH_setnamedvalue(mActiveStreamTrackID, contestname, partIndex);
                        PATH_setnamedvalue(mActiveStreamTrackID, resumename, target.resumenode);
                        ResetStream();
                        PATH_event(mActiveStreamTrackID, MUSIC_PATH_EVENT_QUAD);
                        LogToJuice(MUSIC_ENVIRONMENT, song, 3, target.channelmaptype, target.identifier);
                    }
                    break;
                }

                case DJLOCATION_6CHAN:
                {
                    const ePart_env6chan song = playListAttrib.dj_playlist(target.playindex).song;
                    const int partIndex = Find6ChannelSongPlayIndex(song);
                    if (partIndex >= 0)
                    {
                        char djname[] = "dj";
                        PATH_setnamedvalue(mActiveStreamTrackID, djname, partIndex);
                        PATH_setnamedvalue(mActiveStreamTrackID, resumename, target.resumenode);
                        ResetStream();

                        if (firstPlay)
                        {
                            PATH_event(mActiveStreamTrackID, MUSIC_PATH_EVENT_DJ_FIRST);
                        }
                        else
                        {
                            // A returning play list jumps to one of its DJ's nodes at random.
                            int firstNode = -1;
                            switch (partIndex)
                            {
                                case 1:
                                    firstNode = 0;
                                    break;
                                case 2:
                                    firstNode = MUSIC_DJ_NODE_STRIDE;
                                    break;
                                case 3:
                                    firstNode = 2 * MUSIC_DJ_NODE_STRIDE;
                                    break;
                                case 4:
                                    firstNode = 3 * MUSIC_DJ_NODE_STRIDE;
                                    break;
                            }
                            PATH_jump(mActiveStreamTrackID, rw::math::Random() % MUSIC_DJ_JUMP_NODES + firstNode + MUSIC_DJ_JUMP_FIRST_NODE);
                        }
                        LogToJuice(MUSIC_ENVIRONMENT, song, 1, target.channelmaptype, target.identifier);
                    }
                    break;
                }

                case DJLOCATION_3CHAN:
                {
                    const ePart_env3chan song = playListAttrib.location_playlist(target.playindex).song;
                    const int partIndex = Find3ChannelSongPlayIndex(song);
                    if (partIndex >= 0)
                    {
                        char locationname[] = "loc";
                        PATH_setnamedvalue(mActiveStreamTrackID, locationname, partIndex);
                        PATH_setnamedvalue(mActiveStreamTrackID, resumename, target.resumenode);
                        ResetStream();
                        PATH_event(mActiveStreamTrackID, MUSIC_PATH_EVENT_LOCATION);
                        LogToJuice(MUSIC_ENVIRONMENT, song, 1, target.channelmaptype, target.identifier);
                    }
                    break;
                }

                case LOCATION_MONO:
                {
                    const ePart_garage_band song = playListAttrib.garageband_playlist(target.playindex).song;
                    const int partIndex = FindMonoSongPlayIndex(song);
                    if (partIndex >= 0)
                    {
                        char garagebandname[] = "gb";
                        PATH_setnamedvalue(mActiveStreamTrackID, garagebandname, partIndex);
                        PATH_setnamedvalue(mActiveStreamTrackID, resumename, target.resumenode);
                        ResetStream();
                        PATH_event(mActiveStreamTrackID, MUSIC_PATH_EVENT_GARAGEBAND);
                        LogToJuice(MUSIC_ENVIRONMENT, song, 1, target.channelmaptype, target.identifier);
                    }
                    break;
                }

                case QUAD_FROMIPOD:
                case DJLOCATION_2CHAN:
                {
                    const ePart_ipod song = playListAttrib.ipod_playlist(target.playindex).song;
                    const int playIndex = FindIPodSongPlayIndex(song);
                    if (playIndex >= 0)
                    {
                        ResetStream();
                        char variable[] = "ipod";
                        PATH_setnamedvalue(mActiveStreamTrackID, variable, playIndex);
                        PATH_setnamedvalue(mActiveStreamTrackID, resumename, target.resumenode);
                        PATH_event(mActiveStreamTrackID, MUSIC_PATH_EVENT_IPOD);
                        LogToJuice(MUSIC_IPOD, song, 1, target.channelmaptype, target.identifier);
                    }
                    break;
                }

                default:
                    break;
            }
        }

        PATH_unlock();
    }
    else if (current.playindex >= 0 && (playing != wasPlaying || (!playing && mSongOver)) && !playing)
    {
        // The song ended: choose the play list's next song.
        if (GetCurrentSongID() != 0)
        {
            const int playindex = ChooseSong(0, false);
            mCurrentPlayIndex = playindex;
            target.playindex = playindex;
        }

        // The same song again: make it restart.
        if (current.playindex == target.playindex)
            current.playindex = -1;

        mSongOver = false;
        mStateReady = false;
        target.resumenode = 0;
    }

    wasPlaying = playing;
    return stateChanged;
}

/**
  \brief Prepares the world map's stream, loading the map unless it is loaded.
  \param modeSwitch  Whether the stream starts a new music mode.
  \param subbank     The sub bank to stream from.
  \return            Whether the stream is ready.
*/
// 0x828FF470
#line 305
bool MusicSystem::LoadWorldData(bool modeSwitch, int subbank)
{
    static char worldMapFileName[] = "data\\audio/music/world.mpf";
    return PrepareStream(modeSwitch, (mpWorldMapfile == NULL) ? worldMapFileName : NULL, kMusicTrackWorld, MUSIC_FILE_WORLD, subbank);
}

/**
  \brief Stops the world stream, destroys its track and unloads the world map.
  \return  Whether no music task is pending any more.
*/
// 0x828FC8F8
#line 312
bool MusicSystem::UnloadWorldData()
{

    StopStream();


    PATH_destroy(kMusicTrackWorld);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_Music, MUSIC_FILE_WORLD);

    mpWorldMapfile = NULL;
    return !CheckPendingTasks();
}

} // namespace Audio
} // namespace Sk8
