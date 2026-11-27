// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::SkateSamplePlayer and SkateSamplePlayerFactory: the AEMS sample player on the rw audio core.
#include "sk8sampleplayerfactory.h"
#include "audiocore.h"
#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/voice.h"
#include "rw/audio/core/decoders/decxas.h"
#include "rw/audio/core/decoders/decxas1.h"
#include "rw/audio/core/plugins/gain.h"
#include "rw/audio/core/plugins/highpassiir2.h"
#include "rw/audio/core/plugins/lowpassiir2.h"
#include "rw/audio/core/plugins/pan2d.h"
#include "rw/audio/core/plugins/rechannel.h"
#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/plugins/route.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/sndplayer1.h"
#include "rw/audio/core/plugins/submix.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"

/// AEMS volume, level and depth inputs run from 0 to 32767.
#define AEMS_INPUT_SCALE (1.0f / 32767.0f)
/// The AEMS pitch input is a 4.12 fixed-point ratio.
#define AEMS_PITCH_SCALE (1.0f / 4096.0f)
/// AEMS azimuths are 16-bit fractions of a turn; Pan2D takes degrees.
#define AEMS_AZIMUTH_TO_DEGREES (360.0f / 65536.0f)
/// AEMS sample priorities are percentages.
#define AEMS_PRIORITY_SCALE 0.01f
/// Most plug-ins a sample player's main voice can hold.
#define MAINVOICE_MAX_INDEX 14

namespace Sk8 {
namespace Audio {

#line 11
SkateSamplePlayerFactory gSkateSamplePlayerFactory;

rw::audio::core::PlugInConfig gAemsSubMixPlugInConfig[3];

} // namespace Audio
} // namespace Sk8

// The plug-in types and decoders the sample players use, registered by the first CreateInstance.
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

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;

const unsigned char SkateSamplePlayer::MAX_SAMPLE_CHANNELS = 6;

/// Plug-ins of a sample player's main voice: the fixed chain first, then (from kMainFirstOptional on) the reverb
/// send, the gain, and either a route per channel or the flange send, the panner and the dry send.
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

/// Player inputs the game's AEMS patches add after the standard ones: a skater type that turns the flange on,
/// the flange depth and the flange patch.
enum
{
    kSkaterInputCount = 10,
    kSkaterTypeInput = 7,
    kFlangeDepthInput = 8,
    kFlangePatchInput = 9,
    kFlangedSkaterType = 1,
    PLAYER_INPUT_FLANGEDEPTH = Snd9::IAemsSamplePlayer::PLAYER_INPUT_USER_FIRST + 1
};

/**
  \brief Builds a player with no voice: unity pitch, volume and dry level, no wet level, no request.
*/
// 0x828C74C8
#line 55
SkateSamplePlayer::SkateSamplePlayer()
: mpVoice(NULL), mpSndPlayer(NULL), mpResample(NULL), mpHighPass(NULL), mpLowPass(NULL), mpSendWet(NULL), mpGain(NULL), mPitch(1.0f), mVol(1.0f), mDryLevel(1.0f), mWetLevel(0.0f), mRequestHandle(-1.0f), mSampleLength(0.0),
  mPauseState(PAUSESTATE_UNPAUSED), mNumChannels(0), mNumPannerVoices(0)
{
    for (int i = 0; i < 5; ++i) { mpPannerVoice[i] = NULL; }
    for (int i = 0; i < 5; ++i) { mpPan2D[i] = NULL; }
}

/**
  \brief Releases the main voice and the panner voices and frees the player.
*/
// 0x828D1C38
#line 63
void SkateSamplePlayer::Release()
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
  \brief Sets one of the player's inputs.
  \param inputSelector  The input: pitch, volume, wet and dry levels, low- and high-pass cut-offs or the flange depth.
  \param value          The AEMS value (volume and levels 0 to 32767, pitch 4.12 fixed point, cut-offs in Hz).
*/
// 0x828C75A8
#line 87
void SkateSamplePlayer::SetInput(Snd9::IAemsSamplePlayer::InputSelector inputSelector, int value)
{
    XCORE_ASSERT(mPauseState == PAUSESTATE_UNPAUSED);

    switch (inputSelector)
    {
        case PLAYER_INPUT_PITCHMULT:
            // mPitch keeps the unity pitch Unpause restores.

            mpResample->SetAttribute(rw::audio::core::Resample::ATTRIBUTE_SETPITCH, (float)value * AEMS_PITCH_SCALE);
            break;

        // PLAYER_INPUT_TIMEMULT and PLAYER_INPUT_ELEVATION are not supported.







        case PLAYER_INPUT_VOL:
            mVol = (float)value * AEMS_INPUT_SCALE;

            if (mpGain != NULL)
                mpGain->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, mDryLevel * mVol);

            if (mpSendWet != NULL)
                mpSendWet->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, mWetLevel * mVol);
            break;

        case PLAYER_INPUT_AZIMUTH:
            // SetAzimuth sets the azimuth.



            XCORE_ASSERT(false);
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
            // The game's user input: the depth of the flange send (CreateInstance creates the send only for a
            // flanged skater type).








            if (inputSelector == PLAYER_INPUT_FLANGEDEPTH)
            {
                mFlangeDepth = (float)value * AEMS_INPUT_SCALE;
                if (mpSendFlange != NULL)
                    mpSendFlange->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, mFlangeDepth);
            }
            break;
    }

}

/**
  \brief Pans the panner voices: each channel's azimuth from the legacy table for the sample's channel count,
         turned by the sample's azimuth.
  \param azimuth          The sample's azimuth (16-bit fraction of a turn).
  \param pLegacyAzimuths  Channel azimuths per channel count (row numChannels - 1).
*/
// 0x828C78C0
#line 173
void SkateSamplePlayer::SetAzimuth(int azimuth, const int (*pLegacyAzimuths)[6][6])
{
    XCORE_ASSERT(mPauseState == PAUSESTATE_UNPAUSED);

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
// 0x828C79B0
#line 188
void SkateSamplePlayer::GetOutputs(int numOutputs, int *pValues)
{
    XCORE_ASSERT(mPauseState == PAUSESTATE_UNPAUSED);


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
    XCORE_ASSERT(currentRequest <= mRequestHandle);

    if (currentRequest < mRequestHandle)
    {
        // Our request has not started yet.





        pValues[PLAYER_OUTPUT_CURRENTTIME] = 0;
        pValues[PLAYER_OUTPUT_REMAININGTIME] = (int)(mSampleLength * 1000.0);
    }
    else
    {
        double currentPosition;
        double sampleLength;
        mpSndPlayer->GetAttribute(rw::audio::core::SndPlayer1::ATTRIBUTE_GETSAMPLEPOSITION, &currentPosition);

        mpSndPlayer->GetAttribute(rw::audio::core::SndPlayer1::ATTRIBUTE_GETSAMPLELENGTH, &sampleLength);

        pValues[PLAYER_OUTPUT_CURRENTTIME] = (int)(currentPosition * 1000.0);
        pValues[PLAYER_OUTPUT_REMAININGTIME] = (int)((mSampleLength - currentPosition) * 1000.0);
    }


}

/**
  \brief Pauses the player: gain, wet send and pitch to 0.
*/
// 0x828C7B88
#line 254
void SkateSamplePlayer::Pause()
{
    XCORE_ASSERT(mPauseState == PAUSESTATE_UNPAUSED);

    mpGain->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, 0.0f);

    if (mpSendWet != NULL)
        mpSendWet->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 0.0f);

    mpResample->SetAttribute(rw::audio::core::Resample::ATTRIBUTE_SETPITCH, 0.0f);

    mPauseState = PAUSESTATE_PAUSED;
}

/**
  \brief Resumes a paused player: gain and wet send from the levels and the volume, pitch from mPitch.
*/
// 0x828C7C50
#line 269
void SkateSamplePlayer::Unpause()
{
    XCORE_ASSERT(mPauseState == PAUSESTATE_PAUSED);

    mpGain->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, mDryLevel * mVol);

    if (mpSendWet != NULL)
    {

        mpSendWet->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, mWetLevel * mVol);
    }

    mpResample->SetAttribute(rw::audio::core::Resample::ATTRIBUTE_SETPITCH, mPitch);

    mPauseState = PAUSESTATE_UNPAUSED;
}

/**
  \brief Creates the player of an AEMS sample: registers the plug-ins on the first call, then builds the main
         voice (sample player, rechannel, resampler, high- and low-pass filters, reverb send, gain) and its output:
         for a mono sample a panner and a dry send (and the flange send of a flanged skater), for more channels a
         route per channel into a panner voice of its own (the LFE channel of a 5.1 sample goes straight to the
         dry sub-mix), and starts the sample.
  \param pRamSample        The sample's header (and data, for a RAM sample).
  \param samplePriority    The voice priority in percent.
  \param pSampleAzimuths   The azimuth of each channel.
  \param pStreamFilePath   The stream file of a streamed sample, else NULL.
  \param streamFileOffset  The sample's offset in the stream file.
  \param inputs            The player inputs of the sample's patch (the game's skater inputs, when present).
  \return                  The player, NULL when a voice could not be created.
*/
// 0x828E12F0
#line 297
Snd9::IAemsSamplePlayer *SkateSamplePlayerFactory::CreateInstance(void *pRamSample, int samplePriority, const int *pSampleAzimuths, const char *pStreamFilePath, int streamFileOffset, const Snd9::AemsPlayerInputAccessor *inputs)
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
        // Registered once, by the first player (until SkateSamplePlayerFactory::Release).
        pSystem->Lock();


        gpPlugInRegistry = pSystem->GetPlugInRegistry();
        XCORE_ASSERT(gpPlugInRegistry);

        // Without a dry sub-mix of its own AEMS mixes into the mastering voice.

        if (Snd9::Aems::GetDrySubMix() == NULL)
        {
            Snd9::Aems::SetDrySubMix(pSystem->GetMasteringSubMix());
            XCORE_ASSERT(Snd9::Aems::GetDrySubMix());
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

    SkateSamplePlayer *pThis;
    pSystem->New2(&pThis, "rw::audio::core::Snd9::Aems::SamplePlayer");

    if (pThis == NULL)
        return NULL;

    pThis = new (pThis) SkateSamplePlayer();
    if (inputs->GetNumInputs() == kSkaterInputCount)
    {
        pThis->mSkaterType = inputs->GetValue(kSkaterTypeInput);
    }
    else
    {
        pThis->mSkaterType = 0;
    }

    if (pThis->mSkaterType == kFlangedSkaterType)
    {
        // A flanged skater sends to the flange the patch selects, at the depth of the flange input.























        pThis->mSkaterType = inputs->GetValue(kSkaterTypeInput);
        pThis->mFlangeDepth = (float)inputs->GetValue(kFlangeDepthInput) * AEMS_INPUT_SCALE;
        pThis->mPatchID = inputs->GetValue(kFlangePatchInput);
        pThis->mpFlangeSubMix = AudioCoreSingleton::Get().GetFlangeSubMix(pThis->mPatchID);
    }
    else
    {
        pThis->mFlangeDepth = 0.0f;
        pThis->mSkaterType = 0;
        pThis->mpSendFlange = NULL;
        pThis->mPatchID = 0;
        pThis->mpFlangeSubMix = NULL;
    }


    rw::audio::core::SndPlayer1::FileInfo fileInfo;

    rw::audio::core::SndPlayer1::GetFileInfo(pRamSample, &fileInfo);
    pThis->mNumChannels = fileInfo.numChannels;

    pThis->mSampleLength = (double)fileInfo.numSamples / (double)fileInfo.sampleRate;

    XCORE_ASSERT(pThis->mNumChannels >= 1 && pThis->mNumChannels <= 6);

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

    // The reverb send, when the audio core has the environment reverb.
    if (AudioCoreSingleton::Get().GetReverbSubMix() != NULL)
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
    int sendFlangeIndex = -1;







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

            XCORE_ASSERT(plugInIndex <= MAINVOICE_MAX_INDEX);
        }
    }
    else
    {
        // A mono sample pans in its main voice: the flange send (of a flanged skater's patch), the panner and
        // the dry send.
        if (pThis->mPatchID != 0)
        {
            sendFlangeIndex = plugInIndex;
            mainPlugInConfig[plugInIndex].plugInHandle = gSendHandle;

            mainPlugInConfig[plugInIndex].pConstructorParams = NULL;
            mainPlugInConfig[plugInIndex].outputChannels = pThis->mNumChannels;
            ++plugInIndex;
        }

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

        XCORE_ASSERT(plugInIndex <= MAINVOICE_MAX_INDEX);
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
    pThis->mpSndPlayer->Event(rw::audio::core::SndPlayer1::EVENT_PLAY, &playParams);









    pThis->mRequestHandle = playParams.requestHandle;

    // The flange send starts silent (SetInput sets its depth). The binary connects it whenever the flange
    // sub-mix is set, while the config above adds it only to a mono sample with a patch: a flanged sample of
    // more channels reads mainPlugInPtrs[-1].

    if (pThis->mpFlangeSubMix != NULL)
    {
        rw::audio::core::Send::ConnectByPointerParams connectByPointerParams;
        connectByPointerParams.pSubMix = pThis->mpFlangeSubMix;
        pThis->mpSendFlange = mainPlugInPtrs[sendFlangeIndex];
        pThis->mpSendFlange->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
        pThis->mpSendFlange->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 0.0f);













    }
    else
    {
        pThis->mpSendFlange = NULL;
    }

    // The reverb send starts silent too (SetInput's PLAYER_INPUT_FXWET0 sets it).






    if (AudioCoreSingleton::Get().GetReverbSubMix() != NULL)
    {
        pThis->mpSendWet = mainPlugInPtrs[sendWetIndex];
        rw::audio::core::Send::ConnectByPointerParams connectByPointerParams;
        connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetReverbSubMix();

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


        XCORE_ASSERT(Snd9::Aems::GetDrySubMix());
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
            XCORE_ASSERT(Snd9::Aems::GetDrySubMix());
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
        XCORE_ASSERT(Snd9::Aems::GetDrySubMix());
        connectByPointerParams.pSubMix = Snd9::Aems::GetDrySubMix();

        pSendDry[0]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    }

    return pThis;

abort:
    // A voice could not be created: free the player with the voices it has.
    pThis->Release();

    // Release freed the player itself (System::Delete), so the sample
    // plays nothing.

    return NULL;
}

/**
  \brief Forgets the plug-in registration, so the next CreateInstance registers the plug-ins again (the audio core
         shut down: AudioCore::ShutDownAudioCore).
*/
// 0x828C7D18
#line 836
void SkateSamplePlayerFactory::Release()
{
    gAemsPlugInsRegistered = 0;
}

} // namespace Audio
} // namespace Sk8
