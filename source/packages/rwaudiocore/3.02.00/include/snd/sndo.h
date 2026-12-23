// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Snd9 public interface: the Snd9 system on top of rwaudiocore, its AEMS module banks and the sample player
/// interfaces a game implements to play AEMS samples.

#ifndef SND_SNDO_H
#define SND_SNDO_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

class PlugIn;

} // namespace core
} // namespace audio
} // namespace rw

namespace Snd9 {

/// Snd9 status codes: RESULT_OK (0) or a negative error.
enum Result
{
    RESULT_ERR_INVDATAFORMAT = -11,
    RESULT_ERR_INVPARAM = -10,
    RESULT_ERR_DRIVER = -9,
    RESULT_ERR_UNSUPPORTEDOPT = -8,
    RESULT_ERR_ALREADYINUSE = -7,
    RESULT_ERR_GENERAL = -6,
    RESULT_ERR_INVOPT = -5,
    RESULT_ERR_NOTINIT = -4,
    RESULT_ERR_INVPLAYERTYPE = -3,
    RESULT_ERR_MEMERROR = -2,
    RESULT_ERR_FILEERROR = -1,
    RESULT_OK = 0,
};

class IAemsSamplePlayerFactory;

/// Static interface of AEMS, Snd9's module player: the factory that makes its sample players, module bank
/// removal, and the rwaudiocore submixes (FX bus and dry) its voices feed. Not instantiable.
class Aems
{
public:
    static void SetSamplePlayerFactory(IAemsSamplePlayerFactory *);

    static Result BeginRemoveModuleBank(int);

    static bool IsModuleBankRemoved(int);

#if defined(SK8_PC)
    static bool IsMemoryFreeOfModuleBanks(const void *, int);
#endif

    static void SetFxBusSubMix(rw::audio::core::PlugIn *);

    static rw::audio::core::PlugIn *GetFxBusSubMix();

    static void SetDrySubMix(rw::audio::core::PlugIn *);

    static rw::audio::core::PlugIn *GetDrySubMix();

private:
    Aems();

    Aems(const Aems &);

    ~Aems();

    Aems &operator=(const Aems &);
};

/// Read access to the inputs of an AEMS player (count, type, value, connection), handed to
/// IAemsSamplePlayerFactory::CreateInstance.
class AemsPlayerInputAccessor
{
    unsigned int mNumInputs;
    void *mInputStates;

public:
    unsigned int GetNumInputs() const
    {
        return mNumInputs;
    }

    int GetType(unsigned int) const;

    int GetValue(unsigned int) const;

    bool IsConnected(unsigned int) const;

    int GetValueByType(unsigned int) const;

private:
    // 0x83127DE8
    AemsPlayerInputAccessor(unsigned int numInputs, void *inputStates)
        : mNumInputs(numInputs), mInputStates(inputStates)
    {
    }

    // AEMS makes accessors (saems.cpp); the private constructor is only for it.
    friend AemsPlayerInputAccessor MakeAemsPlayerInputAccessor(unsigned int numInputs, void *inputStates);
};

/// Speaker channels of the 5.1 output.
enum Channel
{
    CHANNEL_ALL = -1,
    CHANNEL_CENTER = 0,
    CHANNEL_LEFT = 1,
    CHANNEL_RIGHT = 2,
    CHANNEL_LEFTSURROUND = 3,
    CHANNEL_RIGHTSURROUND = 4,
    CHANNEL_LFE = 5,
    CHANNEL_MAX = 6,
};

/// Interface of a sample player that AEMS drives: it sets the player's inputs (pitch, time, volume,
/// azimuth/elevation, filters, sends, user inputs), pauses it and reads its outputs. The game implements it
/// (Sk8::Audio::SkateSamplePlayer); InputSelector/OutputSelector and the unnamed enum number the inputs and
/// outputs.
class IAemsSamplePlayer
{
    typedef int LegacyAzimuthData[6][6];
public:
    enum InputSelector
    {
        PLAYER_INPUT_PITCHMULT = 0,
        PLAYER_INPUT_TIMEMULT = 1,
        PLAYER_INPUT_VOL = 2,
        PLAYER_INPUT_AZIMUTH = 3,
        PLAYER_INPUT_ELEVATION = 4,
        PLAYER_INPUT_FXWET0 = 5,
        PLAYER_INPUT_LOWPASS = 6,
        PLAYER_INPUT_HIGHPASS = 7,
        PLAYER_INPUT_DRYLEVEL = 8,
        PLAYER_INPUT_USER_FIRST = 9,
        PLAYER_INPUT_USER_LAST = 136,
    };

    typedef IAemsSamplePlayer::InputSelector Input;
    enum
    {
        PLAYER_INPUT_MAX = 9,
        PLAYER_INPUT_EXTENDED_MAX = 137,
    };

    enum OutputSelector
    {
        PLAYER_OUTPUT_CONTROL = 0,
        PLAYER_OUTPUT_REMAININGTIME = 1,
        PLAYER_OUTPUT_CURRENTTIME = 2,
        PLAYER_OUTPUT_USER_FIRST = 3,
        PLAYER_OUTPUT_USER_LAST = 10,
    };

    typedef IAemsSamplePlayer::OutputSelector Output;

    virtual void Release() = 0;

    virtual void Pause() = 0;

    virtual void Unpause() = 0;

    virtual void SetInput(IAemsSamplePlayer::InputSelector, int) = 0;

    virtual void SetAzimuth(int, const int (*)[6][6]) = 0;

    virtual void GetOutputs(int, int *) = 0;

protected:
    IAemsSamplePlayer()
    {
    }

    virtual ~IAemsSamplePlayer()
    {
    }
};

/// Factory that creates the IAemsSamplePlayer for each AEMS sample; installed with
/// Aems::SetSamplePlayerFactory.
class IAemsSamplePlayerFactory
{
public:
    virtual IAemsSamplePlayer *CreateInstance(void *, int, const int *, const char *, int, const AemsPlayerInputAccessor *) = 0;

    virtual void Release() = 0;

protected:
    IAemsSamplePlayerFactory()
    {
    }

    virtual ~IAemsSamplePlayerFactory()
    {
    }
};

/// Static interface of the Snd9 system: initialisation on an rwaudiocore output plug-in, and the global
/// limits and settings (banks, streams, voices, voice stealing, random seed, resample quality, SSE). Not
/// instantiable.
class System
{
public:
    static Result Init(rw::audio::core::PlugIn *);

    static Result Restore();

    static bool IsInited();

    static Result SetMaxBanks(int);

    static Result GetMaxBanks(int *);

    static Result SetMaxStreams(int);

    static Result SetStealEqualPriorityVoices(bool);

    static Result SetRandomSeed(unsigned int);

    static Result CapVoices(int *);

    static Result SetVoices(int);

    static Result GetVoices(int *);

    static Result SetResampleQuality(float);

    static Result GetResampleQuality(float *);

    static Result SetSse(bool);

    static bool IsLocked();

private:
    System();

    System(const System &);

    ~System();

    System &operator=(const System &);
};

/// Static interface of the Snd9 profiling hooks (SNDSYSVEC). Not instantiable (Skate 2 PDB: an empty class).
class Profile
{
public:
    static Result SetFunctionProfiler(void (*)(const char *), void (*)(const char *));
};

/// An effect bus of the Snd9 mixer (sndfxbus.cpp): a reverb instance (SetCustom) on bus busId, its output level
/// and the number of buses. An opaque handle: CreateInstance allocates the library's GlobalFxProcessorData and
/// returns it as a GlobalFxProcessor. Method list of the Skate 2 PDB (size 1).
class GlobalFxProcessor
{
public:
    static Result GetMaxBuses(int *);

    static Result SetMaxBuses(int);

    static Result CreateInstance(int, GlobalFxProcessor **);

    Result Release();

    Result SetCustom(void *);

    Result Reset();

    Result SetOutputLevel(float);

private:
    GlobalFxProcessor();

    GlobalFxProcessor(const GlobalFxProcessor &);

    ~GlobalFxProcessor();

    GlobalFxProcessor &operator=(const GlobalFxProcessor &);
};

/// Play state of a GenericPlayer (enumerators of the Skate 2 PDB; values checked in sgp.cpp).
enum Status
{
    STATUS_PLAYING = 0,
    STATUS_PAUSED = 1,
    STATUS_STOPPED = 2,
    STATUS_OVER = 3,
};

/// File format a GenericPlayer identified (Skate 2 PDB).
enum FileFormat
{
    FILEFORMAT_MP3 = 0,
    FILEFORMAT_AIFF = 1,
    FILEFORMAT_WAVE = 2,
    FILEFORMAT_WMA = 3,
};

/// Player of whole sound files (MP3, AIFF, WAVE) from memory or streamed from disc (sgp.cpp). An opaque handle:
/// CreateInstance allocates the library's GenericPlayerPrivate and returns it as a GenericPlayer. Each format is
/// enabled with its Enable function. Method list of the Skate 2 PDB (size 1).
class GenericPlayer
{
public:
    static Result CreateInstance(GenericPlayer **);

    Result Release();

    static Result EnableMP3();

    static Result EnableAiff();

    static Result EnableWave();

    Result SetStreamBuffer(void *, int, int);

    Result PlayFile(const char *);

    Result PlayFile(const char *, int, int);

    Result PlayMem(void *, int);

    Result Pause();

    Result Resume();

    Result Stop();

    Result SetVolume(float);

    Result SetAutoVolume(float, float);

    Result SetPitch(float);

    Result SetDry(float);

    Result SetWet(int, float);

    Result SetLowPass(float);

    Result SetHighPass(float);

    Result GetVolume(float *);

    Result GetPlayStatus(Status *);

    Result GetCurPosInTime(float *);

    Result GetLengthInTime(float *);

    Result GetFileFormat(FileFormat *);

private:
    GenericPlayer(const GenericPlayer &);

    GenericPlayer();

    ~GenericPlayer();

    GenericPlayer &operator=(const GenericPlayer &);
};

} // namespace Snd9

// The Snd9 C-style API (global functions with C++ linkage, as their mangled names show). Only the part code
// outside the library calls is declared so far; parameters whose meaning is not established are unnamed.

/// Play options of a sound or stream; SNDplaysetdef fills the defaults (vol, velocity and drylevel 127,
/// keynum 60, pitchmult and timemult 0x1000 = unity, lowpasscutoff 0xFFFF = open, the rest 0). Layout of the
/// Skate 2 PDB (16 bytes), matching what SNDplaysetdef 0x8312D178 stores.
struct SNDPLAYOPTS
{
    signed char vol;
    signed char keynum;
    signed char velocity;
    signed char drylevel;
    signed char fxlevel0;
    char pad;
    unsigned short azimuth;
    unsigned short pitchmult;
    unsigned short timemult;
    unsigned short lowpasscutoff;
    unsigned short highpasscutoff;
};

/// Capabilities of the sound system (SNDSYSOPTS::cap). Layout of the Skate 2 PDB; 3.02.00 accesses agree.
struct SNDSYSCAP
{
    unsigned char voicesmaincpumax;
};

/// Settings of the sound system (SNDSYSOPTS::set, SNDGLOBALSTATE::prevset): random seed, bank, voice and stream
/// limits, voice stealing, SSE, resample quality and the output channels. Layout of the Skate 2 PDB; every
/// offset 3.02.00 reads through sndgs agrees.
struct SNDSYSSET
{
    unsigned int randomseed;
    unsigned short maxbanks;
    unsigned char voicesmaincpu;
    unsigned char stealequalpriorityvoices;
    unsigned char usesse;
    unsigned char resamplequality;
    unsigned char maxstreams;
    unsigned char outputchannels;
    unsigned char outputlfe;
};

/// Profiling hooks of the sound system (SNDSYSOPTS::vec).
struct SNDSYSVEC
{
    void (*profileenter)(const char *);
    void (*profileleave)(const char *);
};

/// Options of the sound system (SNDSYS_getopts / SNDSYS_setopts): capabilities, settings and hooks.
struct SNDSYSOPTS
{
    SNDSYSCAP cap;
    SNDSYSSET set;
    SNDSYSVEC vec;
};

/// State of one request queued on a sound stream (SNDSTRM_requeststatus).
struct SNDREQUESTSTATUS
{
    int state;
    int currenttime;
    int timetoend;
    int timebuffered;
};

/// State of a sound stream (SNDSTRM_status).
struct SNDSTREAMSTATUS
{
    int outstandingrequests;
    int currentrequest;
    int timebuffered;
};

namespace rw {
namespace core {
namespace filesys {

class Stream;

} // namespace filesys
} // namespace core
} // namespace rw

int SNDplaysetdef(SNDPLAYOPTS *pOpts);

/// Format of sample data: sample rate, channel count and sample representation (codec). Layout of the Skate 2
/// PDB (4 bytes); the 3.02.00 stream code reads it at the same offsets (SNDSTREAMCHANNEL::cursf/newsf).
struct SNDSAMPLEFORMAT
{
    unsigned short samplerate;
    unsigned char channels;
    unsigned char samplerep;
};

/// Attributes of a sample: detune, priority, volume, pan, effect level, the platform version, the channels'
/// azimuths and per-channel/user data blocks; SND_attrsetdef fills the defaults. Layout of the Skate 2 PDB
/// (100 bytes), matching what SND_attrsetdef 0x8312A5F8 stores.
struct SNDSAMPLEATTR
{
    short detune;
    signed char priority;
    signed char vol;
    signed char pan;
    signed char fxlevel0;
    unsigned char platformver;
    char pad;
    unsigned short azimuth[6];
    void *ptsdata[6];
    int tsdatasize[6];
    void *puserdata[4];
    int userdatasize[4];
};

int SND_attrsetdef(SNDSAMPLEATTR *pssa);

/**
  \brief Adds an AEMS module bank (saemsamb.cpp); parameter names from the Skate 2 PDB (rwaudiocore 4.04.00).
  \param pBank                The module bank image.
  \param streamFileName       Stream file of the bank's streamed samples, or NULL.
  \param streamFileNameOffset Offset of the bank's data in that stream file.
  \param mallocCb             Allocation callback (pBank, bytes needed, the bank's total size) for the resident copy;
                              returning pBank keeps the bank in place.
  \return                     The module bank handle, negative on error.
*/
int SNDAEMS_addmodulebank(void *pBank, char *streamFileName, int streamFileNameOffset, void *(*mallocCb)(void *, int, int));

int SNDSTRM_overheadtap(int, int);

int SNDSTRM_createtap(rw::core::filesys::Stream *pStream, SNDPLAYOPTS *pOpts, int, int, void *pOverhead,
                      int overheadSize);

int SNDSTRM_destroy(int strmHandle);

// More of the stream API (sst*.cpp in source\9\cmn); parameter names are reconstructions.
int SNDSTRM_create(SNDPLAYOPTS *pOpts, int maxrequests, int maxpackets, void *pOverhead, int overheadSize,
                   int readsize);
int SNDSTRM_overhead(int maxrequests, int maxpackets);
int SNDSTRM_purge(int strmHandle);
int SNDSTRM_queuefile(int strmHandle, int hold, char *pName, int offset);
int SNDSTRM_queuemem(int strmHandle, int hold, void *pData, int size, int offset);
int SNDSTRM_setgreedylevel(int strmHandle, int greedyLevel);
int SNDSTRM_setgreedystate(int strmHandle, int greedy);
int SNDSTRM_setpriority(int strmHandle, int priority, int level);
int SNDSTRM_getprogvol(int strmHandle);
int SNDSTRM_fxlevel(int strmHandle, int bus, int level);
int SNDSTRM_highpass(int strmHandle, int value);
int SNDSTRM_lowpass(int strmHandle, int value);
int SNDSTRM_drylevel(int strmHandle, int value);
int SNDSTRM_timemult(int strmHandle, int timemult);
struct SNDFILTERDEF;
int SNDSTRM_filteradd(int strmHandle, SNDFILTERDEF *pFilterDef);
int SNDSTRM_filterremove(int strmHandle, int filterId);

int SNDSTRM_queuerequestid(int strmHandle, int, int requestId);

int SNDSTRM_status(int strmHandle, SNDSTREAMSTATUS *pStatus);

int SNDSTRM_requeststatus(int requestHandle, SNDREQUESTSTATUS *pStatus);

int SNDSTRM_setvol(int strmHandle, Snd9::Channel channel, float volume);

/// Sets a stream's azimuth in degrees, for one source channel or all (sst3dpos.cpp).
int SNDSTRM_setazimuth(int strmHandle, Snd9::Channel channel, float azimuth);

/// Fades a stream's volume (0 to 127) over ticks of the 100 Hz timer (sstautov.cpp).
int SNDSTRM_autovol(int strmHandle, int ticks, int vol);

/// Enter and leave the sound system's critical section (sserver.cpp); the game's movie audio renderer uses them.
void SNDSYS_entercritical();
void SNDSYS_leavecritical();

/// Adds a bank image to the bank list (sbadd.cpp).
int SNDbankadd(int *pbhandle, void *pBank);

/// Plays a patch of a bank (sbplay.cpp).
int SNDBANK_play(int bank, int patch, SNDPLAYOPTS *pOpts);

/// Starts the release envelopes of a sound (srelease.cpp).
int SNDrelease(int handle);

/// Whether a sound is over (its handle no longer valid; sover.cpp).
int SNDover(int handle);

/// Voice use of the sound system (SNDPROFILE_voices): voices playing in the main CPU's range. Layout of the Skate 2
/// PDB (4 bytes).
struct SNDPROFVOICES
{
    unsigned short currentmaincpu;
    char pad[2];
};

// Profiling (sprof.cpp, sprofvoc.cpp).
char *SNDPROFILE_functions();
int SNDPROFILE_voices(SNDPROFVOICES *pVoices);

int SNDSTRM_modifyhold(int requestHandle, int hold);

int SNDSTRM_pitchmult(int strmHandle, int pitchMult);

int SNDpitchmult(int handle, int pitchMult);

int SNDvol(int handle, int vol);

/// One packet of sample data submitted to a packet player (SNDPKTPLAY_submit): its format, frame count, whether
/// it continues the previous packet, the size of its samples and one sample pointer per channel. Layout of the
/// Skate 2 PDB (36 bytes); 3.02.00 SNDPKTPLAY_submit reads numframes/continuation as the high 31 bits / low bit.
struct SNDPACKET
{
    SNDSAMPLEFORMAT ssf;
    unsigned int numframes : 31;
    unsigned int continuation : 1;
    int sizeofsamples;
    void *psamples[6];
};

// Packet player (spktplay.cpp, spktctoh.cpp): plays sample data the client submits packet by packet; parameter
// names of the Skate 2 PDB.
int SNDPKTPLAY_create(void (*preleasefunc)(void *, void *), void (*pframesfunc)(int, int, void *), void *pclientdata,
                      void *pmem, int memsize);
int SNDPKTPLAY_destroy(int packetinstancehandle);
int SNDPKTPLAY_start(int packetinstancehandle, SNDSAMPLEFORMAT *pssf, SNDSAMPLEATTR *pssa, SNDPLAYOPTS *pspo);
int SNDPKTPLAY_stop(int packetinstancehandle);
int SNDPKTPLAY_submit(int packetinstancehandle, SNDPACKET *psp);
int SNDPKTPLAY_submitspace(int packetinstancehandle);
int SNDPKTPLAY_framesoutstanding(int packetinstancehandle);
int SNDPKTPLAY_overhead(int maxpackets);

// Optional decoders, linked into the mixer on demand (mix\sinitl3.cpp, mix\siniteal3.cpp): MPEG layer 3 (the
// generic players' EnableMP3) and EA Layer 3 (rwmovie's AudioRenderer_RWAudio::Start).
void SNDSYS_linklayer3();
void SNDSYS_linkealayer3();

/// The sample data of a patch (SNDBANK_patchinfo): its frame count and each channel's samples. Layout of the Skate 2
/// PDB (28 bytes).
struct SNDSAMPLEDESC
{
    unsigned int totalframes;
    void *psamples[6];
};

/// What a user data client (SNDSYS_adduserdataclient) is told about a block of user data of a patch or stream: the
/// event type, the data and its size, and the sound and stream request it belongs to (-1 when none). Layout of the
/// Skate 2 PDB (20 bytes), as SNDBANKI_userdatacallback fills it.
struct SNDUSERDATACBINFO
{
    int type;
    void *pdata;
    int size;
    int shandle;
    int sndstrmrequest;
};

#endif // SND_SNDO_H
