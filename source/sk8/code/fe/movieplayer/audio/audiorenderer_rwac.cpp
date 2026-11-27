// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::movie::AudioRenderer_Rwac: movie audio played through the RenderWare audio core (packet player chain).

#include "audiorenderer_rwac.h"

#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "eathread/eathread.h"
#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/decoders/decpcm16little.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/plugins/dac.h"
#include "rw/audio/core/plugins/gainfader.h"
#include "rw/audio/core/plugins/rechannel.h"
#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/submix.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"
#include "rwmovie/renderable.h"

#include <string.h>

namespace rw {
namespace movie {

using namespace rw::audio::core;

/// Packet ring and plug-in chain of the movie voice.
enum
{
    kNumPackets = 32,          ///< Packets in the ring.
    kPacketsPerSecond = 16,    ///< Each packet holds 1/16 second of audio.
    kMaxDoneChecks = 250       ///< Times the destructor waits (1 ms) for the packet player to give a packet back.
};

/// Plug-in slots of the movie voice AudioRenderer_Rwac::Init creates, in chain order.
enum PlugInIndex
{
    PACKETPLAYER_INDEX = 0,
    RECHANNEL_INDEX = 1,
    RESAMPLE_INDEX = 2,
    GAINFADER_INDEX = 3,
    SEND_INDEX = 4,
    MAX_INDEX = 5,
};



// 0x83820A50
/**
  \brief Creates the audio core System, registers the plug-ins and decoder the movie audio needs, and builds the
         mastering voice (a "Master" sub mix into the DAC, 5.1); waits until the mixer runs.
  \return  True.
*/
bool AudioRenderer_Rwac::RWACInit(rw::audio::core::System *&pRwAudioCoreSystem, rw::audio::core::Voice *&pMasteringVoice, rw::audio::core::PlugIn *&pDac, EA::Allocator::ICoreAllocator *allocator)
{

    pRwAudioCoreSystem = System::CreateInstance(allocator, 0x20000);

    pRwAudioCoreSystem->Lock();







    PlugInRegistry *pPlugInRegistry = pRwAudioCoreSystem->GetPlugInRegistry();


    pRwAudioCoreSystem->RegisterStandardRunTime();
    pRwAudioCoreSystem->GetPlugInRegistry()->RegisterPlugInRunTime(GainFader::GetPlugInDescRunTime());
    pRwAudioCoreSystem->GetPlugInRegistry()->RegisterPlugInRunTime(PacketPlayer::GetPlugInDescRunTime());
    pRwAudioCoreSystem->GetDecoderRegistry()->RegisterDecoder(Pcm16LittleDec::GetDecoderDesc());









    // Mastering voice: a sub mix named "Master" feeding the DAC.
    PlugInDescRunTime *subMixHandle = pPlugInRegistry->GetPlugInHandle(SubMix::GUID);

    PlugInDescRunTime *dacHandle = pPlugInRegistry->GetPlugInHandle(Dac::GUID);
    SubMix::ConstructorParams subMixConstructorParams;
    subMixConstructorParams.pName = "Master";


    PlugInConfig masterPlugInConfig[2] =
    {
        { &subMixConstructorParams, subMixHandle, 6 },
        { NULL, dacHandle, 0 }
    };



    PlugIn **masterPlugInPtrs;
    pMasteringVoice = Voice::CreateInstance(255, 2, masterPlugInConfig, &masterPlugInPtrs, System::GetInstance());



    pDac = masterPlugInPtrs[1];


    Dac::SetModeParams setModeParams;
    memset(&setModeParams, 0, sizeof(setModeParams));
    setModeParams.mode = Dac::MODE_5POINT1;

    pDac->Event(Dac::EVENT_SETMODE, &setModeParams);



    pRwAudioCoreSystem->SetMasteringSubMix(masterPlugInPtrs[0]);


    pDac->Event(Dac::EVENT_START, NULL);
    // Wait until the mixer has run once (its time moves on).
    double startTime = pRwAudioCoreSystem->GetTime();


    while (pRwAudioCoreSystem->GetTime() == startTime)
    {
        pRwAudioCoreSystem->Unlock();
        EA::Thread::ThreadSleep(100);
        pRwAudioCoreSystem->Lock();
    }

    pRwAudioCoreSystem->Unlock();

    return true;
}




// 0x83820C70
/**
  \brief Releases the mastering voice and the audio core System made by RWACInit.
*/
void AudioRenderer_Rwac::RWACShutdown(rw::audio::core::System *pRwAudioCoreSystem, rw::audio::core::Voice *pMasteringVoice)
{
    pRwAudioCoreSystem->Lock();
    pMasteringVoice->Release();
    pRwAudioCoreSystem->Unlock();


    pRwAudioCoreSystem->Release();
}





// 0x83820CB8
/// \brief Makes an empty ring (the packets come from Init).
AudioRenderer_Rwac::PacketManager::PacketManager()
: mNumPackets(0), mNumPacketsInUse(0), mHead(0), mTail(0)
{
}
// 0x83820CF8
#line 154
AudioRenderer_Rwac::PacketManager::~PacketManager()
{
    EA_ASSERT(GetNumPacketsInUse() == 0);
}
// 0x83820D78
void AudioRenderer_Rwac::PacketManager::Init(EA::Allocator::ICoreAllocator *allocator, unsigned int numPackets, unsigned int numSamplesPerPacket, unsigned int numChannels)
{
    EA_ASSERT(allocator != NULL);
    EA_ASSERT(numPackets > 0);
    if (allocator != NULL)
    {
        mNumPackets = numPackets;

        mPackets = static_cast<rw::audio::core::Packet *>(allocator->Alloc(mNumPackets * sizeof(rw::audio::core::Packet), "PacketManager packets.", EA::Allocator::MEM_PERM));
        EA_ASSERT_MSG(mPackets != NULL, "Unable to allocate PacketManager packets.");
        mPackets = new (mPackets) rw::audio::core::Packet[numPackets];

        mNumSamplesPerPacket = numSamplesPerPacket;
        for (unsigned int i = 0; i < mNumPackets; ++i)
        {
            void *packetData = allocator->Alloc(mNumSamplesPerPacket * sizeof(short) * numChannels, "PacketManager packet data", EA::Allocator::MEM_PERM);  // 16-bit samples
            EA_ASSERT_MSG(packetData != NULL, "Unable to allocate PacketManager packet data.");
            mPackets[i].SetData(mNumSamplesPerPacket, packetData, NULL);
        }
    }
}
// 0x83821078
void AudioRenderer_Rwac::PacketManager::Shutdown(EA::Allocator::ICoreAllocator *allocator)
{
    if (mNumPackets > 0)
    {
        EA_ASSERT(allocator != NULL);
        EA_ASSERT(GetNumPacketsInUse() == 0);
        if (allocator != NULL)
        {
            for (unsigned int i = 0; i < mNumPackets; ++i)
                allocator->Free(mPackets[i].GetData(), 0);

            allocator->Free(mPackets, 0);
            mPackets = NULL;
            mNumPackets = 0;
        }
    }
}
// 0x83821208
unsigned int AudioRenderer_Rwac::PacketManager::GetNumPackets() const
{
    return mNumPackets;
}
// 0x83821218
unsigned int AudioRenderer_Rwac::PacketManager::GetNumPacketsInUse() const
{
    return mNumPacketsInUse;
}
// 0x83821228
rw::audio::core::Packet *AudioRenderer_Rwac::PacketManager::GetNextFreePacket()
{
    if (!IsFull())
        return PacketAt(mHead);
    return NULL;
}
// 0x83821278
rw::audio::core::Packet *AudioRenderer_Rwac::PacketManager::GetOldestPacket()
{
    if (!IsEmpty())
        return PacketAt(mTail);
    return NULL;
}
// 0x838212C8
void AudioRenderer_Rwac::PacketManager::ConsumeNextFreePacket()
{
    if (!IsFull())
    {
        if (++mHead >= GetNumPackets())
            mHead = 0;
        ++mNumPacketsInUse;
    }
}
// 0x83821350
void AudioRenderer_Rwac::PacketManager::ReleaseOldestPacket()
{
    if (!IsEmpty())
    {
        mPackets[mTail].SetData(mNumSamplesPerPacket, mPackets[mTail].GetData(), NULL);  // full size again for the next fill

        if (++mTail >= GetNumPackets())
            mTail = 0;
        --mNumPacketsInUse;
    }
}
// 0x83821420
bool AudioRenderer_Rwac::PacketManager::IsEmpty() const
{
    return mNumPacketsInUse == 0;
}
// 0x83821440
bool AudioRenderer_Rwac::PacketManager::IsFull() const
{
    return mNumPacketsInUse == GetNumPackets();
}
// 0x83821488
rw::audio::core::Packet *AudioRenderer_Rwac::PacketManager::PacketAt(unsigned int i)
{
    EA_ASSERT(i < GetNumPackets());
    return &mPackets[i];
}
// 0x83821520
/// \brief Makes the renderer on an audio core System (must not be NULL); Init builds the voice.
AudioRenderer_Rwac::AudioRenderer_Rwac(rw::audio::core::System *rwacSystem)
{


    EA_ASSERT_MSG(rwacSystem != NULL, "rw::audio::core::System* argument must not be NULL.\n");
    mRWACSystem = rwacSystem;

    mAllocator = NULL;
    mAudioDecodeCallbackFunc = NULL;
    mAudioDecodeCallbackFuncContext = NULL;
    mAudioFinishedCallbackFunc = NULL;
    mAudioFinishedCallbackFuncContext = NULL;
    mVolume = 1.0f;

    mVoice = NULL;
    mPacketPlayerPlugin = NULL;
    mGainFaderPlugin = NULL;
    mResamplePlugin = NULL;
}
// 0x83821660
AudioRenderer_Rwac::~AudioRenderer_Rwac()
{
    // Wait for the packet player to give every packet back (up to kMaxDoneChecks 1 ms waits per packet).
    unsigned int count = 0;
    while (!mPacketManager.IsEmpty())
    {
        PacketPlayer::IsPacketDoneParams doneParams;
        memset(&doneParams, 0, sizeof(doneParams));
        doneParams.packet = mPacketManager.GetOldestPacket();
        doneParams.isPacketDone = PacketPlayer::BOOLEAN_FALSE;


        mRWACSystem->Lock();
        mPacketPlayerPlugin->Event(PacketPlayer::EVENT_ISPACKETDONE, &doneParams);
        mRWACSystem->Unlock();
        if (doneParams.isPacketDone == PacketPlayer::BOOLEAN_TRUE)
        {
            mPacketManager.ReleaseOldestPacket();
            count = 0;
        }
        else
        {
            EA::Thread::ThreadSleep(1);
            count++;

            if (count == kMaxDoneChecks)
                break;
        }
    }

    mPacketManager.Shutdown(mAllocator);
}
// 0x838217A0
/// \brief Allocates the packet ring and builds the movie voice's plug-in chain.
void AudioRenderer_Rwac::Init(EA::Allocator::ICoreAllocator *allocator, unsigned int samplesPerSecond, unsigned int numChannels)
{
    mAllocator = allocator;
    mSamplesPerSecond = samplesPerSecond;
    mNumChannels = numChannels;

    mPacketManager.Init(allocator, kNumPackets, samplesPerSecond / kPacketsPerSecond, numChannels);









    // The movie voice: packet player -> rechannel -> resample (pause/unpause pitch) -> gain fader (volume) -> send
    // into the mastering sub mix.
    mRWACSystem->Lock();


    PlugInRegistry *plugInRegistry = mRWACSystem->GetPlugInRegistry();

    PlugInConfig plugInChain[MAX_INDEX];
    plugInChain[PACKETPLAYER_INDEX].plugInHandle = plugInRegistry->RegisterPlugInRunTime(PacketPlayer::GetPlugInDescRunTime());
    plugInChain[PACKETPLAYER_INDEX].pConstructorParams = NULL;
    plugInChain[PACKETPLAYER_INDEX].outputChannels = static_cast<unsigned char>(numChannels);


    plugInChain[RECHANNEL_INDEX].plugInHandle = plugInRegistry->GetPlugInHandle(Rechannel::GUID);
    plugInChain[RECHANNEL_INDEX].pConstructorParams = NULL;
    plugInChain[RECHANNEL_INDEX].outputChannels = static_cast<unsigned char>(numChannels);


    plugInChain[RESAMPLE_INDEX].plugInHandle = plugInRegistry->GetPlugInHandle(Resample::GUID);
    plugInChain[RESAMPLE_INDEX].pConstructorParams = NULL;
    plugInChain[RESAMPLE_INDEX].outputChannels = static_cast<unsigned char>(numChannels);

    plugInChain[GAINFADER_INDEX].plugInHandle = plugInRegistry->GetPlugInHandle(GainFader::GUID);
    plugInChain[GAINFADER_INDEX].pConstructorParams = NULL;
    plugInChain[GAINFADER_INDEX].outputChannels = static_cast<unsigned char>(numChannels);


    plugInChain[SEND_INDEX].plugInHandle = plugInRegistry->GetPlugInHandle(Send::GUID);
    plugInChain[SEND_INDEX].pConstructorParams = NULL;
    plugInChain[SEND_INDEX].outputChannels = static_cast<unsigned char>(numChannels);



    PlugIn **plugInPtrs;
    mVoice = Voice::CreateInstance(0, MAX_INDEX, plugInChain, &plugInPtrs, System::GetInstance());


    Send::ConnectByPointerParams connectByPointerParams;
    memset(&connectByPointerParams, 0, sizeof(connectByPointerParams));
    connectByPointerParams.pSubMix = mRWACSystem->GetMasteringSubMix();
    plugInPtrs[SEND_INDEX]->Event(Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);

    mResamplePlugin = plugInPtrs[RESAMPLE_INDEX];
    mPacketPlayerPlugin = plugInPtrs[PACKETPLAYER_INDEX];
    mGainFaderPlugin = plugInPtrs[GAINFADER_INDEX];

    mRWACSystem->Unlock();
}

// 0x83821990

float AudioRenderer_Rwac::GetRenderingDelay()
{

    return 0.0f;
}

// 0x838219A8
/// \brief The packet player's play position in milliseconds; -1 before Init.

float AudioRenderer_Rwac::GetRenderingPosition()
{

    if (mPacketPlayerPlugin != NULL)
    {
        double timePlayed;
        mRWACSystem->Lock();
        mPacketPlayerPlugin->GetAttribute(PacketPlayer::ATTRIBUTE_GETTIMEPLAYED, &timePlayed);
        mRWACSystem->Unlock();
        return static_cast<float>(timePlayed) * 1000.0f;
    }
    return -1.0f;
}

// 0x83821A30
void AudioRenderer_Rwac::SetAudioDecodeCallback(void (*audioDecodeCallbackFunc)(AudioRenderable **, IAudioDecoder *), IAudioDecoder *pContext)
{
    mAudioDecodeCallbackFunc = audioDecodeCallbackFunc;
    mAudioDecodeCallbackFuncContext = pContext;
}

// 0x83821A58


void AudioRenderer_Rwac::SetAudioFinishedCallback(void (*audioFinishedCallbackFunc)(void *), void *pContext)
{
    mAudioFinishedCallbackFunc = audioFinishedCallbackFunc;
    mAudioFinishedCallbackFuncContext = pContext;
}
// 0x83821A80
/// \brief Sets the volume (0 to 1) and fades the gain fader to it over 20 ms.
void AudioRenderer_Rwac::SetVolume(float volume)
{

    EA_ASSERT_MSG(volume>=0.0f, "AudioRenderer_Rwac::SetVolume: Volume must be >= 0.0\n");
    EA_ASSERT_MSG(volume<=1.0f, "AudioRenderer_Rwac::SetVolume: Volume must be <= 1.0\n");

    if (mGainFaderPlugin == NULL)
    {
        return;
    }

    mVolume = volume;

    GainFader::StartFadeParams startFadeParams;
    memset(&startFadeParams, 0, sizeof(startFadeParams));
    startFadeParams.startTime = 0.0;
    startFadeParams.fadeTime = 0.02f;
    startFadeParams.endGain = mVolume;
    startFadeParams.fadeType = GainFader::FADETYPE_LINEARAMPLITUDE;

    mRWACSystem->Lock();
    mGainFaderPlugin->Event(GainFader::EVENT_STARTFADE, &startFadeParams);
    mRWACSystem->Unlock();
}

// 0x83821C00
float AudioRenderer_Rwac::GetVolume()
{

    return mVolume;
}
// 0x83821C10
/// \brief Hooks RwacTimerClient into the audio core's timer and starts the packet player (16-bit PCM).
void AudioRenderer_Rwac::Begin()
{


    mTimerClient.SetContext(this);
    mTimerClient.SetCallback(RwacTimerClient);

    mRWACSystem->Lock();
    mRWACSystem->AddTimerClient(&mTimerClient, TimerClient::STAGE_BEFORE_EVENTS);
    mRWACSystem->Unlock();

    PacketPlayer::PlayParams playParams;
    memset(&playParams, 0, sizeof(playParams));
    playParams.sampleRate = static_cast<float>(mSamplesPerSecond);
    playParams.numChannels = static_cast<float>(mNumChannels);
    playParams.sampleFormat = PacketPlayer::FORMAT_16BIT_INT_LE;

    mRWACSystem->Lock();
    mPacketPlayerPlugin->Event(PacketPlayer::EVENT_PLAY, &playParams);
    mRWACSystem->Unlock();
}
// 0x83821D10
/// \brief Stops the resampler (pitch 0) and fades the gain to 0 over 20 ms.
void AudioRenderer_Rwac::Pause()
{


    GainFader::StartFadeParams startFadeParams;
    memset(&startFadeParams, 0, sizeof(startFadeParams));
    startFadeParams.startTime = 0.0;
    startFadeParams.fadeTime = 0.02f;
    startFadeParams.endGain = 0.0f;
    startFadeParams.fadeType = GainFader::FADETYPE_LINEARAMPLITUDE;

    mRWACSystem->Lock();
    mResamplePlugin->SetAttribute(Resample::ATTRIBUTE_SETPITCH, 0.0f);
    mGainFaderPlugin->Event(GainFader::EVENT_STARTFADE, &startFadeParams);
    mRWACSystem->Unlock();
}
// 0x83821DC8
/// \brief Restarts the resampler (pitch 1) and fades the gain back to the volume over 20 ms.
void AudioRenderer_Rwac::UnPause()
{


    GainFader::StartFadeParams startFadeParams;
    memset(&startFadeParams, 0, sizeof(startFadeParams));
    startFadeParams.startTime = 0.0;
    startFadeParams.fadeTime = 0.02f;
    startFadeParams.endGain = mVolume;
    startFadeParams.fadeType = GainFader::FADETYPE_LINEARAMPLITUDE;

    mRWACSystem->Lock();
    mResamplePlugin->SetAttribute(Resample::ATTRIBUTE_SETPITCH, 1.0f);
    mGainFaderPlugin->Event(GainFader::EVENT_STARTFADE, &startFadeParams);
    mRWACSystem->Unlock();
}
// 0x83821E80
/// \brief Takes RwacTimerClient off the audio core's timer and stops the packet player.
void AudioRenderer_Rwac::Stop()
{


    mRWACSystem->Lock();
    mRWACSystem->RemoveTimerClient(&mTimerClient);
    mRWACSystem->Unlock();

    mRWACSystem->Lock();
    mPacketPlayerPlugin->Event(PacketPlayer::EVENT_STOP, NULL);
    mRWACSystem->Unlock();
}
// 0x83821EF8
void AudioRenderer_Rwac::RwacTimerClient(void *pContext, float timeToNextCall)
{
    // Audio core timer callback (pContext is the renderer): takes back the packets the packet player has
    // finished, then has the decoder fill the next free packet and submits it.
    AudioRenderer_Rwac *pThis = static_cast<AudioRenderer_Rwac *>(pContext);

    if (pThis->mAudioDecodeCallbackFunc != NULL)
    {
        // Release the packets that have been played.
        rw::audio::core::Packet *packet = pThis->mPacketManager.GetOldestPacket();
        while (packet != NULL)
        {
            PacketPlayer::IsPacketDoneParams doneParams;
            memset(&doneParams, 0, sizeof(doneParams));
            doneParams.packet = packet;
            doneParams.isPacketDone = PacketPlayer::BOOLEAN_FALSE;


            pThis->mPacketPlayerPlugin->Event(PacketPlayer::EVENT_ISPACKETDONE, &doneParams);
            if (doneParams.isPacketDone == PacketPlayer::BOOLEAN_TRUE)
            {
                pThis->mPacketManager.ReleaseOldestPacket();
                packet = pThis->mPacketManager.GetOldestPacket();
            }
            else
                break;
        }

        // Decode into the next free packet and submit it.
        packet = pThis->mPacketManager.GetNextFreePacket();
        if (packet != NULL)
        {
            AudioRenderable audioRenderable;

            audioRenderable.SetFormat(AudioRenderable::AUDIOFORMAT_PCM16);
            audioRenderable.SetData(static_cast<unsigned char *>(packet->GetData()));
            audioRenderable.SetNumSamples(packet->GetNumSamples());
            audioRenderable.SetSize(0);

            if (pThis->mAudioDecodeCallbackFunc != NULL)
            {

                AudioRenderable *audioRenderablePtr = &audioRenderable;
                pThis->mAudioDecodeCallbackFunc(&audioRenderablePtr, pThis->mAudioDecodeCallbackFuncContext);

                EA_ASSERT_MSG(audioRenderablePtr == &audioRenderable, "When used with RWAC renderer, audio decoders must not change renderable pointer.");

                if (audioRenderablePtr->GetNumSamples() != 0)
                {
                    pThis->mPacketManager.ConsumeNextFreePacket();

                    // The packet's size is the number of samples decoded.
                    packet->SetData(audioRenderablePtr->GetNumSamples(), packet->GetData(), NULL);

                    PacketPlayer::SubmitParams submitParams;
                    memset(&submitParams, 0, sizeof(submitParams));
                    submitParams.packet = packet;


                    pThis->mPacketPlayerPlugin->Event(PacketPlayer::EVENT_SUBMIT, &submitParams);
                }
            }
        }
    }
}

} // namespace movie
} // namespace rw
