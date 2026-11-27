// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::MovieTimer, the playback clock of the movie player.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (Skate 2, rwmovie
/// 3.01.01, names this header; Skate 2 layout, which matches the Skate 1 offsets; Skate 1 has UnPause where
/// Skate 2 has Resume).

#ifndef RWMOVIE_MOVIETIMER_H
#define RWMOVIE_MOVIETIMER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {
class ICoreAllocator;
}
} // namespace EA

namespace rw {
namespace core {
namespace timer {
class Stopwatch;
}
} // namespace core
} // namespace rw

namespace rw {
namespace movie {

class IAudioRenderer;

/// The movie clock in milliseconds: the audio renderer's position while it has one, else a stopwatch that
/// Start, Pause and UnPause control.
class MovieTimer
{
    EA::Allocator::ICoreAllocator *mAllocator;
    rw::core::timer::Stopwatch *mStopwatch;
    IAudioRenderer *mAudioRenderer;

public:
    MovieTimer(EA::Allocator::ICoreAllocator *allocator);

    ~MovieTimer();

    void SetAudioRenderer(IAudioRenderer *audioRenderer);

    void Start();

    void Pause();

    void UnPause();

    float GetElapsedTime();
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_MOVIETIMER_H
