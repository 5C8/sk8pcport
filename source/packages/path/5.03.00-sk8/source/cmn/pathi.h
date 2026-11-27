// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Path internals shared by the library's source files: limits, error codes, debug channels, the global
/// state, the internal functions and the map lookups (node, event, track info, channel set).
///
/// The library was built as one bulk ("unity") translation unit (BB_runtime), so the functions defined
/// at the end of this header are ordinary out-of-line functions, emitted once.

#ifndef SOURCE_CMN_PATHI_H
#define SOURCE_CMN_PATHI_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eabase/eabase.h"   // EA_SYSTEM_LITTLE_ENDIAN (PC host-order branches)
#include "path/ipathtoreal.h"
#include "path/ipathtrack.h"
#include "path/pathtoreal.h"

class PathMutex;

/// Limits of the Path state (names reconstructed; the binary only has the values).
enum
{
    kPathMaxProjects = 4,       ///< loaded map files (Path::pfstates)
    kPathMaxTracks = 24,        ///< tracks of one project (PATHFINDERSTATE::track)
    kPathMaxFades = 16,         ///< fades of one track at a time (PATHTRACK::fades)
    kPathMaxQueuedEvents = 16,  ///< events queued per project (PATHFINDERSTATE::eventqueue)
    kPathMaxLockers = 32        ///< nesting depth of the Path lock (Path::mutexlockers)
};

/// Results of the PATH_ functions besides 0 (success) and the values they pass through from a track
/// implementation (names reconstructed).
enum
{
    kPathErrorNoTrack = -8,             ///< no track matched the track mask or handle
    kPathErrorInvalid = -8,             ///< the same code for an invalid argument or a failed lookup (named values)
    kPathErrorAlreadyInited = -13,      ///< PATHI_init found Path already initialized
    kPathErrorFull = -13,               ///< no free voice or sub bank slot, or a sub bank over the track's memory limit
    kPathErrorNoImplementation = -14,   ///< the track has no implementation yet (PATH_createbankimp not called)
    kPathErrorNoChannelSets = -14,      ///< the track has no channel sets yet
    kPathErrorLocked = -18,             ///< PATHI_lock could not obtain the Path lock
    kPathErrorLoadFailed = -39,         ///< a file load could not be started
    kPathErrorNoFile = -43,             ///< no such .mus file, or it failed verification
    kPathErrorNotAttached = -43,        ///< no stream instance or sub bank attached
    kPathErrorAlreadyAttached = -188,   ///< sub bank or stream instance already attached (or loaded)
    kPathErrorNotReady = -9999          ///< still loading (a sub bank, the stream cache), or busy loading another
};

/// IPathToReal file operation handle while no load runs (PATHTRACK::fileop, the stream cache's mFileOp).
enum
{
    kPathNoFileOp = 0xBEDFACED
};

/// Project bits of a tracks mask, a track handle and PATHFINDERSTATE::idflags (names reconstructed):
/// bit kPathFirstProjectBit << n stands for project n; the bits above select the instances of a map
/// loaded more than once (kPathFirstInstanceBit << instance), the bits below the tracks (1 << track).
enum
{
    kPathFirstProjectBit = 0x01000000,
    kPathProjectBits = 0x0F000000,      ///< all projects
    kPathFirstInstanceBit = 0x10000000,
    kPathInstanceBits = 0xF0000000      ///< all instances
};

/// How a condition action (PATHACTION_CONDITION) is assessed, PATHACTION::assess (names reconstructed
/// from their use): a loop head that runs its body while the condition holds, a branch head (an if or
/// else-if; the binary treats both alike), the else branch, and the end of the block, which takes a
/// loop back to its head.
enum
{
    kPathAssessWhile = 0,
    kPathAssessIf = 1,
    kPathAssessElseIf = 2,
    kPathAssessElse = 3,
    kPathAssessEnd = 4
};

/// The map's sample offsets (PATHFINDSAMPLE::offset) count 128-byte blocks of the stream file.
enum
{
    kPathSampleOffsetShift = 7
};

/// PATHI_lock timeout that never expires (taken as an absolute time no clock reaches; below 10000 a
/// timeout is relative, 0 tries once).
enum
{
    kPathLockWaitForever = 0x7FFFFFFF
};

/// Bits of Path::debugchannels that select the trace messages (names reconstructed from their use).
enum
{
    kPathDebugBank = 0x1,               ///< bank track playback (PathTrackRWAudioCoreBank)
    kPathDebugStream = 0x2,             ///< stream track playback (PathTrackRWAudioCoreStream)
    kPathDebugControl = 0x4,            ///< controller changes (PATH_control)
    kPathDebugVolume = 0x8,             ///< volume fades
    kPathDebugFades = 0x10,             ///< fade traces
    kPathDebugActions = 0x20,           ///< map actions run by events (pathaction.cpp)
    kPathDebugTracks = 0x40,            ///< track creation and destruction (log)
    kPathDebugWarnings = 0x100,         ///< invalid values and failed assertions
    kPathDebugFiles = 0x200,            ///< file loading (PathToRWFileSystem)
    kPathDebugLevels = 0x400,           ///< effects send, dry level, pitch and stretch
    kPathDebugBeats = 0x800,            ///< beat synchronization of queued nodes (PATHI_queuenode)
    kPathDebugChannelVolume = 0x1000,   ///< channel set volume
    kPathDebugPanning = 0x2000,         ///< channel set panning
    kPathDebugLock = 0x4000             ///< Path lock held too long (PATHI_lock)
};

// The library's internal types: map (.pfd) data, actions and events, track and project state
// (moved here from the former global PDB type header and the generator-made pathvol.h).

struct PATHFINDHEADER;
struct PATHFINDNODE;
struct PATHFINDSAMPLE;
struct PATHNAMEDVAR;
struct PATHTRACK;
struct PATHTRACKINFO;

#if defined(EA_SYSTEM_LITTLE_ENDIAN)
// PC (little-endian host): the converter writes every 32-bit word of the map little-endian, and these
// declarations put each field at the same bits of its word as the console's (whose compiler allocates
// bit-fields from the most significant bit; a little-endian one from the least): the fields of each 32-bit
// unit are declared in reverse order, with the unused low bits made explicit.
struct PATHACTBRANCHTO { int pad_ : 7; int immediate : 1; int ofsection : 8; int node : 16; };
struct PATHACTCALC { int by : 16; unsigned int op : 8; unsigned int value : 8; };
struct PATHACTCALLBACK { unsigned int id : 16; int value : 16; };
struct PATHACTCONDITION { int compareValue : 16; int value : 16; };
struct PATHACTDRYFADE { unsigned int ms : 16; unsigned int flip : 1; int id : 7; unsigned int tovol : 8; };
struct PATHACTEVENT { unsigned int pad_ : 8; unsigned int eventid : 24; };
struct PATHACTFADE { unsigned int ms : 16; unsigned int flip : 1; int id : 7; unsigned int tovol : 8; };
struct PATHACTPAUSE { unsigned int pad_ : 15; unsigned int on : 1; unsigned int when : 16; };
struct PATHACTPITCHFADE { unsigned int ms : 14; unsigned int flip : 1; int id : 3; unsigned int tovol : 14; };
struct PATHACTSETVALUE { unsigned int pad_ : 8; unsigned int setwhat : 8; int towhat : 16; };
struct PATHACTSFXFADE { unsigned int ms : 16; unsigned int flip : 1; int id : 7; unsigned int tovol : 8; };
struct PATHACTSTRETCHFADE { unsigned int ms : 14; unsigned int flip : 1; int id : 3; unsigned int tovol : 14; };
struct PATHACTWAITBEAT { unsigned int pad_ : 4; unsigned int offset : 4; unsigned int note : 4; unsigned int every : 4; int millisecs : 16; };
struct PATHACTWAITTIME { int lowest : 16; int millisecs : 16; };
struct PATHLOADBANK { unsigned int pad_ : 16; unsigned int unload : 8; unsigned int subbanknum : 8; };
#else
/// Parameters of the map actions (PATHACTION::act), one bit-field struct per action type: branch to a
/// node, calculate or set a named value, call the game back, test a condition, fade the volume, dry
/// level, effects send, pitch or stretch, send an event, pause, wait for a time or beat, load a bank.
struct PATHACTBRANCHTO
{
    int node : 16;
    int ofsection : 8;
    int immediate : 1;
};

struct PATHACTCALC
{
    unsigned int value : 8;
    unsigned int op : 8;
    int by : 16;
};

struct PATHACTCALLBACK
{
    int value : 16;
    unsigned int id : 16;
};

struct PATHACTCONDITION
{
    int value : 16;
    int compareValue : 16;
};

struct PATHACTDRYFADE
{
    unsigned int tovol : 8;
    int id : 7;
    unsigned int flip : 1;
    unsigned int ms : 16;
};

struct PATHACTEVENT
{
    unsigned int eventid : 24;
};

struct PATHACTFADE
{
    unsigned int tovol : 8;
    int id : 7;
    unsigned int flip : 1;
    unsigned int ms : 16;
};

struct PATHACTPAUSE
{
    unsigned int when : 16;
    unsigned int on : 1;
};

struct PATHACTPITCHFADE
{
    unsigned int tovol : 14;
    int id : 3;
    unsigned int flip : 1;
    unsigned int ms : 14;
};

struct PATHACTSETVALUE
{
    int towhat : 16;
    unsigned int setwhat : 8;
};

struct PATHACTSFXFADE
{
    unsigned int tovol : 8;
    int id : 7;
    unsigned int flip : 1;
    unsigned int ms : 16;
};

struct PATHACTSTRETCHFADE
{
    unsigned int tovol : 14;
    int id : 3;
    unsigned int flip : 1;
    unsigned int ms : 14;
};

struct PATHACTWAITBEAT
{
    int millisecs : 16;
    unsigned int every : 4;
    unsigned int note : 4;
    unsigned int offset : 4;
};

struct PATHACTWAITTIME
{
    int millisecs : 16;
    int lowest : 16;
};

struct PATHLOADBANK
{
    unsigned int subbanknum : 8;
    unsigned int unload : 8;
};
#endif // EA_SYSTEM_LITTLE_ENDIAN

/// The parameters of one action, by its type (PATHACTION::type).
union PATHACT
{
    PATHACTCONDITION only;
    PATHACTWAITTIME waittime;
    PATHACTWAITBEAT waitbeat;
    PATHACTBRANCHTO branch;
    PATHACTFADE fade;
    PATHACTSFXFADE sfxfade;
    PATHACTDRYFADE dryfade;
    PATHACTPITCHFADE pitchfade;
    PATHACTSTRETCHFADE stretchfade;
    PATHACTSETVALUE setval;
    PATHACTEVENT event;
    PATHACTCALLBACK callback;
    PATHACTCALC calc;
    PATHACTPAUSE pause;
    PATHLOADBANK loadbank;
};

/// One action of an event in the map: the track it applies to, its type (PATHACTIONTYPE), how its
/// condition values are read and compared, its nesting and its parameters.
struct PATHACTION
{
    int track;
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
    unsigned int unused : 3;
    unsigned int indent : 3;
    unsigned int comparison : 3;
    unsigned int assess : 3;
    unsigned int rightvaluetype : 2;
    unsigned int leftvaluetype : 2;
    unsigned int done : 1;
    unsigned int type : 7;
    int sectionID : 8;
#else
    int sectionID : 8;
    unsigned int type : 7;
    unsigned int done : 1;
    unsigned int leftvaluetype : 2;
    unsigned int rightvaluetype : 2;
    unsigned int assess : 3;
    unsigned int comparison : 3;
    unsigned int indent : 3;
    unsigned int unused : 3;
#endif
    PATHACT act;
};

/// Action types of PATHACTION::type.
enum PATHACTIONTYPE
{
    PATHACTION_NONE = 0,
    PATHACTION_CONDITION = 1,
    PATHACTION_WAITTIME = 2,
    PATHACTION_WAITBEAT = 3,
    PATHACTION_BRANCHTO = 4,
    PATHACTION_FADE = 5,
    PATHACTION_DRYLEVELFADE = 6,
    PATHACTION_SFXFADE = 7,
    PATHACTION_SETVALUE = 8,
    PATHACTION_EVENT = 9,
    PATHACTION_FILTER_ON = 10,
    PATHACTION_FILTER_OFF = 11,
    PATHACTION_FILTER_CLEAR = 12,
    PATHACTION_CALLBACK = 13,
    PATHACTION_CALC = 14,
    PATHACTION_PAUSE = 15,
    PATHACTION_LOADBANK = 16,
    PATHACTION_PITCHFADE = 17,
    PATHACTION_STRETCHFADE = 18,
    PATHACTION_MAX = 19,
};

/// Beat position of a track (PATHI_beatinfo): time signature, playing beat, the beat, bar and node
/// durations and the time to the next of each.
struct PATHBEATINFO
{
    unsigned int beats : 4;
    unsigned int notes : 4;
    unsigned int playingbeat : 8;
    unsigned int beatduration;
    unsigned int barduration;
    unsigned int nodeduration;
    unsigned int timetonextbeat;
    unsigned int timetonextbar;
    unsigned int timetonextnode;
};

/// Comparisons of a conditional action (PATHACTION::comparison).
enum PATHCOMPARE
{
    PATH_COMPARE_INVALID = 0,
    PATH_COMPARE_EQUALS = 1,
    PATH_COMPARE_NOT_EQUAL = 2,
    PATH_COMPARE_GREATER_THAN = 3,
    PATH_COMPARE_LESS_THAN = 4,
    PATH_COMPARE_GREATER_OR_EQUAL = 5,
    PATH_COMPARE_LESS_OR_EQUAL = 6,
    PATH_COMPARE_MAX = 7,
};

/// One event of the map (and its queued copies): when it was queued and expires, its actions, the
/// voices and priority it plays with and the project it belongs to.
struct PATHEVENT
{
    unsigned int queued;
    unsigned int expiry;
    unsigned int lastact;
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
    unsigned int numactions : 8;
    unsigned int eventID : 24;
    int unused : 11;
    int project : 3;
    unsigned int beingFiltered : 1;
    unsigned int bumplower : 1;
    int priority : 4;
    unsigned int voices : 4;
    unsigned int currentaction : 8;
#else
    unsigned int eventID : 24;
    unsigned int numactions : 8;
    unsigned int currentaction : 8;
    unsigned int voices : 4;
    int priority : 4;
    unsigned int bumplower : 1;
    unsigned int beingFiltered : 1;
    int project : 3;
    int unused : 11;
#endif
};

/// Fade curves.
enum PATHFADETYPE
{
    PATH_FADE_LINEAR = 1,
    PATH_FADE_EQPOWER = 2,
    PATH_FADE_EXPONENTIAL = 3,
    PATH_FADE_COSINE = 4,
};

/// One branch of a node: the controller range that takes it and the node it leads to.
struct PATHFINDBRANCH
{
    signed char controlmin;
    signed char controlmax;
    unsigned short dstnode;
};

/// One loaded project (map file): its master track and service intervals, the map and pointers to its
/// tables, its tracks, the .nam file sections (PATH_addnamfile) and the event queue and heap.
struct PATHFINDERSTATE
{
    int mastertrack;
    unsigned int masterlatency;
    unsigned int mastersection;
    unsigned int taskinterval;
    unsigned int timerinterval;
    unsigned int idflags;
    PATHFINDHEADER *pmap;
    short *pnodeoffsets;
    PATHFINDNODE *pnodes;
    short *peventoffsets;
    PATHEVENT *pevents;
    PATHNAMEDVAR *pnamedvars;
    int *prouters;
    int *ptrackoffsets;
    PATHTRACKINFO *ptrackinfos;
    PATHFINDSAMPLE *psampleoffsets;
    PATHTRACK *track[24];
    char *pnamfile;
    int namevents;
    int namparts;
    int namdefines;
    int nameventoffset;
    int nampartoffset;
    int namdefineoffset;
    int namend;
    PATHEVENT *eventqueue[16];
    char eventheap[4096];
    int eventindex;
};

/// Header of a map (.pfd) file: id, version, project, counts and the offsets of its tables.
struct PATHFINDHEADER
{
    int id;
    unsigned char majorRev;
    unsigned char minorRev;
    unsigned char release;
    unsigned char prerelease;
    unsigned short saveIncrement;
    unsigned short generateID;
    unsigned char projectID;
    unsigned char numtracks;
    unsigned char numsections;
    unsigned char numevents;
    unsigned char numrouters;
    unsigned char numnamedvars;
    unsigned short numnodes;
    unsigned int nodeoffsets;
    unsigned int nodedata;
    unsigned int eventoffsets;
    unsigned int eventdata;
    unsigned int namedvars;
    unsigned int noderouters;
    unsigned int trackoffsets;
    unsigned int trackinfos;
    unsigned int sampleoffsets;
    unsigned int mapfilelen;
    unsigned int v40reserve[3];
};

/// Node data of the map: what a node does on entry (beat synch, event, channel branching), the node
/// itself (track, section, router, branches, time signature, synch), sample locations, the .mus
/// header and the named variables.
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
// (Reversed per 32-bit unit on a little-endian host, see the action parameters above.)
struct PATHNODEBEATS { unsigned int pad_ : 30; unsigned int playbeats : 1; unsigned int forcesynch : 1; };
struct PATHNODECHANNEL { unsigned int pad_ : 4; unsigned int channelset : 4; unsigned int eventID : 24; };
struct PATHNODEEVENT { unsigned int pad_ : 8; unsigned int eventID : 24; };
#else
struct PATHNODEBEATS
{
    unsigned int forcesynch : 1;
    unsigned int playbeats : 1;
};

struct PATHNODECHANNEL
{
    unsigned int eventID : 24;
    unsigned int channelset : 4;
};

struct PATHNODEEVENT
{
    unsigned int eventID : 24;
};
#endif

union PATHNODEEXTRA
{
    PATHNODEBEATS beat;
    PATHNODEEVENT sendevent;
    PATHNODECHANNEL channelbranch;
};

struct PATHFINDNODE
{
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
    int repeat : 5;
    unsigned int sectionID : 6;
    unsigned int trackID : 5;
    int index : 16;
    unsigned int bars : 8;
    unsigned int beats : 4;
    unsigned int controller : 3;
    unsigned int numbranches : 5;
    unsigned int routerID : 12;
    unsigned int unused : 1;
    unsigned int channelbranching : 1;
    unsigned int synch : 2;
    unsigned int notes : 4;
    unsigned int synchoffset : 4;
    unsigned int synchevery : 4;
    unsigned int partID : 16;
    PATHNODEEXTRA extra;
};
#else
    int index : 16;
    unsigned int trackID : 5;
    unsigned int sectionID : 6;
    int repeat : 5;
    unsigned int routerID : 12;
    unsigned int numbranches : 5;
    unsigned int controller : 3;
    unsigned int beats : 4;
    unsigned int bars : 8;
    unsigned int partID : 16;
    unsigned int synchevery : 4;
    unsigned int synchoffset : 4;
    unsigned int notes : 4;
    unsigned int synch : 2;
    unsigned int channelbranching : 1;
    unsigned int unused : 1;
    PATHNODEEXTRA extra;
};
#endif

struct PATHFINDSAMPLE
{
    unsigned int offset;
    unsigned int duration;
};

struct PATHMUSHEADER
{
    int checksum;
    int numsamples;
    char reserved[32];
};

struct PATHNAMEDVAR
{
    char name[16];
    int value;
};

/// Operators of a calculating action (PATHACTCALC::op).
enum PATHOPERATOR
{
    PATH_OPERATOR_INVALID = 0,
    PATH_OPERATOR_ADD = 1,
    PATH_OPERATOR_SUB = 2,
    PATH_OPERATOR_MULT = 3,
    PATH_OPERATOR_DIV = 4,
    PATH_OPERATOR_MOD = 5,
    PATH_OPERATOR_MAX = 6,
};

/// Special values an action can read or set (track and timing state).
enum PATHSPECIALVALUETYPE
{
    PATH_SPECIALVALUE_BAD = 0,
    PATH_CONTROLLER = 1,
    PATH_CURRENTNODE = 2,
    PATH_CURRENTPART = 3,
    PATH_CURRENTSECTION = 4,
    PATH_EVENTEXPIRY = 5,
    PATH_EVENTPRIORITY = 6,
    PATH_FXBUS = 7,
    PATH_FXDRYLEVEL = 8,
    PATH_FXSENDLEVEL = 9,
    PATH_MAINVOICE = 10,
    PATH_NEXTNODE = 11,
    PATH_NOBRANCHING = 12,
    PATH_NODEDURATION = 13,
    PATH_PAUSE = 14,
    PATH_PITCHMULT = 15,
    PATH_PLAYINGNODE = 16,
    PATH_PLAYSTATUS = 17,
    PATH_RANDOMSHORT = 18,
    PATH_TIMENOW = 19,
    PATH_TIMETONEXTBEAT = 20,
    PATH_TIMETONEXTBAR = 21,
    PATH_TIMETONEXTNODE = 22,
    PATH_VOLUME = 23,
    PATH_TIMESTRETCH = 24,
    PATH_BARDURATION = 25,
    PATH_BEATDURATION = 26,
    PATH_CURRENTCHANNELSET = 27,
    PATH_PLAYINGCHANNELSET = 28,
    PATH_SPECIALVALUE_MAX = 29,
};

/// The property of a track that a fade changes: volume, effects send level, dry level, pitch or stretch
/// multiplier, channel volume, or the pan angle, distance, size or twist.
enum PATHFADEWHAT
{
    PATH_FADE_INVALID = 0,
    PATH_FADE_VOLUME = 1,
    PATH_FADE_SFXSENDLEVEL = 2,
    PATH_FADE_DRYLEVEL = 3,
    PATH_FADE_PITCHMULT = 4,
    PATH_FADE_STRETCHMULT = 5,
    PATH_FADE_CHANNELVOL = 6,
    PATH_FADE_PANANGLE = 7,
    PATH_FADE_PANDISTANCE = 8,
    PATH_FADE_PANSIZE = 9,
    PATH_FADE_PANTWIST = 10,
    PATH_FADE_MAXTYPES = 11,
};

/// One fade of a track property (PATH_volumefade, PATH_pitchmultfade, ... through PATHI_rampfunc): what is faded,
/// on which channel set (-1 for the whole track), from where to where, when it started and how long it lasts.
/// Reset marks the slot unused (fadewhat PATH_FADE_INVALID, bus, from, to and number -1, start 0).
struct PATHFADESTATS
{
    PATHFADEWHAT fadewhat;
    short fadebus;
    short fadefrom;
    short fadeto;
    short fadenum;
    unsigned int fadestart;
    unsigned int fadetime;

    void Reset();
};

/// State of one track: its node and branching, levels, fades, timing, file and sub banks, stream
/// cache, play status and the track implementation (Path::IPathTrack) that plays it.
struct PATHTRACK
{
    unsigned int trackID : 8;
    int volume : 8;
    unsigned int latency : 16;
    unsigned int sfxlevel : 16;
    unsigned int drylevel : 16;
    int node : 16;
    int repeatnode : 16;
    unsigned int control : 7;
    unsigned int nobranch : 1;
    int nodebeat : 5;
    unsigned int sfxbus : 3;
    int repeat : 5;
    unsigned int paused : 1;
    unsigned int ramtrack : 1;
    unsigned int mainvoice : 1;
    unsigned int unused : 8;
    float gain;
    PATHFADESTATS fades[16];
    PATHFINDNODE *entryinfo;
    unsigned int beattime;
    unsigned int bartime;
    unsigned int nextbeattime;
    unsigned int pauseat;
    unsigned int resumeat;
    int newestrequesthandle;
    char musicfilename[128];
    char trackname[32];
    int loadingsubbank;
    int fileop;
    int loadingfile;
    int freeable;
    Path::IPathTrack *trackimp;
    unsigned short maxsubbanks;
    unsigned int subbankaramuse;
    unsigned int subbankmramuse;
    char *streamcache;
    int streamcachesize;
    int ownstreamcache;
    PATHTRACKPLAYSTATUS status;
};

/// Per-track map data: first sample, sub banks, purge mode, .mus checksum and memory limits.
struct PATHTRACKINFO
{
    unsigned int startingsample;
    unsigned short numsubbanks;
    unsigned short purgemode;
    unsigned int muschecksum;
    unsigned int maxaram;
    unsigned int maxmram;
};

/// How an action value is read (PATHACTION::leftvaluetype, rightvaluetype).
enum PATHVALUETYPE
{
    PATH_VALUE_BADTYPE = 0,
    PATH_VALUE_SPECIAL = 1,
    PATH_VALUE_VARIABLE = 2,
    PATH_VALUE_INTEGER = 3,
    PATH_VALUE_MAXTYPES = 4,
};

namespace Path {

extern PATHFINDERSTATE *pfstates[kPathMaxProjects];    ///< the loaded projects (map files)
extern PATHFINDERSTATE *pfstate;                       ///< the project the current call works on
extern unsigned int milliseconds;                      ///< Path time of the current service pass
extern float mastergain;                               ///< gain set for all tracks (PATH_gain with tracks -1)
extern int debugchannels;                              ///< kPathDebug* bits of the enabled trace messages
extern int mutexlocktime;                              ///< time the Path lock was first taken
extern const char *mutexlockers[kPathMaxLockers];      ///< caller of each nesting level of the Path lock
extern unsigned char inited;                           ///< PATHI_init has run (cleared by PATH_shutdown)
extern unsigned char paused;                           ///< all tracks paused
extern int defaultfxbus;                               ///< effects bus of new tracks (PATH_defaultfxbus)
extern int autoverify;                                 ///< check sub bank .mus files before loading (PATH_setautoverify)
extern void *(*memalloc)(int);                         ///< Path's allocator (PATHI_memalloc)
extern void (*memfree)(void *);                        ///< Path's deallocator (PATHI_memfree)
extern int timercalls;                                 ///< service timer statistics (cleared by PATHI_init)
extern int timertimespent;
extern int taskcalls;                                  ///< service task statistics (cleared by PATHI_init)
extern int tasktimespent;
extern void (*songprogress)(int, int, int, int);       ///< game callbacks (PATH_callbacks)
extern char bankservice;                               ///< service pass kind shown in queue traces (pathserv.cpp)
extern void (*eventrelease)(void *, PATHEVENTRESULT);
extern void (*eventaction)(const int, const int, const int);

} // namespace Path

extern PathMutex *pathmutex;    ///< the Path lock (PATHI_lock, PATHI_unlock)
extern char pathlibauthor[64];  ///< the library's author and version stamp (author.cpp)

// pathaction.cpp
void PATHI_addaction(PATHEVENT *event, PATHACTION *action);
int PATHI_serviceaction(PATHEVENT *event, PATHACTION *action);
void PATHI_conditiondone(PATHACTION *action, int skiptonextelse, PATHACTION *endaction);
int PATHI_restoretolastwhile(PATHACTION *action, PATHEVENT *event);
PATHTRACKPLAYSTATUS PATHI_trackstatus(PATHTRACK *track);
int PATHI_getvalue(int val, int inValType, PATHTRACK *track, PATHEVENT *event);
void PATHI_setvalue(int setwhat, int inValType, int towhat, PATHTRACK *track, PATHEVENT *event);

// pathbank.cpp
int PATHI_loadbank(PATHTRACK *track, int subbanknum);
int PATHI_subbankready(PATHTRACK *track, int subbanknum);
int PATHI_loadbankdata(PATHTRACK *track, int subbanknum, int subbanksize);
int PATHI_unloadbank(PATHTRACK *track, int subbanknum);
int PATHI_unloadmostneglectedsubbank(PATHTRACK *track);

// pathcontrol.cpp
int PATHI_status(PATHTRACK *track, PATHSTATUS *psps);
int PATHI_stop(PATHTRACK *track);

// pathdebug.cpp
void PATHI_SetDebuggingChannels(int mode, int channels);
int PATHI_GetDebuggingChannels();
void PATHI_printf(char *fmt, ...);
void PATHI_abortmessage(char *fmt, ...);
void PATHI_logf(char *fmt, ...);
char *PATHI_readnamsection(char *p, char *typestr, int *count);
char *PATHI_nexttextline(char *p);
int PATHI_findnamstring(char *outstr, int kind, int value);

// pathevent.cpp
int PATHI_addevent(unsigned int projectflags, PATHEVENT *event);
PATHEVENT *PATHI_copyevent(PATHEVENT *event);
void PATHI_releaseevent(int e, PATHEVENTRESULT result);
void PATHI_removeevent(PATHEVENT *event);
void PATHI_moveevent(PATHEVENT *event, PATHEVENT *newlocation);
int PATHI_serviceevent(int eventindex);
int PATHI_serviceeventqueue();
int PATHI_eventtakespriority(int e);

// pathinit.cpp
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
#endif
int PATHI_lock(const char *callerIdStr, int timeoutms);
void PATHI_unlock();
int PATHI_init();
void *PATHI_memalloc(int size);
void PATHI_memfree(void *pmem);
int PATHI_bytesperms(int trackID);

// pathnode.cpp
unsigned int PATHI_sampleoffset(int node);
int PATHI_beatinfo(PATHTRACK *track, PATHBEATINFO *beatinfo);
int PATHI_calcwaitbeat(int every, int note, int offset, PATHBEATINFO *beatinfo);
int PATHI_choosesynchtime(int overnode, const PATHFINDNODE &nextnode, const PATHBEATINFO &beatinfo, unsigned int &waitms);
int PATHI_timetonextbeat(PATHTRACK *track, unsigned int *outbeatlen);
int PATHI_timeremaining(PATHTRACK *track);
int PATHI_pickclosestbranch(int numBranches, int control, PATHFINDBRANCH *branch);
int PATHI_nextnode(int node, int control, int forreal);
int PATHI_enternode(int origin, int node, int control, int forreal);
int PATHI_routenode(int node, int dstnode);
void PATHI_seeknextnode(PATHTRACK *track);
void PATHI_channelbranch(PATHTRACK *track);
int PATHI_queuenode(PATHTRACK *track);

/// The track limit as Path's assertions name it (nodeinfo->trackID < PATH_MAX_TRACKS).
#define PATH_MAX_TRACKS kPathMaxTracks

// pathrand.cpp
unsigned int PATHI_random();

// pathserv.cpp
int PATHI_switchproject(int p, int idflags);
void PATHI_servicetask();
void PATHI_servicetimer();
int PATHI_switchvoice(int trackhandle);
void PATHI_sortprojects();

// pathtrack.cpp
PATHTRACK *PATHI_gettrackptr(unsigned int trackhandle);
void PATHI_getmastertrack();
void PATHI_statusall(int clear);
int PATHI_createtrack(int trackhandle, char *musfilename);
int PATHI_inittrack(int trackhandle, char *musfilename);
int PATHI_playingtrackhandle(int projectID, int trackID);
void PATHI_mainvoice(PATHTRACK *track, int mainvoice);
int PATHI_verifymusfile(PATHTRACK *track, int subbanknum, char *filename);

// pathvol.cpp
int PATHI_rampfunc(int tracks, short fadebus, int fadeto, int fadetime, int fadenum, PATHFADEWHAT fadewhat);
int PATHI_channelsposition(int tracks, short channelset, int angle, int distance, int pansize, int pantwist);
void PATHI_volume(PATHTRACK *track, signed char volume);
int PATHI_calcfade(PATHFADESTATS &fadestats);
void PATHI_startfade(PATHTRACK *track, PATHFADEWHAT fadewhat, short fadebus, int fadeto, int fadetime, int fadenum);
void PATHI_updatefade(PATHTRACK *track, int fadeindex);
PATHFADESTATS *PATHI_getfadestats(PATHTRACK *track, PATHFADEWHAT fadewhat, short fadebus);

/// Records the caller's source position for the real-time interface (IPathToReal) and reports a fatal
/// error through PATHI_abortmessage.
#define PATHI_ABORT(...)                                        \
    {                                                           \
        Path::IPathToReal::assertfilename = __FILE__;           \
        Path::IPathToReal::assertfileline = __LINE__;           \
        PATHI_abortmessage(__VA_ARGS__);                        \
    }

/// Path's assertion: when expr is false and warnings are enabled (kPathDebugWarnings), records the
/// source position like PATHI_ABORT and prints "Assertion failed: <expr>". Execution goes on.
#define PATHI_ASSERT(expr)                                                      \
    {                                                                           \
        if (!(expr) && (Path::debugchannels & kPathDebugWarnings))              \
        {                                                                       \
            Path::IPathToReal::assertfilename = __FILE__;                       \
            Path::IPathToReal::assertfileline = __LINE__;                       \
            PATHI_printf("Assertion failed: " #expr "\n");                      \
        }                                                                       \
    }

/// Where one node's sample data lies in the bank (.snr/.sns) files: the node checksum, its index and
/// sub-index, and the offsets and sizes of its header and stream data.
struct PATHNODEOFFSETS
{
    unsigned int nodechecksum;
    unsigned short index;
    unsigned short subindex;
    unsigned int snroffset;
    unsigned int snsoffset;
    unsigned int snrbytes;
    unsigned int snsbytes;
    void *gstream;

    PATHNODEOFFSETS(int, unsigned int, unsigned int, unsigned int, unsigned int);

    // 0x8374D640
    PATHNODEOFFSETS()
    : nodechecksum(0),
          index(0),
          subindex(0),
          snroffset(0),
          snsoffset(0),
          snrbytes(0),
          snsbytes(0),
          gstream(NULL)
    {
    }
};

// The map's offset tables (PATHFINDERSTATE pnodeoffsets, peventoffsets, ptrackoffsets) count 32-bit
// words from the start of the map, the PATHFINDHEADER.

/**
  \brief Returns a node of the current project's map; aborts on a bad index.
  \param nodeIndex  Index of the node, 0 to the map's numnodes.
  \return           The node, or NULL after the abort message.
*/
// 0x83751460
#line 889
PATHFINDNODE *PATHI_getnode(int nodeIndex)
{
    if (nodeIndex >= 0 && nodeIndex <= Path::pfstate->pmap->numnodes)
        return (PATHFINDNODE *)((int *)Path::pfstate->pmap + (unsigned short)Path::pfstate->pnodeoffsets[nodeIndex]);
    PATHI_ABORT("Bad node index %d\n", nodeIndex);
    return NULL;
}

/**
  \brief Finds an event of the current project's map, searching from the last event down.
  \param eventID      Event ID to look for.
  \param eventIDMask  Bits of the event ID to compare.
  \return             The event, or NULL if none matches.
*/
// 0x8374D668
PATHEVENT *PATHI_getevent(unsigned int eventID, unsigned int eventIDMask)
{
    PATHFINDHEADER *pmap = Path::pfstate->pmap;

    for (int eventIndex = pmap->numevents - 1; eventIndex >= 0; --eventIndex)
    {
        PATHEVENT *event = (PATHEVENT *)((int *)pmap + (unsigned short)Path::pfstate->peventoffsets[eventIndex]);
        if ((event->eventID & eventIDMask) == (eventID & eventIDMask))
            return event;
    }

    return NULL;
}

/**
  \brief Returns the track info of one track of the current project's map.
  \param trackID  Track of the map.
  \return         The track info, or NULL for a bad track ID.
*/
// 0x8374D6D0
PATHTRACKINFO *PATHI_gettrackinfo(int trackID)
{
    PATHTRACKINFO *trackinfo = NULL;

    if (trackID >= 0 && trackID < Path::pfstate->pmap->numtracks)
        trackinfo = (PATHTRACKINFO *)((int *)Path::pfstate->pmap + Path::pfstate->ptrackoffsets[trackID]);
    return trackinfo;
}

/**
  \brief Returns the channel set a channel-branching node switches to.
  \param nodeIndex  Index of the node.
  \return           The node's channel set, or -1 for a bad index or a node that does not branch by channel.
*/
// 0x837514F0
int PATHI_getchannelset(int nodeIndex)
{
    if (nodeIndex >= 0 && nodeIndex <= Path::pfstate->pmap->numnodes)
    {
        PATHFINDNODE *node = PATHI_getnode(nodeIndex);
        if (node != NULL && node->channelbranching)
            return node->extra.channelbranch.channelset;
    }

    return -1;
}

/**
  \brief Tells whether a track can take a new play request: no sub-bank is loading and its implementation says so.
  \param track  The track.
  \return       Nonzero if the track is ready.
*/
// 0x8374D710
int PATHI_readyfornewrequest(PATHTRACK *track)
{
    if (track->loadingsubbank < 0 && track->trackimp != NULL)
        return track->trackimp->ReadyForNewRequest();
    return 0;
}

#endif // SOURCE_CMN_PATHI_H
