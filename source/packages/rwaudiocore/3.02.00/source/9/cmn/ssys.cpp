// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Snd9::System's settings: the limits and options of the sound system read and written through the SND
/// system options (SNDSYS_getopts / SNDSYS_setopts).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists ssys.cpp; UNPROVEN for
/// 3.02.00); the definition order is the one the three emission runs of these functions agree on.

#include "snd/sndo.h"
#include "rw/audio/core/voice.h"
#include "sndcmn.h"

namespace Snd9 {

/// The resample quality is kept as a percentage.
#define SND_RESAMPLE_QUALITY_SCALE 100.0f

/**
  \brief Converts a SND error code into a Snd9::Result.
  \param sndErr  0 or a negative SND error code.
  \return        The matching Result; RESULT_ERR_GENERAL for codes without one.
*/
// 0x8312DFF8
Result SndErrToResult(int sndErr)
{
    switch (sndErr)
    {
    case kSndErrorNone:
        return RESULT_OK;
    case kSndErrorFile:
        return RESULT_ERR_FILEERROR;
    case kSndErrorInUse:
        return RESULT_ERR_ALREADYINUSE;
    case kSndErrorUnsupported:
        return RESULT_ERR_UNSUPPORTEDOPT;
    case kSndErrorNotInstalled:
        return RESULT_ERR_NOTINIT;
    case kSndErrorDriver:
        return RESULT_ERR_DRIVER;
    case kSndErrorNoMemory:
    case kSndErrorMemory:
        return RESULT_ERR_MEMERROR;
    case kSndErrorParam:
        return RESULT_ERR_INVPARAM;
    case kSndErrorDataFormat:
        return RESULT_ERR_INVDATAFORMAT;
    default:
        return RESULT_ERR_GENERAL;
    }
}

/**
  \brief Reads the sound system's options.
  \param pOpts  Receives the options.
  \return       The result of SNDSYS_getopts.
*/
// 0x83167848
Result SafeGetOpts(SNDSYSOPTS *pOpts)
{
    return SndErrToResult(SNDSYS_getopts(pOpts));
}

/**
  \brief Applies the sound system's options.
  \param pOpts  The options.
  \return       The result of SNDSYS_setopts.
*/
// 0x8317B7F8
Result SafeSetOpts(SNDSYSOPTS *pOpts)
{
    return SndErrToResult(SNDSYS_setopts(pOpts));
}

/**
  \brief Sets the number of sound banks.
  \param maxBanks  The number of banks.
  \return          RESULT_OK.
*/
// 0x8317B820
Result System::SetMaxBanks(int maxBanks)
{
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.maxbanks = static_cast<unsigned short>(maxBanks);
    SNDSYS_setopts(&opts);
    return RESULT_OK;
}

/**
  \brief Reads the number of sound banks.
  \param pMaxBanks  Receives the number of banks.
  \return           RESULT_OK.
*/
// 0x83167870
Result System::GetMaxBanks(int *pMaxBanks)
{
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    *pMaxBanks = opts.set.maxbanks;
    return RESULT_OK;
}

/**
  \brief Sets the number of sound streams.
  \param maxStreams  The number of streams.
  \return            RESULT_OK.
*/
// 0x8317B858
Result System::SetMaxStreams(int maxStreams)
{
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.maxstreams = static_cast<unsigned char>(maxStreams);
    SNDSYS_setopts(&opts);
    return RESULT_OK;
}

/**
  \brief Sets whether a new sound may steal a voice of equal priority.
  \param steal  True to steal voices of equal priority.
  \return       RESULT_OK.
*/
// 0x8317B890
Result System::SetStealEqualPriorityVoices(bool steal)
{
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.stealequalpriorityvoices = steal;
    SNDSYS_setopts(&opts);
    return RESULT_OK;
}

/**
  \brief Sets the seed of the sound system's random generator.
  \param seed  The seed.
  \return      RESULT_OK.
*/
// 0x8317B8C8
Result System::SetRandomSeed(unsigned int seed)
{
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.randomseed = seed;
    SNDSYS_setopts(&opts);
    return RESULT_OK;
}

/**
  \brief Reads the most voices the sound system can have.
  \param pMaxVoices  Receives the number of voices (0 until read).
  \return            RESULT_OK.
*/
// 0x831678A8
Result System::CapVoices(int *pMaxVoices)
{
    *pMaxVoices = 0;

    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    *pMaxVoices = opts.cap.voicesmaincpumax;
    return RESULT_OK;
}

/**
  \brief Sets the number of voices (SNDSYS_setopts limits it to CapVoices).
  \param numVoices  The number of voices.
  \return           RESULT_OK.
*/
// 0x8317B900
Result System::SetVoices(int numVoices)
{
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.voicesmaincpu = static_cast<unsigned char>(numVoices);
    SNDSYS_setopts(&opts);
    return RESULT_OK;
}

/**
  \brief Reads the number of voices.
  \param pNumVoices  Receives the number of voices.
  \return            RESULT_OK.
*/
// 0x831678E8
Result System::GetVoices(int *pNumVoices)
{
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    *pNumVoices = opts.set.voicesmaincpu;
    return RESULT_OK;
}

/**
  \brief Sets the resample quality.
  \param quality  The quality, 0 to 1.
  \return         RESULT_OK.
*/
// 0x8317B938
Result System::SetResampleQuality(float quality)
{
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.set.resamplequality = static_cast<unsigned char>(quality * SND_RESAMPLE_QUALITY_SCALE);
    SNDSYS_setopts(&opts);
    return RESULT_OK;
}

/**
  \brief Reads the resample quality.
  \param pQuality  Receives the quality, 0 to 1.
  \return          RESULT_OK.
*/
// 0x83167920
Result System::GetResampleQuality(float *pQuality)
{
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    *pQuality = opts.set.resamplequality * (1.0f / SND_RESAMPLE_QUALITY_SCALE);
    return RESULT_OK;
}

/**
  \brief Installs the profiling hooks the sound system calls around its functions.
  \param pEnter  Called with a function's name when it is entered.
  \param pLeave  Called with a function's name when it is left.
  \return        RESULT_OK.
*/
// 0x8317B988
Result Profile::SetFunctionProfiler(void (*pEnter)(const char *), void (*pLeave)(const char *))
{
    SNDSYSOPTS opts;
    SNDSYS_getopts(&opts);
    opts.vec.profileenter = pEnter;
    opts.vec.profileleave = pLeave;
    SNDSYS_setopts(&opts);
    return RESULT_OK;
}

/**
  \brief Shuts the Snd9 system down: releases the Snd9 service voice (the mixer thread releases it).
  \return  RESULT_OK.
*/
// 0x83188F88
Result System::Restore()
{
    rw::audio::core::System *pSystem = rw::audio::core::System::GetInstance();
    pSystem->Lock();
    gpSnd9ServiceVoice->Release();
    pSystem->Unlock();
    return RESULT_OK;
}

/**
  \brief Would turn the SSE mixer on or off; not an option on this platform.
  \return  RESULT_ERR_INVOPT.
*/
// 0x8312E0C0
Result System::SetSse(bool)
{
    return RESULT_ERR_INVOPT;
}

/**
  \brief Whether the sound system is initialised.
  \return  True once System::Init has installed it.
*/
// 0x8312E0C8
bool System::IsInited()
{
    return sndgs.installed == 1;
}

} // namespace Snd9

// The SND9 global state. Its storage was not placed by the reconstruction (the binary's .bss; UNPROVEN that it is
// this file's): defined here so that the library links.
SNDGLOBALSTATE sndgs;
