// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::MovieTimer: the playback clock of the movie player (the audio renderer's position, else a
/// stopwatch).
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (asserts on the
/// binary's lines; Skate 2, rwmovie 3.01.01, has the same file).

#include "movietimer.h"
#include <new>
#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "rw/core/timer/stopwatch.h"
#include "rwmovie/irenderer.h"

namespace rw {
namespace movie {





/**
  \brief Creates the stopwatch (milliseconds) from the allocator; no audio renderer yet.
  \param allocator  The allocator for the stopwatch.
*/
// 0x839D0908
MovieTimer::MovieTimer(EA::Allocator::ICoreAllocator *allocator)
{
    EA_ASSERT_MSG(allocator, "allocator is NULL\n");

    mAllocator = allocator;



    mStopwatch = static_cast<rw::core::timer::Stopwatch *>(mAllocator->Alloc(sizeof(rw::core::timer::Stopwatch), "Stopwatch object", EA::Allocator::MEM_PERM, 4, 0));
    EA_ASSERT_MSG(mStopwatch, "MovieTimer::MovieTimer: Unable to create mStopwatch\n");
    mStopwatch = new (mStopwatch) rw::core::timer::Stopwatch(rw::core::timer::Stopwatch::UnitsMilliseconds, false);

    mAudioRenderer = NULL;
}

/// \brief Destroys the stopwatch.
// 0x839D0A18
MovieTimer::~MovieTimer()
{
    mAudioRenderer = NULL;

    if (mStopwatch != NULL)
    {
        mStopwatch->~Stopwatch();
        mAllocator->Free(mStopwatch, 0);
        mStopwatch = NULL;
    }
}

/// \brief Sets the audio renderer whose rendering position is the movie time (NULL: the stopwatch).
// 0x839D0A90
void MovieTimer::SetAudioRenderer(IAudioRenderer *audioRenderer)
{
    mAudioRenderer = audioRenderer;
}

/// \brief Stops the stopwatch.
// 0x839D0A98
void MovieTimer::Pause()
{
    mStopwatch->Stop();
}

/// \brief The movie time in milliseconds: the audio renderer's position while it gives one (not negative),
///        else the stopwatch's elapsed time.
// 0x839D0AA0
float MovieTimer::GetElapsedTime()
{
    if (mAudioRenderer != NULL)
    {
        float elapsedTime = mAudioRenderer->GetRenderingPosition();
        if (elapsedTime >= 0.0f)
            return elapsedTime;
    }
    return mStopwatch->GetElapsedTimeFloat();
}

/// \brief Starts the stopwatch.
// 0x839D0B00
void MovieTimer::Start()
{
    mStopwatch->Start();
}

/// \brief Restarts the stopwatch after Pause.
// 0x839D0B60
void MovieTimer::UnPause()
{
    mStopwatch->Start();
}

} // namespace movie
} // namespace rw
