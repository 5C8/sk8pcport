// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The standard AEMS sample player (AemsStandardSamplePlayer) and its factory: plays an AEMS sample on a voice of
/// rw audio core plug-ins, with a panner voice per channel of a multi-channel sample.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB and the Skate It DWARF,
/// the names of statics and parameters come from the Skate 2 PDB, and those of the other locals from the game's copy
/// of this file (sk8/code/audio/sk8sampleplayerfactory.cpp, which has the same code plus the flange send).

#include "snd/sndo.h"
#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/plugin.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"
#include "rw/audio/core/plugins/gain.h"
#include "rw/audio/core/plugins/highpassiir2.h"
#include "rw/audio/core/plugins/lowpassiir2.h"
#include "rw/audio/core/decoders/decxas.h"
#include "rw/audio/core/decoders/decxas1.h"
#include "rw/audio/core/plugins/pan2d.h"
#include "rw/audio/core/plugins/rechannel.h"
#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/plugins/route.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/sndplayer1.h"
#include "rw/audio/core/plugins/submix.h"
#include "saemssp.h"
/// AEMS volume and level inputs run from 0 to 32767.
#define AEMS_INPUT_SCALE (1.0f / 32767.0f)
/// The AEMS pitch input is a 4.12 fixed-point ratio.
#define AEMS_PITCH_SCALE (1.0f / 4096.0f)
/// AEMS azimuths are 16-bit fractions of a turn; Pan2D takes degrees.
#define AEMS_AZIMUTH_TO_DEGREES (360.0f / 65536.0f)
/// AEMS sample priorities are percentages.
#define AEMS_PRIORITY_SCALE 0.01f
/// Most plug-ins a sample player's main voice can hold.
#define MAINVOICE_MAX_INDEX 14

namespace Snd9 {

/// The plug-ins of a panner voice (sub-mix, panner, dry send), set up by the first CreateInstance.
rw::audio::core::PlugInConfig gAemsSubMixPlugInConfig[3];

} // namespace Snd9

// The plug-in types the sample players use, registered by the first CreateInstance.
static rw::audio::core::PlugInRegistry *gpPlugInRegistry;
static rw::audio::core::PlugInDescRunTime *gGainHandle;
static rw::audio::core::PlugInDescRunTime *gHighPassIir2Handle;
static rw::audio::core::PlugInDescRunTime *gLowPassIir2Handle;
static rw::audio::core::PlugInDescRunTime *gPan2DHandle;
static rw::audio::core::PlugInDescRunTime *gRouteHandle;
static rw::audio::core::PlugInDescRunTime *gSendHandle;
static rw::audio::core::PlugInDescRunTime *gSndPlayer1Handle;
static rw::audio::core::PlugInDescRunTime *gRechannelHandle;
static rw::audio::core::PlugInDescRunTime *gResampleHandle;
static rw::audio::core::PlugInDescRunTime *gSubMixHandle;
static unsigned char gAemsPlugInsRegistered;

namespace Snd9 {

const unsigned char AemsStandardSamplePlayer::MAX_SAMPLE_CHANNELS = 6;

/// Plug-ins of a sample player's main voice: the fixed chain first, then (from kMainFirstOptional on) the wet
/// send, the gain, and either a route per channel or the panner and the dry send.
enum
{
    kMainSndPlayer = 0,
    kMainRechannel = 1,
    kMainResample = 2,
    kMainHighPass = 3,
    kMainLowPass = 4,
    kMainFirstOptional = 5
};

/// Plug-ins of a panner voice (gAemsSubMixPlugInConfig): the sub-mix the main voice routes one channel into,
/// its panner and the send to the dry sub-mix.
enum
{
    kPannerSubMix = 0,
    kPannerPan2D = 1,
    kPannerSendDry = 2,
    kPannerPlugInCount = 3
};

/// Processing stages (Voice::CreateInstance): the panner voices mix what the main voices route into them.
enum
{
    kSamplePlayerStage = 0,
    kPannerStage = 1
};

/**
  \brief Builds a player with no voice: unity pitch, volume and dry level, no wet level, no request.
*/
// 0x8312A1C8
AemsStandardSamplePlayer::AemsStandardSamplePlayer()
: mpVoice(NULL), mpSndPlayer(NULL), mpResample(NULL), mpHighPass(NULL), mpLowPass(NULL), mpSendWet(NULL), mpGain(NULL),
  mPitch(1.0f), mVol(1.0f), mDryLevel(1.0f), mWetLevel(0.0f), mRequestHandle(-1.0f), mSampleLength(0.0),
  mPauseState(PAUSESTATE_UNPAUSED), mNumChannels(0), mNumPannerVoices(0)
{
    for (int i = 0; i < 5; ++i) { mpPannerVoice[i] = NULL; }
    for (int i = 0; i < 5; ++i) { mpPan2D[i] = NULL; }
}

/**
  \brief Releases the main voice and the panner voices and frees the player.
*/
// 0x831849D8
void AemsStandardSamplePlayer::Release()
{
    if (mpVoice != NULL)
    {
        mpVoice->Release();
    }

    // Only a sample of more than one channel has panner voices.
    if (mNumPannerVoices > 1)
    {
        for (int i = 0; i < mNumPannerVoices; ++i)
        {
            if (mpPannerVoice[i] != NULL)
            {
                mpPannerVoice[i]->Release();
            }
        }
    }

    rw::audio::core::System::GetInstance()->Delete(this);
}

/**
  \brief Sets one of the player's inputs (PLAYER_INPUT_TIMEMULT, PLAYER_INPUT_AZIMUTH (see SetAzimuth),
         PLAYER_INPUT_ELEVATION and the user inputs are ignored).
  \param inputSelector  The input: pitch, volume, wet and dry levels, low- and high-pass cut-offs.
  \param value          The AEMS value (volume and levels 0 to 32767, pitch 4.12 fixed point, cut-offs in Hz).
*/
// 0x83184A98
void AemsStandardSamplePlayer::SetInput(Snd9::IAemsSamplePlayer::InputSelector inputSelector, int value)
{
    switch (inputSelector)
    {
        case PLAYER_INPUT_PITCHMULT:
            // mPitch keeps the unity pitch Unpause restores.
            mpResample->SetAttribute(rw::audio::core::Resample::ATTRIBUTE_SETPITCH, (float)value * AEMS_PITCH_SCALE);
            break;

        case PLAYER_INPUT_VOL:
            mVol = (float)value * AEMS_INPUT_SCALE;

            if (mpGain != NULL)
                mpGain->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, mDryLevel * mVol);

            if (mpSendWet != NULL)
                mpSendWet->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, mWetLevel * mVol);
            break;

        case PLAYER_INPUT_FXWET0:
            mWetLevel = (float)value * AEMS_INPUT_SCALE;
            if (mpSendWet != NULL)
                mpSendWet->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, mVol * mWetLevel);
            break;

        case PLAYER_INPUT_LOWPASS:
            if (mpLowPass != NULL)
                mpLowPass->SetAttribute(rw::audio::core::LowPassIir2::ATTRIBUTE_SETFREQUENCY, (float)value);
            break;

        case PLAYER_INPUT_HIGHPASS:
            if (mpHighPass != NULL)
                mpHighPass->SetAttribute(rw::audio::core::HighPassIir2::ATTRIBUTE_SETFREQUENCY, (float)value);
            break;

        case PLAYER_INPUT_DRYLEVEL:
            mDryLevel = (float)value * AEMS_INPUT_SCALE;
            if (mpGain != NULL)
                mpGain->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, mVol * mDryLevel);
            break;

        default:
            break;
    }
}

/**
  \brief Pans the panner voices: each channel's azimuth from the legacy table for the sample's channel count,
         turned by the sample's azimuth.
  \param azimuth          The sample's azimuth (16-bit fraction of a turn).
  \param pLegacyAzimuths  Channel azimuths per channel count (row numChannels - 1).
*/
// 0x83184D10
void AemsStandardSamplePlayer::SetAzimuth(int azimuth, const int (*pLegacyAzimuths)[6][6])
{
    const int *pChannelAzimuths = (*pLegacyAzimuths)[mNumChannels - 1];
    const int numPannerVoices = mNumPannerVoices;

    for (int i = 0; i < numPannerVoices; ++i)
    {
        // Azimuths wrap around a 16-bit turn.
        const unsigned short channelAzimuth = static_cast<unsigned short>(pChannelAzimuths[i] + azimuth);

        mpPan2D[i]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH, (float)channelAzimuth * AEMS_AZIMUTH_TO_DEGREES);
    }
}

/**
  \brief Reads the player's outputs: whether it plays, the time left and the current time of its request (ms).
  \param numOutputs  Entries in pValues (all cleared first).
  \param pValues     Receives the outputs (Snd9::IAemsSamplePlayer::OutputSelector); all 0 once a voice is expelled.
*/
// 0x83165A40
void AemsStandardSamplePlayer::GetOutputs(int numOutputs, int *pValues)
{
    for (int i = 0; i < numOutputs; ++i)
    {
        pValues[i] = 0;
    }

    // An expelled voice has stopped playing: every output stays 0.
    if (mpVoice->IsExpelled())
        return;

    if (mNumPannerVoices > 1)
    {
        for (int i = 0; i < mNumPannerVoices; ++i)
        {
            if (mpPannerVoice[i]->IsExpelled())
                return;
        }
    }

    pValues[PLAYER_OUTPUT_CONTROL] = 1;
    float currentRequest;
    mpSndPlayer->GetAttribute(rw::audio::core::SndPlayer1::ATTRIBUTE_GETCURRENTREQUEST, &currentRequest);

    if (currentRequest < mRequestHandle)
    {
        // Our request has not started yet.
        pValues[PLAYER_OUTPUT_CURRENTTIME] = 0;
        pValues[PLAYER_OUTPUT_REMAININGTIME] = (int)(mSampleLength * 1000.0);
    }
    else
    {
        double currentPosition;
        mpSndPlayer->GetAttribute(rw::audio::core::SndPlayer1::ATTRIBUTE_GETSAMPLEPOSITION, &currentPosition);

        pValues[PLAYER_OUTPUT_CURRENTTIME] = (int)(currentPosition * 1000.0);
        pValues[PLAYER_OUTPUT_REMAININGTIME] = (int)((mSampleLength - currentPosition) * 1000.0);
    }
}

/**
  \brief Pauses the player: gain, wet send and pitch to 0.
*/
// 0x83184F58
void AemsStandardSamplePlayer::Pause()
{
    mpGain->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, 0.0f);

    if (mpSendWet != NULL)
        mpSendWet->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 0.0f);

    mpResample->SetAttribute(rw::audio::core::Resample::ATTRIBUTE_SETPITCH, 0.0f);

    mPauseState = PAUSESTATE_PAUSED;
}

/**
  \brief Resumes a paused player: gain and wet send from the levels and the volume, pitch from mPitch.
*/
// 0x83185018
void AemsStandardSamplePlayer::Unpause()
{
    mpGain->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, mDryLevel * mVol);

    if (mpSendWet != NULL)
        mpSendWet->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, mWetLevel * mVol);

    mpResample->SetAttribute(rw::audio::core::Resample::ATTRIBUTE_SETPITCH, mPitch);

    mPauseState = PAUSESTATE_UNPAUSED;
}

/**
  \brief Creates the player of an AEMS sample: registers the plug-ins on the first call, then builds the main
         voice (sample player, rechannel, resampler, high- and low-pass filters, wet send, gain) and its output:
         for a mono sample a panner and a dry send, for more channels a route per channel into a panner voice of
         its own (the LFE channel of a 5.1 sample goes straight to the dry sub-mix), and starts the sample.
  \param pRamSample        The sample's header (and data, for a RAM sample).
  \param samplePriority    The voice priority in percent.
  \param pSampleAzimuths   The azimuth of each channel.
  \param pStreamFilePath   The stream file of a streamed sample, else NULL.
  \param streamFileOffset  The sample's offset in the stream file.
  \return                  The player, NULL when it or a voice could not be created.
*/
// 0x831850E8
Snd9::IAemsSamplePlayer *AemsStandardSamplePlayerFactory::CreateInstance(void *pRamSample, int samplePriority, const int *pSampleAzimuths, const char *pStreamFilePath, int streamFileOffset, const Snd9::AemsPlayerInputAccessor *)
{
    rw::audio::core::System *pSystem = rw::audio::core::System::GetInstance();
    rw::audio::core::PlugIn *pRoute[Snd9::CHANNEL_MAX];    // the main voice's route per channel
    rw::audio::core::PlugIn *pSubMix[Snd9::CHANNEL_LFE];   // each panner voice's sub-mix
    rw::audio::core::PlugIn *pSendDry[Snd9::CHANNEL_LFE];  // each panner voice's dry send
    rw::audio::core::SndPlayer1::PlayParams playParams;
    int mainRouteIndex[Snd9::CHANNEL_MAX];  // the main voice's route plug-in per channel
    rw::audio::core::PlugIn **mainPlugInPtrs;

    if (!gAemsPlugInsRegistered)
    {
        // Registered once, by the first player (until AemsStandardSamplePlayerFactory::Release; 4.04.00 has this
        // in RegisterAemsPlugIns).
        pSystem->Lock();

        gpPlugInRegistry = pSystem->GetPlugInRegistry();

        // Without a dry sub-mix of its own AEMS mixes into the mastering voice.
        if (Snd9::Aems::GetDrySubMix() == NULL)
        {
            Snd9::Aems::SetDrySubMix(pSystem->GetMasteringSubMix());
        }

        // The run-time plug-ins the main and panner voices use.
        gGainHandle = gpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::Gain::GetPlugInDescRunTime());
        gHighPassIir2Handle = gpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::HighPassIir2::GetPlugInDescRunTime());
        gLowPassIir2Handle = gpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::LowPassIir2::GetPlugInDescRunTime());
        gPan2DHandle = gpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::Pan2D::GetPlugInDescRunTime());
        gRouteHandle = gpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::Route::GetPlugInDescRunTime());
        gSndPlayer1Handle = gpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::SndPlayer1::GetPlugInDescRunTime());
        gRechannelHandle = gpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::Rechannel::GetPlugInDescRunTime());
        gResampleHandle = gpPlugInRegistry->RegisterPlugInRunTime(rw::audio::core::Resample::GetPlugInDescRunTime());

        // Send and SubMix are standard plug-ins the audio core registered already.
        gSendHandle = gpPlugInRegistry->GetPlugInHandle(rw::audio::core::Send::GUID);
        gSubMixHandle = gpPlugInRegistry->GetPlugInHandle(rw::audio::core::SubMix::GUID);

        rw::audio::core::DecoderRegistry *pDecoderRegistry = pSystem->GetDecoderRegistry();
        pDecoderRegistry->RegisterDecoder(rw::audio::core::XasDec::GetDecoderDesc());
        pDecoderRegistry->RegisterDecoder(rw::audio::core::Xas1Dec::GetDecoderDesc());

        pSystem->Unlock();

        // A panner voice: a mono sub-mix, its 5.1 panner and the send to the dry sub-mix.
        gAemsSubMixPlugInConfig[kPannerSubMix].plugInHandle = gSubMixHandle;
        gAemsSubMixPlugInConfig[kPannerSubMix].pConstructorParams = NULL;
        gAemsSubMixPlugInConfig[kPannerSubMix].outputChannels = 1;

        gAemsSubMixPlugInConfig[kPannerPan2D].plugInHandle = gPan2DHandle;
        gAemsSubMixPlugInConfig[kPannerPan2D].pConstructorParams = NULL;
        gAemsSubMixPlugInConfig[kPannerPan2D].outputChannels = Snd9::CHANNEL_MAX;

        gAemsSubMixPlugInConfig[kPannerSendDry].plugInHandle = gSendHandle;
        gAemsSubMixPlugInConfig[kPannerSendDry].pConstructorParams = NULL;
        gAemsSubMixPlugInConfig[kPannerSendDry].outputChannels = Snd9::CHANNEL_MAX;

        gAemsPlugInsRegistered = 1;
    }

    AemsStandardSamplePlayer *pThis;
    pSystem->New2(&pThis, 0);

    if (pThis == NULL)
        return NULL;

    // New2 constructed the player already; the binary runs the constructor a second time.
    pThis = new (pThis) AemsStandardSamplePlayer();

    rw::audio::core::SndPlayer1::FileInfo fileInfo;
    rw::audio::core::SndPlayer1::GetFileInfo(pRamSample, &fileInfo);
    pThis->mNumChannels = fileInfo.numChannels;
    pThis->mSampleLength = (double)fileInfo.numSamples / (double)fileInfo.sampleRate;

    // The main voice: sample player, rechannel, resampler and filters at the sample's channel count.
    rw::audio::core::PlugInConfig mainPlugInConfig[MAINVOICE_MAX_INDEX];
    int plugInIndex = kMainFirstOptional;
    int sendWetIndex = -1;
    mainPlugInConfig[kMainSndPlayer].plugInHandle = gSndPlayer1Handle;
    mainPlugInConfig[kMainSndPlayer].pConstructorParams = NULL;
    mainPlugInConfig[kMainSndPlayer].outputChannels = pThis->mNumChannels;
    mainPlugInConfig[kMainRechannel].plugInHandle = gRechannelHandle;
    mainPlugInConfig[kMainRechannel].pConstructorParams = NULL;
    mainPlugInConfig[kMainRechannel].outputChannels = pThis->mNumChannels;
    mainPlugInConfig[kMainResample].plugInHandle = gResampleHandle;
    mainPlugInConfig[kMainResample].pConstructorParams = NULL;
    mainPlugInConfig[kMainResample].outputChannels = pThis->mNumChannels;
    mainPlugInConfig[kMainHighPass].plugInHandle = gHighPassIir2Handle;
    mainPlugInConfig[kMainHighPass].pConstructorParams = NULL;
    mainPlugInConfig[kMainHighPass].outputChannels = pThis->mNumChannels;
    mainPlugInConfig[kMainLowPass].plugInHandle = gLowPassIir2Handle;
    mainPlugInConfig[kMainLowPass].pConstructorParams = NULL;
    mainPlugInConfig[kMainLowPass].outputChannels = pThis->mNumChannels;

    // The wet send, when AEMS has an effects bus.
    if (Snd9::Aems::GetFxBusSubMix() != NULL)
    {
        sendWetIndex = plugInIndex;
        mainPlugInConfig[plugInIndex].plugInHandle = gSendHandle;
        mainPlugInConfig[plugInIndex].pConstructorParams = NULL;
        mainPlugInConfig[plugInIndex].outputChannels = pThis->mNumChannels;
        ++plugInIndex;
    }

    const int gainIndex = plugInIndex;
    mainPlugInConfig[gainIndex].plugInHandle = gGainHandle;
    mainPlugInConfig[gainIndex].pConstructorParams = NULL;
    mainPlugInConfig[gainIndex].outputChannels = pThis->mNumChannels;
    ++plugInIndex;

    int pan2DIndex = -1;
    int sendDryIndex = -1;

    if (pThis->mNumChannels > 1)
    {
        // A route per channel, into that channel's panner voice.
        for (int i = 0; i < pThis->mNumChannels; ++i)
        {
            mainRouteIndex[i] = plugInIndex;
            mainPlugInConfig[mainRouteIndex[i]].plugInHandle = gRouteHandle;
            mainPlugInConfig[mainRouteIndex[i]].pConstructorParams = NULL;
            mainPlugInConfig[mainRouteIndex[i]].outputChannels = pThis->mNumChannels;
            ++plugInIndex;
        }
    }
    else
    {
        // A mono sample pans in its main voice: the panner and the dry send.
        pan2DIndex = plugInIndex;
        mainPlugInConfig[plugInIndex].plugInHandle = gPan2DHandle;
        mainPlugInConfig[plugInIndex].pConstructorParams = NULL;
        mainPlugInConfig[plugInIndex].outputChannels = Snd9::CHANNEL_MAX;
        ++plugInIndex;
        sendDryIndex = plugInIndex;
        mainPlugInConfig[plugInIndex].plugInHandle = gSendHandle;
        mainPlugInConfig[plugInIndex].pConstructorParams = NULL;
        mainPlugInConfig[plugInIndex].outputChannels = Snd9::CHANNEL_MAX;
        ++plugInIndex;
    }

    pThis->mpVoice = rw::audio::core::Voice::CreateInstance(kSamplePlayerStage, plugInIndex, mainPlugInConfig, &mainPlugInPtrs, rw::audio::core::System::GetInstance());

    if (pThis->mpVoice == NULL)
        goto abort;

    // The plug-ins the inputs drive.
    pThis->mpSndPlayer = mainPlugInPtrs[kMainSndPlayer];
    pThis->mpResample = mainPlugInPtrs[kMainResample];
    pThis->mpHighPass = mainPlugInPtrs[kMainHighPass];
    pThis->mpLowPass = mainPlugInPtrs[kMainLowPass];
    pThis->mpGain = mainPlugInPtrs[gainIndex];

    if (pThis->mNumChannels > 1)
    {
        for (int i = 0; i < pThis->mNumChannels; ++i)
            pRoute[i] = mainPlugInPtrs[mainRouteIndex[i]];
    }

    const float priority = (float)samplePriority * AEMS_PRIORITY_SCALE;
    pThis->mpVoice->SetPriority(priority);

    // Start the sample ('AEMS' stream pool); the request handle tells our request in GetOutputs.
    playParams.pRamData = pRamSample;
    playParams.pStreamFilePath = pStreamFilePath;
    playParams.startTime = 0.0;
    playParams.streamFileOffset = streamFileOffset;
    playParams.expelMode = 1.0f;
    if (playParams.streamFileOffset < 0.0)
        playParams.streamFileOffset = 0.0;
    playParams.streamPoolGuid = 'AEMS';
    playParams.requestHandle = 0.0f;
    pThis->mpSndPlayer->Event(rw::audio::core::SndPlayer1::EVENT_PLAY, &playParams);
    pThis->mRequestHandle = playParams.requestHandle;

    // The wet send feeds the effects bus; it starts silent (SetInput's PLAYER_INPUT_FXWET0 sets it).
    if (Snd9::Aems::GetFxBusSubMix() != NULL)
    {
        pThis->mpSendWet = mainPlugInPtrs[sendWetIndex];
        rw::audio::core::Send::ConnectByPointerParams connectByPointerParams;
        connectByPointerParams.pSubMix = Snd9::Aems::GetFxBusSubMix();
        pThis->mpSendWet->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
        pThis->mpSendWet->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 0.0f);
    }
    else
    {
        pThis->mpSendWet = NULL;
    }

    // Every channel of a multi-channel sample has its panner voice, but for the LFE channel of a 5.1 sample, which
    // the main voice routes straight into the dry sub-mix's LFE channel.
    pThis->mNumPannerVoices = pThis->mNumChannels;

    if (pThis->mNumChannels == Snd9::CHANNEL_MAX)
    {
        pThis->mNumPannerVoices = Snd9::CHANNEL_LFE;

        rw::audio::core::Route::ConnectByPointerParams connectByPointerParams;
        connectByPointerParams.pSubMix = Snd9::Aems::GetDrySubMix();
        connectByPointerParams.sourceChannel = Snd9::CHANNEL_LFE;
        connectByPointerParams.targetChannel = Snd9::CHANNEL_LFE;
        connectByPointerParams.numChannels = 1.0f;
        pRoute[Snd9::CHANNEL_LFE]->Event(rw::audio::core::Route::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    }

    if (pThis->mNumChannels > 1)
    {
        for (int i = 0; i < pThis->mNumPannerVoices; ++i)
        {
            // A panner voice per channel: the route feeds its sub-mix, the panner pans it to the channel's
            // azimuth and the send mixes it into the dry sub-mix.
            rw::audio::core::Route::ConnectByPointerParams routeConnectByPointerParams;
            rw::audio::core::PlugIn **subMixVoicePtrs;
            pThis->mpPannerVoice[i] = rw::audio::core::Voice::CreateInstance(kPannerStage, kPannerPlugInCount, gAemsSubMixPlugInConfig, &subMixVoicePtrs, rw::audio::core::System::GetInstance());

            if (pThis->mpPannerVoice[i] == NULL)
                goto abort;

            pSubMix[i] = subMixVoicePtrs[kPannerSubMix];
            pThis->mpPan2D[i] = subMixVoicePtrs[kPannerPan2D];
            pSendDry[i] = subMixVoicePtrs[kPannerSendDry];

            pThis->mpPannerVoice[i]->SetPriority(priority);

            pThis->mpPan2D[i]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH, (float)pSampleAzimuths[i] * AEMS_AZIMUTH_TO_DEGREES);

            rw::audio::core::Send::ConnectByPointerParams connectByPointerParams;
            connectByPointerParams.pSubMix = Snd9::Aems::GetDrySubMix();
            pSendDry[i]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);

            // The route sends channel i of the main voice into the panner voice's mono sub-mix.
            routeConnectByPointerParams.pSubMix = pSubMix[i];
            routeConnectByPointerParams.sourceChannel = (float)i;
            routeConnectByPointerParams.targetChannel = 0.0f;
            routeConnectByPointerParams.numChannels = 1.0f;
            pRoute[i]->Event(rw::audio::core::Route::EVENT_CONNECTBYPOINTER, &routeConnectByPointerParams);
        }
    }
    else
    {
        // A mono sample: its own panner and dry send.
        pThis->mpPan2D[0] = mainPlugInPtrs[pan2DIndex];
        pSendDry[0] = mainPlugInPtrs[sendDryIndex];
        pThis->mpPan2D[0]->SetAttribute(rw::audio::core::Pan2D::ATTRIBUTE_SETAZIMUTH, (float)pSampleAzimuths[0] * AEMS_AZIMUTH_TO_DEGREES);

        rw::audio::core::Send::ConnectByPointerParams connectByPointerParams;
        connectByPointerParams.pSubMix = Snd9::Aems::GetDrySubMix();
        pSendDry[0]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    }

    return pThis;

abort:
    // A voice could not be created: Release frees the player with the voices it has.
    pThis->Release();
    return NULL;
}

/**
  \brief Forgets the plug-in registration, so the next CreateInstance registers the plug-ins again.
*/
// 0x8312A278
void AemsStandardSamplePlayerFactory::Release()
{
    gAemsPlugInsRegistered = 0;
}

} // namespace Snd9
