// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The music system: music modes and triggers, the streamed music tracks (PathLib), play lists
/// and the iPod (user) music.

#ifndef AUDIO_MUSIC_MUSICSYSTEM_H
#define AUDIO_MUSIC_MUSICSYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "musictasks.h"
#include "path/path.h"
#include "fe/fe_thumbnail.h"
#include "generated/attribsys/classes/aud_music.h"
#include "generated/attribsys/classes/aud_playlists.h"
#include "xcore/impl/print.h"
#include <stdio.h>
#include <string.h>
#include "path/ipathtrack.h"
namespace Attrib {

class RefSpec;

} // namespace Attrib

namespace Path {

class IPathTrack;

} // namespace Path

namespace Sk8 {
namespace Audio {

class SFXObj_Music;
class MusicDspVoice;  // musicdspvoice.h (which includes this header)

} // namespace Audio
} // namespace Sk8

namespace rw {
namespace audio {
namespace core {

class System;

} // namespace core
} // namespace audio
} // namespace rw

namespace Sk8 {
namespace Audio {

/// PathLib track handles of the music streams (named for their use; the values are the binary's):
/// the main voice instance bit (0x10000000), the project bit of the map the track belongs to
/// (0x01000000 << project: world map 0, game map 1, iPod map 2) and track 1.
enum
{
    kMusicTrackWorld = 0x11000001,      ///< the world (environment) map's stream
    kMusicTrackGame = 0x12000001,       ///< the game (chase, race) map's stream
    kMusicTrackIPod = 0x14000001,       ///< the iPod map's stream
    kMusicTracksAll = 0x17000001,       ///< the stream of all three maps
    kMusicAllPathTracks = -1,           ///< every track of every loaded map
    kMusicPathLockWaitForever = 0x7FFFFFFF  ///< PATH_lock timeout: wait until the lock is free
};

/// Holds the audio core system lock (rw::audio::core::System) for its lifetime, from construction
/// (lockNow) or from Lock().
class AudioCoreLock
{
public:
    rw::audio::core::System *pSystem;

    AudioCoreLock(bool lockNow);

    void Lock();

    ~AudioCoreLock();
};

/// The game's music player: takes mode triggers (front end, load screen, environment, chase,
/// challenge, iPod), moves from the current to the target music state through music tasks and
/// streams the songs of the play lists through PathLib tracks.
class MusicSystem
{
    // The music tasks call the private load and stream members.
    friend class MusicSyncLoadTask;
    friend class MusicAsyncLoadTask;
    friend class MusicCreateStreamTask;
    friend class MusicAcquireStreamTask;

public:
    /// Whether an update may be skipped when nothing changed.
    enum UpdateRequirement
    {
        LAZY_UPDATE = 0,
        ENSURE_UPDATE = 1,
    };

    /// Music modes (states).
    enum eMusicMode
    {
        MUSIC_INIT = 1,
        MUSIC_NONE = 2,
        MUSIC_FE = 3,
        MUSIC_LOAD = 4,
        MUSIC_ENVIRONMENT = 5,
        MUSIC_CHASE = 6,
        MUSIC_CHALLENGE = 7,
        MUSIC_IPOD = 8,
        MUSIC_MAX = 9,
    };

    /// Triggers of the music mode families: all modes, chase, front end, challenge, iPod.
    enum eMusicTrigger
    {
        ALL_READY = 0,
        ALL_INIT = 1,
        ALL_RESET = 2,
        ALL_PAUSE = 3,
        ALL_RESUME = 4,
        ALL_RETURN = 5,
        ALL_STOP = 6,
    };

    enum eChaseTrigger
    {
        CHASE_BEGIN = 0,
        CHASE_CHASING = 1,
        CHASE_CLOSEBEHIND = 2,
        CHASE_COOLDOWN = 3,
        CHASE_CAUGHT = 4,
        CHASE_ESCAPE = 5,
        CHASE_END = 6,
        CHASE_MAX = 7,
    };

    enum eFrontEndTrigger
    {
        FE_INIT = 1,
        FE_BEGIN = 2,
        FE_END = 3,
        FE_MAX = 4,
    };

    enum eChallengeTrigger
    {
        CHALLENGE_COUNTDOWN = 1,
        CHALLENGE_START = 2,
        CHALLENGE_WIN = 3,
        CHALLENGE_LOSE = 4,
        CHALLENGE_ABORT = 5,
        CHALLENGE_ENDROUND = 6,
        CHALLENGE_OVER = 7,
        CHALLENGE_EXIT = 8,
        CHALLENGE_MAX = 9,
    };

    enum eIPodTrigger
    {
        IPOD_START = 1,
        IPOD_START_PLAYLIST = 2,
        IPOD_RESTART = 3,
        IPOD_STOP = 4,
        IPOD_MAX = 5,
    };

    /// The per-mode data of a music state (MusicStateData): the trigger of the mode and what it
    /// plays. Init resets a block to "nothing requested"; Equals compares two requests.
    struct MusicData
    {
        MusicSystem::eMusicTrigger trigger;

        void Init();
    };

    struct MusicChaseData
    {
        MusicSystem::eChaseTrigger trigger;
        bool gluemode;
        bool cooldown;
        int resumenode;

        // 0x828BEEA0
        void Init()
        {
            gluemode = false;
            trigger = CHASE_MAX;
            cooldown = false;
            resumenode = -1;
        }

        // 0x828BEEC8
        bool Equals(const MusicSystem::MusicChaseData &chase)
        {
            return trigger == chase.trigger && cooldown == chase.cooldown && gluemode == chase.gluemode;
        }

        /**
          \brief Writes the fields that differ from another chase request into a report.
          \param chase      The request to compare with.
          \param reportBuf  Text buffer the differences are appended to.
        */
        // 0x828CD5C8
        void Compare(const MusicSystem::MusicChaseData &chase, char *reportBuf)
        {
            if (trigger != chase.trigger)
            {
                reportBuf += sprintf(reportBuf, "trigger = %s (%d) vs %s (%d); ",
                                     GetTriggerName(trigger), trigger, GetTriggerName(chase.trigger), chase.trigger);
            }
            if (gluemode != chase.gluemode)
                reportBuf += sprintf(reportBuf, "gluemode = %d vs %d; ", gluemode, chase.gluemode);
            if (cooldown != chase.cooldown)
                reportBuf += sprintf(reportBuf, "cooldown = %d vs %d; ", cooldown, chase.cooldown);
        }

        // 0x828BEF18
        static const char *GetTriggerName(MusicSystem::eChaseTrigger trigger)
        {
            static const char *sChaseTriggerNames[] =
            {
                "CHASE_BEGIN",
                "CHASE_CHASING",
                "CHASE_CLOSEBEHIND",
                "CHASE_COOLDOWN",
                "CHASE_CAUGHT",
                "CHASE_ESCAPE",
                "CHASE_END",
                "CHASE_MAX",
            };

            return sChaseTriggerNames[trigger];
        }
    };

    struct MusicFrontEndData
    {
        MusicSystem::eFrontEndTrigger trigger;
        Sk8::FE::eFEMusicState feState;

        // 0x828BEF38
        void Init()
        {
            trigger = FE_INIT;
            feState = Sk8::FE::eFEMusicState_Ignore;
        }

        bool Equals(const MusicSystem::MusicFrontEndData &);
    };

    struct MusicChallengeData
    {
        MusicSystem::eChallengeTrigger trigger;
        int id;
        int intensity;
        bool inWipeout;
        bool challengeOver;
        int resumenode;

        // 0x828BEF58
        void Init()
        {
            inWipeout = false;
            id = -1;
            trigger = CHALLENGE_MAX;
            resumenode = -1;
            challengeOver = false;
            intensity = 0;
        }

        // 0x828BEF90
        bool Equals(const MusicSystem::MusicChallengeData &challenge)
        {
            return trigger == challenge.trigger && intensity == challenge.intensity && inWipeout == challenge.inWipeout &&
                   challengeOver == challenge.challengeOver && id == challenge.id;
        }

        static const char *GetTriggerName(MusicSystem::eChallengeTrigger);
    };

    struct MusicWorldData
    {
        eEnvironmentType type;
        unsigned __int64 playlist;
        int playindex;
        eChannelMapPreset channelmaptype;
        unsigned int identifier;
        int resumenode;
        double rockStarBeginTime;

        // 0x828BF008
        void Init()
        {
            rockStarBeginTime = 0.0;
            playindex = -1;
            type = ENV_DJ;
            resumenode = -1;
            playlist = 0;
            channelmaptype = STEREO_NORMAL;
            identifier = 0;
        }

        // 0x828BF050 (rockStarBeginTime is not compared)
        bool Equals(const MusicSystem::MusicWorldData &world)
        {
            return type == world.type && playlist == world.playlist && playindex == world.playindex &&
                   channelmaptype == world.channelmaptype && identifier == world.identifier && resumenode == world.resumenode;
        }
    };

    struct MusicIPodData
    {
        ePart_ipod song;
        int resumenode;

        // 0x828BF0E0
        void Init()
        {
            song = IPOD_INVALID;
            resumenode = -1;
        }

        // 0x828BF100
        bool Equals(const MusicSystem::MusicIPodData &ipod)
        {
            return song == ipod.song && resumenode == ipod.resumenode;
        }
    };

    /// The data of a music state; which member is valid depends on the state's mode.
    union MusicStateData
    {
        MusicSystem::MusicData all;
        MusicSystem::MusicFrontEndData fe;
        MusicSystem::MusicChallengeData challenge;
        MusicSystem::MusicChaseData chase;
        MusicSystem::MusicWorldData world;
        MusicSystem::MusicIPodData ipod;
    };

    /// A music state: the mode (front end, load screen, environment, chase, challenge, iPod) and
    /// that mode's request. The music system keeps the target and current states and return states.
    class MusicState
    {
    public:
        MusicSystem::eMusicMode mMode;
        MusicSystem::MusicStateData mStateData;

        // The PDB lists a default constructor closure, so mode has a default; MusicSystem() builds
        // its four states with MUSIC_INIT (assumed to be that default).
        // 0x828BF140
        MusicState(MusicSystem::eMusicMode mode = MUSIC_INIT)
        : mMode(mode)
        {
        }

        /**
          \brief Switches to a mode with that mode's data reset (Init); the data of other modes is
                 invalidated (all bytes 0xFF).
          \param mode  The new mode.
        */
        // The print reports line 282 of the original header (#line).
        // 0x828CD690
#line 278
        void SetMode(MusicSystem::eMusicMode mode)
        {
            if (mode != mMode)
            {
                XCORE_PRINT("AudioMusic", "[MUSIC] 0x%X set state from %s to %s\n", this, GetModeName(mMode), GetModeName(mode));
            }

            memset(&mStateData, 0xFF, sizeof(mStateData));
            mMode = mode;

            switch (mode)
            {
            case MUSIC_FE:
                mStateData.fe.Init();
                break;
            case MUSIC_ENVIRONMENT:
                mStateData.world.Init();
                break;
            case MUSIC_CHASE:
                mStateData.chase.Init();
                break;
            case MUSIC_CHALLENGE:
                mStateData.challenge.Init();
                break;
            case MUSIC_IPOD:
                mStateData.ipod.Init();
                break;
            default:
                break;
            }
        }

        // 0x828BF150
        static const char *GetModeName(MusicSystem::eMusicMode mode)
        {
            // Indexed by eMusicMode (MUSIC_INIT is 1).
            static const char *stateNames[] =
            {
                "",
                "MUSIC_INIT",
                "MUSIC_NONE",
                "MUSIC_FE",
                "MUSIC_LOAD",
                "MUSIC_ENVIRONMENT",
                "MUSIC_CHASE",
                "MUSIC_CHALLENGE",
                "MUSIC_IPOD",
                "MUSIC_MAX",
            };

            return stateNames[mode];
        }

        bool Equals(const MusicSystem::MusicState &);
    };

    /// Where a sound comes from (position and direction) and its pan size, for the stream tracks'
    /// positioning against the camera.
    struct SoundSource
    {
        rw::math::vpu::Vector3 dir;
        rw::math::vpu::Vector3 pos;
        float pansize;

        SoundSource(rw::math::vpu::Vector3, rw::math::vpu::Vector3);

        // 0x828BF170 (dir and pos are left uninitialized)
        SoundSource()
        : pansize(10.0f)
        {
        }
    };

    static const int MAX_MUSIC_TASKS = 4;
    static const int MAX_PLAYLIST_HISTORY = 16;
private:
    char *mpWorldMapfile;
    char *mpGameMapfile;
    char *mpIPodMapfile;
    int mActiveStreamTrackID;
    Path::IPathTrack *mpStreamImp;
    SFXObj_Music *mpMusicSFXObj;
    Attrib::Gen::aud_playlists mIPodAttrib;
    Attrib::Gen::aud_music mMusicTweaks;
    Attrib::Gen::aud_playlists mCurrentPlayList;
    int mCurrentPlayIndex;
    float mVolume;
    float mRockStarLevel;
    bool mEnableMusic;
    bool mEnableAmbience;
    MusicDspVoice *mpMusicDspVoice[2];
    MusicSystem::eMusicMode mLastTriggerMode;
    int mLastTrigger;
    bool mTriggerChangedSinceUpdate;
    MusicSystem::SoundSource mWorldSoundSource;
    PlayListHistory mPlayListHistory[MAX_PLAYLIST_HISTORY];
    eastl::vector<MusicTask *,eastl::allocator> mPendingTasks;
    MusicSystem::MusicState mTargetState;
    MusicSystem::MusicState mCurrentState;
    MusicSystem::eMusicTrigger mMusicTrigger;
    bool mStateReady;
    bool mSongOver;
    int mCurrentNodeID;
    Sk8::FE::eFEMusicState mGameState;
    MusicSystem::eMusicMode mDefaultMode;
    double mLastChaseEndTime;
    double mLastInGameEntryTime;
    double mLastInGameExitTime;
    bool mAllContestRoundsOver;
    bool mQuickLoadScreen;
    bool mIsNewProfile;
    MusicSystem::MusicState mReturnState;
    MusicSystem::MusicState mInGameReturnState;
    MusicSystem::MusicWorldData mWorldReturnState;
    MusicSystem::MusicIPodData mIPodReturnState;
    MusicSystem::MusicChaseData mChaseReturnState;
    MusicSystem::MusicChallengeData mChallengeReturnState;
    bool mUserMusicActive;
    void *mNotificationListener;
    bool mbInCore;
    bool mbWasInCore;
    bool mbInNotifySphere;
    float mCurRockstarLevel;
    float mRockstarDecreaseLevel;

public:
    static unsigned __int64 RemapAttribKey(unsigned __int64 inKey);

    static unsigned __int64 ResolveRefSpecKey(Attrib::RefSpec &refSpec);

    MusicSystem();

    ~MusicSystem();

    void SetSFXObj(SFXObj_Music *pSFXObj);

    void Initialize();

    void Shutdown();

    void Update();

    void UpdateSimThread();

    ePart_ipod CurrentSongID();

    void GetSongInfo(ePart_ipod songID, char *artist, char *title, char *album);

    int GetNumIPodSongs();

    void GetTimingInfo(int &msToNextBeat, int &msToNextBar, int &msToNextPhrase);

    void MusicTrigger(MusicSystem::eMusicTrigger trigger);

    void EnvironmentTrigger(eEnvironmentType type, unsigned __int64 playlist, eChannelMapPreset channelmaptype, unsigned int identifier, int resumenode);

    void ChaseTrigger(MusicSystem::eChaseTrigger trigger, int change, const char *triggerName);

    void FrontEndTrigger(MusicSystem::eFrontEndTrigger trigger, Sk8::FE::eFEMusicState feState);

    void IPodTrigger(MusicSystem::eIPodTrigger trigger, ePart_ipod song, unsigned __int64, int playlist);

    void ChallengeTrigger(MusicSystem::eChallengeTrigger trigger, unsigned __int64 id, Sk8::Challenge::eChallengeTypes challengeType);

    MusicSystem::MusicState GetTargetState();

    MusicSystem::MusicState GetCurrentState();

    void SetDefaultMode(MusicSystem::eMusicMode mode);

    bool GameMusicDisabled();

    bool MusicSystemEnabled();

    bool IsInRockStar();

    bool IsMusicPlaying();

    void SetRockStarLevel(float newlevel);

    float GetRockStarLevel();

    float GetNicotineLPF();

protected:
    bool UpdateState();

    bool UpdateMusicState();

    bool UpdateFrontEndState();

    bool UpdateLoadScreenState();

    bool UpdateChallengeState();

    bool UpdateIPodState();

    bool UpdateEnvironmentState();

    bool UpdateChaseState();

    bool LoadWorldData(bool modeSwitch, int subbank);

    bool UnloadWorldData();

    bool LoadGameData(bool modeSwitch, int subbank);

    bool UnloadGameData();

    bool LoadIPodData(bool modeSwitch, int subbank);

    bool UnloadIPodData();

private:
    eMusicVolType GetMusicVolType();

    float CalcVolume();

    void UpdateVolume(MusicSystem::UpdateRequirement updateRequired);

    void UpdatePosition(MusicSystem::UpdateRequirement formal);

    void UpdateDsp(MusicSystem::UpdateRequirement updateRequired);

    void UpdateBeatTimer(int trackhandle);

    void SetupMusicSubMix();

    void CreateMusicSubMix();

    bool CheckConfigVars();

    bool CheckPendingTasks();

    bool IsStateReallyReady();

    void RecordTrigger(MusicSystem::eMusicMode mode, int trigger);

    static void PathLibProgressCB(int projectID, int sectionID, int partID, int nodeID);

    void ProgressCallback(int projectID, int sectionID, int partID, int nodeID);

    void UpdateTrackPosition(Path::IPathTrack *track, MusicSystem::SoundSource source, MusicSystem::SoundSource cameraSource);

    unsigned __int64 CheckEnvironmentZones(MusicSystem::SoundSource &cameraSource);

    bool PrepareStream(bool modeSwitch, const char *filePath, int trackID, int fileID, int subbank);

    int CreateStreamTrack(int trackID);

    int FileLoadComplete(char *fileData, int loadID);

    MusicTask *LoadMapFileTask(const char *fileName, int fileID);

    MusicTask *CacheStreamDataTask(const char *, int);

    MusicTask *SwitchStreamTask(int trackhandle, Path::IPathTrack *&trackImp);

    int SwitchStreamTrack(int newTrackID, bool forceSnrLoad);

    void ResetStream();

    void StopStream();

    void MapStreamChannels(Path::IPathTrack *trackimp, eChannelMapPreset preset);

    void LogToJuice(MusicSystem::eMusicMode assetType, int assetID, int assetCategory, int assetVariant, int assetInstance);

    int Find6ChannelSongPlayIndex(ePart_env6chan songID);

    int Find3ChannelSongPlayIndex(ePart_env3chan songID);

    int FindMonoSongPlayIndex(ePart_garage_band songID);

    int FindQuadSongPlayIndex(ePart_quad songID);

    unsigned int Find6ChannelSongStringID(ePart_env6chan songID, const char *suffixStr);

    unsigned int Find3ChannelSongStringID(ePart_env3chan songID, const char *suffixStr);

    unsigned int FindMonoSongStringID(ePart_garage_band songID, const char *suffixStr);

    unsigned int FindQuadSongStringID(ePart_quad songID, const char *suffixStr);

    IPodSongInfo GetIPodSongInfo(ePart_ipod songID);

    int FindIPodSongInfoIndex(ePart_ipod songID);

    int FindIPodSongPlayIndex(ePart_ipod songID);

    unsigned int FindIPodSongStringID(ePart_ipod songID, const char *suffixStr);

    void SaveReturnState(MusicSystem::MusicState &returnState);

    bool RestoreState(MusicSystem::MusicState &returnState);

    int ChooseStartSong(unsigned __int64 playListKey);

    int ChooseNextSong(unsigned __int64 playListKey);

    int ChooseSong(unsigned __int64 playListKey, bool startingSong);

    void SetPlayList(unsigned __int64 playListKey, int playIndex);

    int GetCurrentSongID();

    unsigned int GetNumSongsInPlayList(Attrib::Gen::aud_playlists playListAttrib);

    int FindSongIndex(unsigned int songID, unsigned __int64 playListKey);

    PlayListHistory *GetPlayHistory(unsigned __int64, bool);

    void StateChanged();

    void SongOver();

    void SyncLoadNamFiles();

    void CreateUserMusicListener();

    void CheckXNotifyListener();

    void UpdateRockstarFromFunMeter();
};

bool DebugOverlayPrint2D(int x, int y, int numFrames, bool forcePrint, const char *format, ...);

void DebugOverlayPrint3D(rw::math::vpu::Vector3 position, int numFrames, const char *format, ...);

int MyPATHDebugPrintFunc(const char *format, ...);

void PathLibEventReleaseCB(void *event, PATHEVENTRESULT result);

void PathLibEventActionCB(const int trackhandle, const int callbackID, const int callbackVal);

extern const char *sPartNames_ipod[69];
extern unsigned int sPartIDs_ipod[69];
extern const char *sPartNames_env6chan[5];
extern unsigned int sPartIDs_env6chan[5];
extern const char *sPartNames_env3chan[37];
extern unsigned int sPartIDs_env3chan[37];
extern const char *sPartNames_garage_band[2];
extern unsigned int sPartIDs_garage_band[2];
extern const char *sPartNames_quad[30];
extern unsigned int sPartIDs_quad[30];

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_MUSIC_MUSICSYSTEM_H
