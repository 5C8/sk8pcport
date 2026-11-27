// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Path interactive music library's public API: the PATH_* functions the game calls and the types
/// they take (track status, event results, sub bank status).
///
/// Recreated (misc28): the PDB module file lists name include/path/path.h in every module that uses Path
/// (the game's audio, audioobjs, state, flow, main, singletons and fe libraries and Path's own bulk
/// build), always together with ipathtrack.h, but the generator never wrote it. Its contents are the
/// declarations those includers need; the PDB of this build has no type source-line records, so the
/// layout of the original file is not known.

#ifndef PATH_PATH_H
#define PATH_PATH_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace Path {

class IPathTrack;

} // namespace Path

/// How an event queued with PATH_event ended, passed to the game's event release callback
/// (PATH_callbacks).
enum PATHEVENTRESULT
{
    PATHEVENT_PENDING = 0,
    PATHEVENT_EXPIRED = 1,
    PATHEVENT_PURGED = 2,
    PATHEVENT_FINISHED = 3,
};

/// Play state of a track (PATH_trackstatus, PATHTRACK::status).
enum PATHTRACKPLAYSTATUS
{
    PATHTRACK_INVALID = 0,
    PATHTRACK_STOPPED = 1,
    PATHTRACK_QUEUEING = 2,
    PATHTRACK_PAUSED = 3,
    PATHTRACK_READYFORNEXT = 4,
    PATHTRACK_PLAYING = 5,
    PATHTRACK_FADING = 6,
    PATHTRACK_MAXVALUE = 7,
};

/// Play position of a track (PATH_status, IPathTrack::GetPathStatus): the playing and current node,
/// bar and beat, the node, bar and beat durations and the time left in each, and how much is buffered.
struct PATHSTATUS
{
    int playingnode;
    int playingbar;
    int playingbeat;
    int currentnode;
    int currentrequest;
    int readyforrequest;
    unsigned int nodeduration;
    unsigned int barduration;
    unsigned int beatduration;
    unsigned int timeleftinnode;
    unsigned int timeleftinbar;
    unsigned int timeleftinbeat;
    int timebuffered;
    int timeremaining;
    int numbars;
    int numbeats;
};

/// Header data of one sub bank of a bank track: its .mus checksum, load priority and memory sizes.
struct PATHSUBBANKINFO
{
    unsigned int muschecksum;
    unsigned int priority;
    unsigned int aramsize;
    unsigned int mramsize;
};

/// One sub bank slot of a bank track (IPathTrack::GetSubBankPtr): its info, number, whether it is
/// loaded or attached from outside, the bank handle and file data, and when it last played.
struct PATHSUBBANKSTATUS
{
    PATHSUBBANKINFO info;
    int subbanknum;
    int ready;
    int external;
    int bankhandle;
    char *filedata;
    int lastplaytime;
};

/// One play request queued on a track implementation (PathTrackRWAudioCore): its duration, handle,
/// time remaining, node and beat.
struct PATHQUEUEINFO
{
    int duration;
    int requesthandle;
    int timeremaining;
    int node;
    int beat;
};

// Set up and services (pathinit.cpp, pathserv.cpp, pathdebug.cpp, pathrand.cpp)

int PATH_addmapfile(char *pmap);

int PATH_addnamfile(char *pmap, char *pnamfile);

int PATH_destroy(int trackhandle);

int PATH_shutdown();

int PATH_inservice();

char *PATH_version();

int PATH_milliseconds();

int PATH_lock(const char *callerIdStr, int timeoutms);

void PATH_unlock();

void PATH_callbacks(void (*progresscb)(int, int, int, int), void (*eventcb)(void *, PATHEVENTRESULT), void (*actioncb)(const int, const int, const int));

void PATH_setdebugchannels(int mode, int channels);

int PATH_getdebugchannels();

int PATH_setnamedvalue(int projects, char *name, int value);

int PATH_getnamedvalue(int projects, char *name, int *value);

int PATH_defaultfxbus(int fxbus);

int PATH_overheadbuffer(int trackhandle, int ms);

int PATH_getmincachesize(int trackhandle);

void PATH_serviceinterval(int projects, int taskinterval, int timerinterval);

void PATH_seedrandom(unsigned int gameSeed);

// Tracks (pathtrack.cpp)

int PATH_createstreamtrack(int trackhandle, char *musfilename, int latency);

int PATH_createbanktrack(int trackhandle, char *musfilename, int maxsubbanks);

Path::IPathTrack *PATH_createstreamimp(int trackhandle, int maxrequests, float buffertime);

Path::IPathTrack *PATH_createbankimp(int trackhandle);

int PATH_attachstreamimp(int trackhandle, Path::IPathTrack *trackimp);

Path::IPathTrack *PATH_detachstreamimp(int trackhandle);

Path::IPathTrack *PATH_gettrackimp(int trackhandle);

int PATH_cachestreamdata(int trackhandle, char *mem, int bytes);

int PATH_numtracks(unsigned int tracks);

int PATH_numprojects();

void PATH_setautoverify(int setauto);

int PATH_verifymusfile(int trackhandle, int subbanknum, char *musfilepath);

int PATH_mainvoice(int trackhandle, int mainvoice);

// Playback control (pathcontrol.cpp, pathevent.cpp)

int PATH_control(int tracks, unsigned int controller);

int PATH_jump(int trackhandle, int node);

int PATH_latency(int trackhandle, int latency);

int PATH_pause(int tracks, unsigned char pause);

int PATH_stop(int tracks);

PATHTRACKPLAYSTATUS PATH_trackstatus(unsigned int trackhandle);

int PATH_status(int trackhandle, PATHSTATUS *psps);

int PATH_event(int tracks, unsigned int eventID);

int PATH_clearallevents(int projects);

int PATH_numevents(int project);

// Sound banks (pathbank.cpp)

int PATH_loadbank(int trackhandle, int subbanknum);

int PATH_loadbanksync(int trackhandle, int subbanknum);

int PATH_unloadbank(int trackhandle, int subbank);

int PATH_subbankstatus(int trackhandle, int subbanknum);

// Levels, panning and fades (pathvol.cpp)

int PATH_gain(int tracks, float gain);

int PATH_setvolume(int tracks, signed char volume);

int PATH_fxsendlevel(int tracks, int fxbus, int fxlevel);

int PATH_drylevel(int tracks, int drylevel);

int PATH_pitchmult(int tracks, int pitchmult);

int PATH_timestretch(int tracks, int timestretch);

int PATH_channelsvolume(int tracks, short channelset, int volume);

int PATH_panangle(int tracks, short channelset, int panangle);

int PATH_pandistance(int tracks, short channelset, int pandistance);

int PATH_pansize(int tracks, short channelset, int pansize);

int PATH_pantwist(int tracks, short channelset, int pantwist);

int PATH_volumefade(int tracks, int fadeto, int fadetime, int fadenum);

int PATH_fade(int tracks, int fadeto, int fadetime, int fadenum);

int PATH_sfxsendfade(int tracks, int fadeto, int fadetime, int fadenum);

int PATH_drylevelfade(int tracks, int fadeto, int fadetime, int fadenum);

int PATH_pitchmultfade(int tracks, int fadeto, int fadetime, int fadenum);

int PATH_timestretchfade(int tracks, int fadeto, int fadetime, int fadenum);

int PATH_channelsvolumefade(int tracks, short channelset, int fadeto, int fadetime, int fadenum);

int PATH_pananglefade(int tracks, short channelset, int fadeto, int fadetime, int fadenum);

int PATH_pandistancefade(int tracks, short channelset, int fadeto, int fadetime, int fadenum);

int PATH_pansizefade(int tracks, short channelset, int fadeto, int fadetime, int fadenum);

int PATH_pantwistfade(int tracks, short channelset, int fadeto, int fadetime, int fadenum);

// Platform implementations (imps/pathrwfilesystem.cpp, imps/pathrwaudiocore.cpp)

void PATH_vectortorwfilesystem(void *threadParameters);

void PATH_vectortorwaudiocore();

void PATH_setcoreallocator(EA::Allocator::ICoreAllocator *allocator, unsigned int flags);

EA::Allocator::ICoreAllocator *PATH_getcoreallocator();

#endif // PATH_PATH_H
