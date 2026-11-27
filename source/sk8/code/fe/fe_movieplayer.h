// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The front end movie player: plays the game's full-motion movies (with subtitles) and handles skipping them.

#ifndef FE_FE_MOVIEPLAYER_H
#define FE_FE_MOVIEPLAYER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe_thumbnail.h"

namespace Sk8 {
namespace FE {

class SubTitler;

/// Plays one of the game's movies from a fixed table (file, HAL id, subtitled, interruptible, can back out,
/// volume), tracking its state and how long the skip button was held.
class FEMoviePlayer
{
public:
    enum eMovieState
    {
        eMovieState_None = 0,
        eMovieState_Initialized = 1,
        eMovieState_Playing = 2,
        eMovieState_Interupted = 3,
        eMovieState_Done = 4,
    };

    struct MovieInfo
    {
        eMovie mMovie;
        const char *mFileName;
        const char *mHALID;
        bool mIsSubtitled;
        bool mIsInteruptible;
        bool mCanBackOut;
        float mVolume;
    };

private:
    float mInterruptTimer;
    float mInterruptThreshold;
    SubTitler *mSubtitler;
    FEMoviePlayer::eMovieState mMovieState;
    eMovie mMovie;
    static FEMoviePlayer::MovieInfo mMovieList[31];
    bool mMovieInterupted;

public:
    FEMoviePlayer();

    ~FEMoviePlayer();

    FEMoviePlayer::eMovieState GetMovieState()
    {
        return mMovieState;
    }

    void Play(eMovie moviename);

    void Stop();

    bool IsInterruptible();

    bool CanBackOut();

    void Update(unsigned int dT);

    void ReceiveInput(int ScreenId, int keycode, int controller);

    void Initialize();

    char *GetSubtitleString();

    static const char *GetMovieName(eMovie movie)
    {
        return FEMoviePlayer::mMovieList[movie].mFileName;
    }

    static const char *GetMovieHALID(eMovie movie)
    {
        return FEMoviePlayer::mMovieList[movie].mHALID;
    }
};

} // namespace FE
} // namespace Sk8

#endif // FE_FE_MOVIEPLAYER_H
