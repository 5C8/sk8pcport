// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::AptMovieIntegration: plays the movies the front end's Apt screens ask for (local .avi/EA chunk files or
/// http streams) through the game's MoviePlayer, with play and stop requests queued for the render thread.

#include "aptmovieintegration.h"

#include "fe/movieplayer/MoviePlayer.hpp"
#include "net/nethttpfile.h"
#include "render/graphicsman.h"
#include "render/renderman.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"

#include <string.h>

// The #line directives put each assert and print on the line the binary passes as __LINE__.

/// Lower case of an ASCII letter (other characters unchanged); the file name checks use it.
#define APTMOVIE_TOLOWER(c) ((c) >= 'A' && (c) <= 'Z' ? (c) - 'A' + 'a' : (c))

namespace Sk8 {
namespace FE {

/**
  \brief Clears the state and sets up the orthographic camera (screen pixels) the movies render with.
*/
// 0x837BB588
AptMovieIntegration::AptMovieIntegration()
    : mMoviePlayer(NULL), mRequestsLock(), mRequests(), mIsPlaying(false), mIsBuffering(false), mSetVolume(false)
{
    memset(mFilename, 0, sizeof(mFilename));

    Sk8::Render::ViewCamera &aptCamera = Sk8::Render::GfxMan->GetCamera(Sk8::Render::CAMERAIDX_APT_MOVIECAMERA);
    aptCamera.SetType(Sk8::Render::CAMERA_TYPE_ORTHO);
    aptCamera.SetViewMatrix(rw::math::vpu::GetMatrix44_Identity());

    aptCamera.SetOrthoMatrix(0.0f, (float)Sk8::Render::GfxMan->GetScreenWidth(), 0.0f, (float)Sk8::Render::GfxMan->GetScreenHeight(), 0.0f, 1.0f);
}

/**
  \brief Stops and deletes the movie player.
*/
// 0x837BB6E8
AptMovieIntegration::~AptMovieIntegration()
{
    DoStop();
}

/**
  \brief Sets the movie to play (unless one is playing already).
  \param fileName      The movie: a file in movies\\, or an http URL.
  \param volume        Its volume.
  \param startPlaying  Start it now.
  \return              false when a movie is still playing.
*/
// 0x837BB720
bool AptMovieIntegration::Init(const char *fileName, float volume, bool startPlaying)
{
#line 55
    XCORE_ASSERT(fileName);

    if (mMoviePlayer != NULL)
    {
        return false;
    }

#line 67
    rw::core::stdc::StringnCopy(mFilename, fileName, sizeof(mFilename));
    mVolume = volume;

    if (startPlaying)
    {
        DoPlay();
    }

    return true;
}

/**
  \brief Queues a request for Render (under the request lock).
*/
// 0x837BB7C0
void AptMovieIntegration::PushRequest(AptMovieIntegration::Request request)
{
    EA::Thread::AutoSpinLock lock(mRequestsLock);
    mRequests.push_back(request);
}

/**
  \brief Takes the oldest queued request (under the request lock).
  \param request  Gets the request.
  \return         false when none is queued.
*/
// 0x837BB810
bool AptMovieIntegration::PopRequest(AptMovieIntegration::Request &request)
{
    EA::Thread::AutoSpinLock lock(mRequestsLock);

    if (!mRequests.empty())
    {
        request = mRequests.front();
        mRequests.pop_front();
        return true;
    }

    return false;
}

/**
  \brief Asks Render to start the movie.
*/
// 0x837BB8B0
void AptMovieIntegration::Play()
{
    PushRequest(Request_Play);
}

/**
  \brief Asks Render to stop the movie.
*/
// 0x837BB8E0
void AptMovieIntegration::Stop()
{
    PushRequest(Request_Stop);
}

/**
  \brief Creates the movie player for mFilename and starts it: .avi files play flipped (FLV is refused), http
         URLs stream into a window, anything else is a full-screen file from movies\\.
*/
// 0x837BB910
void AptMovieIntegration::DoPlay()
{
    if (mMoviePlayer == NULL)
    {
#line 125
        XCORE_SPAM("AptMovieIntegration::DoPlay %s\n", mFilename);
        Sk8::Net::SetNetworkFileAbort(false);

#line 129
        MoviePlayer::Settings settings;
        settings.mType = MoviePlayer::eMOVIEPLAYER_TYPE_EACHUNK_VP6;

        int len = 0;
        while (mFilename[len] != 0)
            len++;

        // The extension picks the movie type.
        if (len >= 4 && mFilename[len - 4] == '.')
        {
            char tmp[3];
            tmp[0] = APTMOVIE_TOLOWER(mFilename[len - 3]);
            tmp[1] = APTMOVIE_TOLOWER(mFilename[len - 2]);
            tmp[2] = APTMOVIE_TOLOWER(mFilename[len - 1]);

            if (tmp[0] == 'f' && tmp[1] == 'l' && tmp[2] == 'v')
            {
#line 151
                XCORE_ASSERT_MSG(false, "We aren't allowed to playback FLV files!\n");
            }
            else if (tmp[0] == 'a' && tmp[1] == 'v' && tmp[2] == 'i')
            {
                settings.mType = MoviePlayer::eMOVIEPLAYER_TYPE_AVI_VP6FLIPPED;
                settings.mFlipVideo = true;
            }
        }

        // An "http:" prefix streams the movie.
        if (len >= 5 && mFilename[4] == ':')
        {
            char tmp[4];
            tmp[0] = APTMOVIE_TOLOWER(mFilename[0]);
            tmp[1] = APTMOVIE_TOLOWER(mFilename[1]);
            tmp[2] = APTMOVIE_TOLOWER(mFilename[2]);
            tmp[3] = APTMOVIE_TOLOWER(mFilename[3]);

            if (tmp[0] == 'h' && tmp[1] == 't' && tmp[2] == 't' && tmp[3] == 'p')
            {
                settings.mIsNetworkFile = true;
            }
        }

#line 188
        MoviePlayer *moviePlayer = new (kMemCategory_FE, "MoviePlayer", EA::Allocator::MEM_PERM) MoviePlayer;
        XCORE_ASSERT(moviePlayer);

        if (settings.mIsNetworkFile)
        {
            // A streamed movie plays in a window.
            rw::core::stdc::StringnCopy(settings.mFileName, mFilename, sizeof(settings.mFileName));
            settings.mFullScreen = false;

            if (Sk8::Render::GfxMan->IsWidescreen())
            {
                settings.mPositionX = 312.0f;
                settings.mPositionY = 136.0f;
            }
            else
            {
                settings.mPositionX = 152.0f;
                settings.mPositionY = 136.0f;
            }
        }
        else
        {
            rw::core::stdc::Snprintf(settings.mFileName, sizeof(settings.mFileName), "movies\\%s", mFilename);
        }

        moviePlayer->Init(settings);
        moviePlayer->Play();

        if (moviePlayer->GetStatus() != MoviePlayer::eMOVIEPLAYER_ERROR)
        {
            mIsPlaying = true;
            mSetVolume = true;
            mMoviePlayer = moviePlayer;
        }
        else
        {
            delete moviePlayer; moviePlayer = NULL;
        }
    }
}

/**
  \brief Stops and deletes the movie player (network file reads are aborted meanwhile).
*/
// 0x837BBF68
void AptMovieIntegration::DoStop()
{
#line 240
    XCORE_SPAM("AptMovieIntegration::DoStop\n");
    Sk8::Net::SetNetworkFileAbort(true);

    if (mMoviePlayer != NULL && mMoviePlayer->IsPlaying())
    {
        mMoviePlayer->Stop();
    }

    delete mMoviePlayer; mMoviePlayer = NULL;
    mIsPlaying = false;
    Sk8::Net::SetNetworkFileAbort(false);
}

/**
  \brief Carries out the queued requests, then updates and renders the playing movie (stopping it when it ends or
         is interrupted).
  \param deltaTime  The time since the last call.
  \return           Whether a movie was rendered.
*/
// 0x837BC050
bool AptMovieIntegration::Render(unsigned int deltaTime)
{
    bool result = false;
    AptMovieIntegration::Request request;

    while (PopRequest(request))
    {
        switch (request)
        {
        case Request_Play:
            DoPlay();
            break;
        case Request_Stop:
            DoStop();
            break;
        }
    }

    if (mMoviePlayer != NULL)
    {
        mIsPlaying = mMoviePlayer->IsPlaying();
        mIsBuffering = mMoviePlayer->IsBuffering() || mMoviePlayer->IsBufferFilling();

        if (mIsPlaying)
        {
            result = true;
            mMoviePlayer->Update(deltaTime);
            Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_APT_MOVIECAMERA);
            mMoviePlayer->Render();

            if (mSetVolume)
            {
                mMoviePlayer->SetVolume(mVolume);
                mSetVolume = false;
            }

            if (!mMoviePlayer->IsPlaying())
            {
                DoStop();
            }
        }
        else if (mMoviePlayer->IsInterrupted())
        {
            DoStop();
        }
    }
    else
    {
        mIsPlaying = false;
        mIsBuffering = false;
    }

    return result;
}

} // namespace FE
} // namespace Sk8
