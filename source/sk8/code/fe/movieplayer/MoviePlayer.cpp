// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MoviePlayer: the game's movie player on top of rwmovie (VP6 video, Snd9 or RWAC audio, RwTexture renderer).

#include "MoviePlayer.hpp"

#include "videorenderer_rwtexture.hpp"
#include "fe/movieplayer/audio/audiorenderer_rwac.h"
#include "fe/movieplayer/audio/audiorenderer_rwaudio.h"
#include "job/jobmanager.h"
#include "rw/audio/core/system.h"
#include "rw/core/debug/debug.h"
#include "rw/core/stdc/string.h"
#include "rwmovie/decoders/audiodecoder_flvimaadpcm.h"
#include "rwmovie/decoders/audiodecoder_msimaadpcm.h"
#include "rwmovie/decoders/audiodecoder_pcm.h"
#include "rwmovie/decoders/audiodecoder_snd9.h"
#include "rwmovie/decoders/videodecoder_vp6.h"
#include "rwmovie/movieplayer.h"
#include "rwmovie/utils/aviutils.h"
#include "rwmovie/utils/eachunkutils.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/print.h"
#include <string.h>

// Network streaming (Settings::mIsNetworkFile): read block size and buffering thresholds.
static cVarFloatRef kNetworkMaxBufferSeconds("Movie", "kNetworkMaxBufferSeconds", "Threshold of seconds of video to buffer up to", 5.0f, 0.0f, 15.0f, NULL);
static cVarFloatRef kNetworkMinBufferSeconds("Movie", "kNetworkMinBufferSeconds", "Threshold of seconds of video to kick off full buffer", 0.2f, 0.0f, 15.0f, NULL);
static cVarIntRef kNetworkBlockSize("Movie", "kNetworkBlockSize", "Network Block Size (KB)", 32, 1, 500, NULL);

// 0x838227B0
/// \brief Makes an idle player; Init creates the rwmovie objects.


MoviePlayer::MoviePlayer() : mStatus(eMOVIEPLAYER_NONE), mTimeSinceLastFrame(5)
{

    mRenderDepth = 0.0f;

    mNextCall = NextCall_UPDATE;



}

// 0x83822828
MoviePlayer::~MoviePlayer()
{


    if (mRWMoviePlayer != NULL)
    {
        mRWMoviePlayer->Shutdown();
    }

    if (mRWVideoDecoder != NULL)
    {
        delete mRWVideoDecoder;
        mRWVideoDecoder = NULL;
    }

    if (mRWVideoRenderer != NULL)
    {
        delete mRWVideoRenderer;
        mRWVideoRenderer = NULL;
    }

    if (mRWAudioDecoder != NULL)
    {
        delete mRWAudioDecoder;
        mRWAudioDecoder = NULL;
    }

    if (mRWAudioRenderer != NULL)
    {
        delete mRWAudioRenderer;
        mRWAudioRenderer = NULL;
    }

    if (mRWMoviePlayer != NULL)
    {
        delete mRWMoviePlayer;
        mRWMoviePlayer = NULL;
    }

    if (mRWRenderableOperations != NULL)
    {
        delete mRWRenderableOperations;
        mRWRenderableOperations = NULL;
    }









}

// 0x83822AE8
void MoviePlayer::Init(MoviePlayer::Settings &settings)
{
    mSettings = settings;
    // File name: "data\<name>.vp6" for EA chunk files, "data\<name>" for the others; network files keep theirs.

    if (!mSettings.mIsNetworkFile)
    {
        if (mSettings.mType == eMOVIEPLAYER_TYPE_EACHUNK_VP6)
        {
            rw::core::stdc::Sprintf(mSettings.mFileName, "data\\%s.vp6", settings.mFileName);
        }
        else
        {
            rw::core::stdc::Sprintf(mSettings.mFileName, "data\\%s", settings.mFileName);
        }
    }
    XCORE_PRINT("Default", "MoviePlayer::Init filename = %s\n", mSettings.mFileName);





    rw::IResourceAllocator &resourceAllocator = mMoviePlayerAllocator;


    // The rwmovie player: VP6 video on the job scheduler, Snd9 audio for EA chunk files or MS IMA ADPCM for AVI,
    // rendered through RWAC for FLV and AVI, else through RWAudio.
    mRWMoviePlayer = new (kMemCategory_MoviePlayer, "MoviePlayer", EA::Allocator::MEM_PERM) rw::movie::MoviePlayer(&mMoviePlayerAllocator);



    mRWVideoDecoder = new (kMemCategory_MoviePlayer, "MoviePlayer", EA::Allocator::MEM_PERM) rw::movie::VideoDecoder_Vp6(
        rw::movie::VideoRenderable::VIDEOFORMAT_YV12,
        rw::movie::VP6_DEC_USE_JOBS,
        &SingletonHolder<Sk8::Job::cJobManager, DynamicMemorySingletonTypeTraits<Sk8::Job::cJobManager> >::Get().GetJobScheduler(),
        EA::Jobs::JOB_AFFINITY_ANY);







    mRWMoviePlayer->SetVideoDecoder(mRWVideoDecoder);
    mRWMoviePlayer->SetNumVideoRenderables(4);

    mRWVideoRenderer = new (kMemCategory_MoviePlayer, "MoviePlayer", EA::Allocator::MEM_PERM) VideoRenderer_RwTexture(settings.mFullScreen, settings.mFlipVideo);
    mRWMoviePlayer->SetVideoRenderer(mRWVideoRenderer);



    if (mSettings.mType == eMOVIEPLAYER_TYPE_EACHUNK_VP6)
    {
        mRWAudioDecoder = new (kMemCategory_MoviePlayer, "MoviePlayer", EA::Allocator::MEM_PERM) rw::movie::AudioDecoder_Snd9(&resourceAllocator);
    }






    else if (mSettings.mType == eMOVIEPLAYER_TYPE_AVI_VP6FLIPPED)
    {
        mRWAudioDecoder = new (kMemCategory_MoviePlayer, "MoviePlayer", EA::Allocator::MEM_PERM) rw::movie::AudioDecoder_MsImaAdpcm;
    }

    mRWMoviePlayer->SetAudioDecoder(mRWAudioDecoder);


    if (mSettings.mType == eMOVIEPLAYER_TYPE_FLV_VP6 || mSettings.mType == eMOVIEPLAYER_TYPE_AVI_VP6FLIPPED)
        mRWAudioRenderer = new (kMemCategory_MoviePlayer, "MoviePlayer", EA::Allocator::MEM_PERM) rw::movie::AudioRenderer_Rwac(rw::audio::core::System::GetInstance());
    else
        mRWAudioRenderer = new (kMemCategory_MoviePlayer, "MoviePlayer", EA::Allocator::MEM_PERM) rw::movie::AudioRenderer_RWAudio;
    mRWMoviePlayer->SetAudioRenderer(mRWAudioRenderer);





    mRWRenderableOperations = new (kMemCategory_MoviePlayer, "MoviePlayer", EA::Allocator::MEM_PERM) VideoRenderableOperations_RwTexture;
    mRWMoviePlayer->SetVideoRenderableOperations(mRWRenderableOperations);

    mRWVideoRenderer->SetPositionX(settings.mPositionX);
    mRWVideoRenderer->SetPositionY(settings.mPositionY);



    ResetTimer();
    HandleFatalError();
}

// 0x83822FD0

void MoviePlayer::ResetTimer()
{
    mMoviePaused = false;
    mMilliseconds = 0;
}

// 0x83822FF0
bool MoviePlayer::IsBuffering()
{
    if (mRWMoviePlayer != NULL)
    {
        return mRWMoviePlayer->GetState() == rw::movie::MoviePlayer::STATE_FILESOPENED;
    }
    return false;
}

// 0x83823048
bool MoviePlayer::IsBufferFilling()
{
    if (mRWMoviePlayer != NULL)
    {
        if (mRWMoviePlayer->IsBufferFilling())
        {
            // Only once no frame has come for a quarter second.
            return mTimeSinceLastFrame.GetElapsedTimeFloat() > 0.25f;
        }
    }
    return false;
}

// 0x838230D8
/// \brief Sets the stream parser for the movie type, opens the file (network files with the kNetwork* sizes), prepares.

void MoviePlayer::Play()
{




    HandleFatalError();







    if (mSettings.mType == eMOVIEPLAYER_TYPE_EACHUNK_VP6)
    {

        mRWMoviePlayer->SetStreamerParseFunc(rw::movie::EAChunkUtils::EAChunkStreamerParseFunc);


        mRWMoviePlayer->SetStreamerVideoFilterFunc(rw::movie::EAChunkUtils::EAChunkStreamerVideoFilterFunc);
        mRWMoviePlayer->SetStreamerAudioFilterFunc(rw::movie::EAChunkUtils::EAChunkStreamerAudioFilterFunc);
    }











    else if (mSettings.mType == eMOVIEPLAYER_TYPE_AVI_VP6FLIPPED)
    {

        mRWMoviePlayer->SetStreamerParseFunc(rw::movie::AVIUtils::AVIStreamerParseFunc);


        mRWMoviePlayer->SetStreamerVideoFilterFunc(rw::movie::AVIUtils::AVIStreamerVideoFilterFunc);
        mRWMoviePlayer->SetStreamerAudioFilterFunc(rw::movie::AVIUtils::AVIStreamerAudioFilterFunc);
    }


    if (mRWMoviePlayer->SetVideoFile(mSettings.mFileName, 0, 0) == 0)
    {

        int readBlockSize = 0;
        int bufferingMaxSize = 0;
        int bufferingMinSize = 0;
        if (mSettings.mIsNetworkFile)
        {
            // Seconds of video at 200 KB per second.
            bufferingMaxSize = static_cast<int>(kNetworkMaxBufferSeconds * 200.0f * 1024.0f);
            bufferingMinSize = static_cast<int>(kNetworkMinBufferSeconds * 200.0f * 1024.0f);
            readBlockSize = kNetworkBlockSize * 1024;
        }








        mRWMoviePlayer->OpenFiles(rw::movie::MoviePlayer::MOVIE_STREAM_BUFFER_SIZE, rw::movie::MoviePlayer::MOVIE_GREEDY_THRESHOLD, readBlockSize, bufferingMinSize, bufferingMaxSize);





        mRWMoviePlayer->PreparePlayer(!mSettings.mIsNetworkFile);


        mStatus = eMOVIEPLAYER_PLAYING;

        mTimeSinceLastFrame.Restart();
    }
    else
    {
        mStatus = eMOVIEPLAYER_ERROR;
    }








}

// 0x838232E0
void MoviePlayer::Stop()
{
    mStatus = eMOVIEPLAYER_INTERRUPTED;
    ResetTimer();




}

// 0x83823318
void MoviePlayer::Pause()
{

    if (mRWMoviePlayer != NULL)
    {
        mRWMoviePlayer->Pause();
        mMoviePaused = true;
    }

}

// 0x83823360
void MoviePlayer::UnPause()
{

    if (mRWMoviePlayer != NULL)
    {
        mRWMoviePlayer->UnPause();
        mMoviePaused = false;
    }

}

// 0x838233A8
char *const MoviePlayer::GetMovieFilename()
{
    return mSettings.mFileName;
}

// 0x838233B8

void MoviePlayer::UpdateRunningTime(unsigned int deltaTime)
{
    if (!mMoviePaused)
    {
        mMilliseconds += deltaTime;
    }
}

// 0x838233F0
/// \brief Decodes ahead while playing (Update and Render must alternate) and counts the running time.
void MoviePlayer::Update(unsigned int deltaTime)
{

    if (mStatus != eMOVIEPLAYER_PLAYING)
    {
        return;
    }



    rwASSERTM((mNextCall == NextCall_UPDATE), ("You must stagger MoviePlayer::Update and MoviePlayer::Render calls"));
    mNextCall = NextCall_RENDER;









    if (IsBuffering())
    {

        mRWMoviePlayer->PreparePlayer(false);
    }

    if (!IsBuffering())
    {
        if (!mRWMoviePlayer->IsFinished())
        {

            int frame = mRWMoviePlayer->GetCurrentFrameNumber();
            mRWMoviePlayer->Decode();

            if (frame != mRWMoviePlayer->GetCurrentFrameNumber())
            {
                mTimeSinceLastFrame.Restart();
            }

            HandleFatalError();
        }
        else
        {
            mStatus = eMOVIEPLAYER_COMPLETED;
        }
    }



    if (mStatus != eMOVIEPLAYER_PLAYING)
    {
        ResetTimer();
    }
    else
    {
        UpdateRunningTime(deltaTime);
    }

    HandleFatalError();
}
// 0x83823580
/// \brief Shows the current frame at the settings' position while playing (Update and Render must alternate).
void MoviePlayer::Render()
{

    if (mStatus != eMOVIEPLAYER_PLAYING)
    {
        return;
    }


    rwASSERTM((mNextCall == NextCall_RENDER), ("You must stagger MoviePlayer::Update and MoviePlayer::Render calls"));
    mNextCall = NextCall_UPDATE;

    if (!mRWMoviePlayer->IsFinished() && !IsBuffering())
    {
        mRWVideoRenderer->SetPositionX(mSettings.mPositionX);
        mRWVideoRenderer->SetPositionY(mSettings.mPositionY);

        mRWMoviePlayer->Render();
    }



}
// 0x838236B8
/// \brief Does nothing in this build.
void MoviePlayer::HandleFatalError()
{


}

// 0x838236C0


void MoviePlayer::SetRenderDepth(float d)
{
    XCORE_ASSERT(d >= 0.0f && d <= 1.0f);
    mRWVideoRenderer->SetRenderDepth(d);
}

// 0x83823740

void MoviePlayer::SetVolume(float volume)
{
    mRWAudioRenderer->SetVolume(volume);
}

// Storage of rwmovie MoviePlayer's static constants (initialized in rwmovie/movieplayer.h; the map puts their
// symbols in fe_lib.obj).
const int rw::movie::MoviePlayer::MOVIE_STREAM_BUFFER_SIZE;
const int rw::movie::MoviePlayer::MOVIE_GREEDY_THRESHOLD;
const int rw::movie::MoviePlayer::MOVIE_READ_BLOCK_SIZE;
const int rw::movie::MoviePlayer::MOVIE_MIN_BUFFERING_SIZE;
const int rw::movie::MoviePlayer::MOVIE_MAX_BUFFERING_SIZE;
const int rw::movie::MoviePlayer::AUDIO_STREAM_BUFFER_SIZE;
const int rw::movie::MoviePlayer::AUDIO_GREEDY_THRESHOLD;
const int rw::movie::MoviePlayer::SUBTITLE_STREAM_BUFFER_SIZE;
const int rw::movie::MoviePlayer::SUBTITLE_GREEDY_THRESHOLD;
