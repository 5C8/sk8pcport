// (c) Electronic Arts. All Rights Reserved.

/// \file
/// A movie played inside an Apt screen of the front end (rwmovie MoviePlayer): play and stop requests are queued
/// from any thread and carried out when the screen renders.

#ifndef FE_APT_APTMOVIEINTEGRATION_H
#define FE_APT_APTMOVIEINTEGRATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_list.h"
#include "eathread/eathread_spinlock.h"

class MoviePlayer;

namespace Sk8 {
namespace FE {

/// A movie shown by an Apt screen: Play and Stop queue requests (under a spin lock) that Render carries out on the
/// render thread, which also drives the rwmovie player and tracks the playing and buffering states.
class AptMovieIntegration
{
public:
    /// A queued request.
    enum Request
    {
        Request_Play = 0,
        Request_Stop = 1,
    };

    typedef eastl::fixed_list<enum AptMovieIntegration::Request,16,1,eastl::allocator> RequestList;
private:
    char mFilename[256];
    float mVolume;
    MoviePlayer *mMoviePlayer;
    EA::Thread::SpinLock mRequestsLock;
    eastl::fixed_list<enum AptMovieIntegration::Request,16,1,eastl::allocator> mRequests;
    volatile bool mIsPlaying;
    volatile bool mIsBuffering;
    bool mSetVolume;

public:
    AptMovieIntegration();

    ~AptMovieIntegration();

    bool Init(const char *fileName, float volume, bool startPlaying);

    void Play();

    void Stop();

    bool Render(unsigned int deltaTime);

    bool IsPlaying() const
    {
        return mIsPlaying;
    }

    bool IsBuffering() const
    {
        return mIsBuffering;
    }

    bool IsCleanedUp() const
    {
        return mMoviePlayer == NULL;
    }

private:
    void DoPlay();

    void DoStop();

    void PushRequest(AptMovieIntegration::Request request);

    bool PopRequest(AptMovieIntegration::Request &request);
};

} // namespace FE
} // namespace Sk8

#endif // FE_APT_APTMOVIEINTEGRATION_H
