// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::SubTitler: subtitle player for a movie.

#ifndef FE_SUBTITLER_SUBTITLER_HPP
#define FE_SUBTITLER_SUBTITLER_HPP

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace FE {

struct SubtitleInfo_t;

/// Subtitle player of one movie (156 bytes): Start loads the subtitle key frames of mMovieName from the SubtitleManager
/// and resets the time, Update adds the elapsed time and sends cMsgSetSubtitle with each key frame's string hash once
/// its start time (in units of 100) has passed (the hash of "NULL" clears the subtitle), Pause and UnPause set
/// mSubtitlePaused; PrintMovieTime is empty.
class SubTitler
{
    int mTimeElapsed;
    bool mSubtitlePaused;
    char mMovieName[128];
    unsigned int mSubtitleHash;
    unsigned int mNULLHash;
    unsigned int mCurrentKeyFrame;
    const SubtitleInfo_t *mpData;

public:
    SubTitler(const char *movieName);

    virtual ~SubTitler();

    void NotifyFirstFrame();

    void Update(unsigned int dT);

    void Pause();

    void UnPause();

    void Start();

    unsigned int GetSubtitle() const;

private:
    void Load();

    void Unload();

    float GetElapsedTime();

    void PrintMovieTime(unsigned int movieTime);
};

} // namespace FE
} // namespace Sk8

#endif // FE_SUBTITLER_SUBTITLER_HPP
