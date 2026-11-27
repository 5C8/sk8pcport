// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 system installation: the system options (SNDSYS_getopts / SNDSYS_setopts), the voices' common state,
/// SNDSYSI_init / SNDSYS_restore, and Snd9::System::Init, which installs SND9 and puts its service plug-in on an
/// rwaudiocore voice.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (Skate 2 has SNDSYS_restore at
/// ssysinit.cpp:223); which functions it held in 3.02.00 is UNPROVEN: the bulk unit emitted them in four runs
/// (getopts after ssine.cpp's code; setopts and chanpubinit after sreallocbuf.cpp's; restore after ssys.cpp's;
/// SNDSYSI_init and Snd9::System::Init after sndplayer1.cpp's), all in its ALPHA order. The names of the statics
/// and locals are reconstructions.

#include <string.h>
#include "snd/sndo.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/snd9.h"
#include "sndcmn.h"
#include "../mix/smixer.h"

/// Defaults of the sound system's settings (SNDSYS_getopts).
enum
{
    kDefaultMaxBanks = 16,
    kDefaultMaxStreams = 16,
    kDefaultVoicesMainCpu = 32,
    kDefaultResampleQuality = 25,   ///< Percent (Snd9::System::SetResampleQuality scales by 100).
    kDefaultOutputChannels = 5,
    kDefaultOutputLfe = 1
};

/// Limits SNDSYS_setopts clamps the settings to.
enum
{
    kMaxStreams = 32,
    kMaxVoices = 255,
    kMaxVoicesMainCpu = 255         ///< The capability SNDSYS_getopts reports.
};

/// Period of SND9's variable timer, in milliseconds.
#define SND_VARIABLE_TIMER_PERIOD 10.0f

/// Processing stage of the Snd9 service voice (the first one the mixer runs).
#define SND9_SERVICE_PROCESSING_STAGE 0

/// Output channels of the Snd9 service voice's plug-ins.
#define SND9_SERVICE_OUTPUT_CHANNELS 6

namespace Snd9 {

// .data 0x84475988 and 0x8447598C: after sst.cpp's gEndChunkId and before stpparse.cpp's snddefaultenvelope, so in
// one of sstop.cpp ... ssysserv.cpp by the bulk unit's alphabetical order; this file installs both (UNPROVEN).

/// Master volume of the sound system (SNDSYSI_init resets it to 1).
float gMasterVol = 1.0f;

/// Number of effect buses (fixed at one in 3.02.00: nothing writes it).
int gMaxFxBuses = 1;

} // namespace Snd9

/// The rwaudiocore voice that runs the Snd9 service plug-in (Snd9::System::Init creates it, Snd9::System::Restore
/// releases it). .bss, in the Skate 2 map with the source\9 files' unit (not the plug-ins'); this file UNPROVEN.
rw::audio::core::Voice *gpSnd9ServiceVoice;

/**
  \brief Reads the sound system's options. The first call sets the defaults (and keeps them as the previous
         settings).
  \param pOpts  Receives the options.
  \return       The result of the platform's capability query.
*/
// 0x8312E0E8
int SNDSYS_getopts(SNDSYSOPTS *pOpts)
{
    static int sCapsResult;
    static int sDefaultsSet;

    if (!sDefaultsSet)
    {
        sndgs.sso.cap.voicesmaincpumax = kMaxVoicesMainCpu;
        sCapsResult = SNDPLATFORM_outputcaps();
        sndgs.sso.set.maxbanks = kDefaultMaxBanks;
        sndgs.sso.set.maxstreams = kDefaultMaxStreams;
        sndgs.sso.set.stealequalpriorityvoices = 1;
        sndgs.sso.set.voicesmaincpu = kDefaultVoicesMainCpu;
        sndgs.sso.set.resamplequality = kDefaultResampleQuality;
        sndgs.sso.set.outputchannels = kDefaultOutputChannels;
        sndgs.sso.set.outputlfe = kDefaultOutputLfe;
        sDefaultsSet = 1;
        sndgs.prevset = sndgs.sso.set;
    }

    *pOpts = sndgs.sso;
    return sCapsResult;
}

/**
  \brief Applies the sound system's settings and hooks: streams and voices are clamped to their limits, the
         mixer takes the resample quality, and once the system is installed the other settings go back to their
         previous values. The result becomes the previous settings.
  \param pOpts  The options (the capabilities are ignored).
  \return       0.
*/
// 0x83167970
int SNDSYS_setopts(SNDSYSOPTS *pOpts)
{
    sndgs.sso.set = pOpts->set;
    sndgs.sso.vec = pOpts->vec;

    if (sndgs.sso.set.maxstreams > kMaxStreams)
    {
        sndgs.sso.set.maxstreams = kMaxStreams;
    }
    if (sndgs.sso.set.voicesmaincpu > sndgs.sso.cap.voicesmaincpumax)
    {
        sndgs.sso.set.voicesmaincpu = sndgs.sso.cap.voicesmaincpumax;
    }
    sndgs.voicestotal = sndgs.sso.set.voicesmaincpu;
    if (sndgs.voicestotal > kMaxVoices)
    {
        sndgs.voicestotal = kMaxVoices;
    }

    SNDPLATFORM_outputset();
    Snd9::gVariableTimerPeriod = SND_VARIABLE_TIMER_PERIOD;
    sndgs.prevset = sndgs.sso.set;
    return 0;
}

/**
  \brief Allocates the voices' common state (sndgs.chan, cleared) with every voice's effect levels behind the
         array, each level set to 1.
  \return  0.
*/
// 0x83167A88
int SNDSYSI_chanpubinit()
{
    int size = sndgs.voicestotal * (sizeof(CHANPUB) + Snd9::gMaxFxBuses * sizeof(FXVOLUME));
    sndgs.chan = static_cast<CHANPUB *>(SNDMEMI_alloc("Common Voice State", size));
    memset(sndgs.chan, 0, size);

    FXVOLUME *pFxVolume = reinterpret_cast<FXVOLUME *>(&sndgs.chan[sndgs.voicestotal]);
    for (int chan = 0; chan < sndgs.voicestotal; chan++)
    {
        sndgs.chan[chan].pFxVolume = pFxVolume;
        for (int bus = 0; bus < Snd9::gMaxFxBuses; bus++)
        {
            sndgs.chan[chan].pFxVolume[bus].fxLevel = 1.0f;
        }
        pFxVolume += Snd9::gMaxFxBuses;
    }
    return 0;
}

/**
  \brief Uninstalls the sound system: runs the subsystems' restore hooks, frees the speaker table, removes every
         bank, destroys the mixer and the platform driver, and frees the voices' state and the bank list.
  \return  0, or kSndErrorNotInstalled.
*/
// 0x8317B9D0
int SNDSYS_restore()
{
    if (sndgs.installed != 1)
    {
        return kSndErrorNotInstalled;
    }

    if (sndgs.aemsrestore)
    {
        sndgs.aemsrestore();
    }
    if (sndgs.otherrestore)
    {
        sndgs.otherrestore();
    }
    if (sndgs.streamrestore)
    {
        sndgs.streamrestore();
    }
    SNDI_freespkrtable();
    if (sndgs.bankremove)
    {
        // -1: every bank.
        sndgs.bankremove(-1);
    }
    MIX_destroy();
    SNDPLATFORM_restore();

    rw::audio::core::System::GetInstance()->Lock();
    SNDMEMI_free(sndgs.chan);
    SNDMEMI_free(sndgs.banklist);
    rw::audio::core::System::GetInstance()->Unlock();

    sndgs.installed = 0;
    return 0;
}

/**
  \brief Installs the sound system (once): takes the default options if none were set, seeds the random
         generator, allocates the voices' state and the bank list, resets the servers and the master volume, then
         starts the platform driver and the mixer and sets up the speakers.
  \return  0, or the platform driver's error (the system is then left uninstalled).
*/
// 0x831959E8
int SNDSYSI_init()
{
    if (sndgs.installed)
    {
        return 0;
    }

    if (sndgs.voicestotal == 0)
    {
        int result = SNDSYS_getopts(&sndgs.sso);
        if (result < 0)
        {
            return result;
        }
        SNDSYS_setopts(&sndgs.sso);
    }

    SNDI_randomseed(sndgs.sso.set.randomseed);
    sndgs.installed = 1;

    rw::audio::core::System::GetInstance()->Lock();
    SNDSYSI_chanpubinit();
    sndgs.banklist = static_cast<BANKLIST *>(SNDMEMI_alloc("Bank List Array", sndgs.sso.set.maxbanks * 8));
    memset(sndgs.banklist, 0, sndgs.sso.set.maxbanks * 8);
    rw::audio::core::System::GetInstance()->Unlock();

    sndgs.audiotick = 0;
    Snd9::gMasterVol = 1.0f;
    sndgs.numuserdataclients = 0;
    sndgs.numserverclients100hz = 0;
    sndgs.numserverclients = 0;

    int result = SNDPLATFORM_init();
    if (result < 0)
    {
        SNDPLATFORM_restore();
        sndgs.installed = 0;
        return result;
    }

    MIXCONFIG mc;
    float sampleRate = rw::audio::core::System::GetInstance()->GetSampleRate();
    mc.inputchannels = sndgs.sso.set.voicesmaincpu;
    mc.outputchannels = sndgs.sso.set.outputchannels + sndgs.sso.set.outputlfe;
    // Rounded in a local as RoundToInt does (the binary converts into a stack temporary first).
    int outputRate = sampleRate >= 0.0f ? static_cast<int>(sampleRate + 0.5f) : static_cast<int>(sampleRate - 0.5f);
    mc.outputrate = outputRate;
    mc.outputinterleaved = 0;
    mc.chanovercallback = SNDVOICEI_free;
    MIX_create(&mc);

    Snd9::gTotalOutputChannels = sndgs.sso.set.outputchannels + sndgs.sso.set.outputlfe;
    SNDI_spkrconfig();
    SNDI_precalcaztospkrvol();
    return 0;
}

namespace Snd9 {

/**
  \brief Installs SND9 on rwaudiocore: waits until rwaudiocore has run the commands queued so far, installs the
         sound system with its current options, and creates the service voice: a Snd9Service plug-in feeding a
         Send connected to the given sub mix.
  \param pSubMix  Sub mix SND9's output goes to; NULL for the system's mastering sub mix.
  \return         RESULT_OK (also when already installed), or the error of reading the options.
*/
// 0x831960A8
Result System::Init(rw::audio::core::PlugIn *pSubMix)
{
    rw::audio::core::System *pSystem = rw::audio::core::System::GetInstance();
    if (sndgs.installed == 1)
    {
        return RESULT_OK;
    }

    pSystem->Lock();
    unsigned int commandTimeStamp = pSystem->GetCommandTimeStamp();
    pSystem->Unlock();

    bool commandsComplete;
    do
    {
        pSystem->Lock();
        commandsComplete = pSystem->IsCommandComplete(commandTimeStamp);
        pSystem->Unlock();
    } while (!commandsComplete);

    SNDSYSOPTS opts;
    Result result = SndErrToResult(SNDSYS_getopts(&opts));
    if (result < RESULT_OK)
    {
        // The Result is converted a second time (as the binary does; an error maps to RESULT_ERR_GENERAL).
        return SndErrToResult(result);
    }
    SNDSYS_setopts(&opts);
    SNDSYSI_init();

    pSystem->Lock();
    rw::audio::core::PlugInRegistry *pPlugInRegistry = pSystem->GetPlugInRegistry();
    rw::audio::core::PlugInDescRunTime *pSendHandle =
        pPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::Send::GetPlugInDescRunTime());
    rw::audio::core::PlugInDescRunTime *pServiceHandle =
        pPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::Snd9Service::GetPlugInDescRunTime());
    if (!pSubMix)
    {
        pSubMix = pSystem->GetMasteringSubMix();
    }

    rw::audio::core::PlugInConfig plugInConfigs[2];
    plugInConfigs[0].plugInHandle = pServiceHandle;
    plugInConfigs[0].pConstructorParams = 0;
    plugInConfigs[0].outputChannels = SND9_SERVICE_OUTPUT_CHANNELS;
    plugInConfigs[1].pConstructorParams = 0;
    plugInConfigs[1].plugInHandle = pSendHandle;
    plugInConfigs[1].outputChannels = SND9_SERVICE_OUTPUT_CHANNELS;

    rw::audio::core::PlugIn **ppPlugIns;
    gpSnd9ServiceVoice = rw::audio::core::Voice::CreateInstance(SND9_SERVICE_PROCESSING_STAGE, 2, plugInConfigs,
                                                                &ppPlugIns, rw::audio::core::System::GetInstance());

    rw::audio::core::Send::ConnectByPointerParams connectParams;
    connectParams.pSubMix = pSubMix;
    ppPlugIns[1]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectParams);
    pSystem->Unlock();
    return RESULT_OK;
}

} // namespace Snd9
