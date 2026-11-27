// (c) Electronic Arts. All Rights Reserved.
/// \file
/// FEMoviePlayer: the front end's full-motion movie player (movie table, localized file names, subtitles,
/// skip timing and FMV logging).

#include "fe_movieplayer.h"

#include "fe.h"
#include "be/be_profile.h"
#include "fe/apt/aptintegration.h"
#include "fe/apt/aptmovieintegration.h"
#include "fe/localize/languagemanager.h"
#include "fe/subtitler/subtitler.hpp"
#include "juice/juicehookmanager.h"

namespace Sk8 {
namespace FE {

/// The front-end manager singleton.
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The Apt integration singleton.
typedef SingletonHolder<AptIntegration, DynamicMemorySingletonTypeTraits<AptIntegration> > TheAptIntegration;
/// The Juice hook manager singleton (FMV logging).
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > TheJuiceHookManager;

// movie, file name, HAL id, subtitled, interruptible, can back out, volume
FEMoviePlayer::MovieInfo FEMoviePlayer::mMovieList[31] = {
    { eMovie_EA_Intro, "EAHD_Bumper", "none", false, false, false, 0.85f },
    { eMovie_Skate_EA_Intro, "Skate_EA_Intro", "none", false, false, false, 1.0f },
    { eMovie_Attract_Video, "Attract", "none", true, true, false, 0.85f },
    { eMovie_Attract_DEMO, "Attract_DEMO", "none", true, true, false, 0.85f },
    { eMovie_Viral_Cole, "Viral_Cole", "none", true, false, true, 1.0f },
    { eMovie_Viral_Hsu, "Viral_Hsu", "none", true, false, true, 1.0f },
    { eMovie_Viral_PJ, "Viral_PJ", "none", true, false, true, 1.0f },
    { eMovie_Viral_Dill, "Viral_Dill", "none", true, false, true, 1.0f },
    { eMovie_Viral_Busenitz, "Viral_Busenitz", "none", true, false, true, 1.0f },
    { eMovie_Viral_Gonz, "Viral_Gonz", "none", true, false, true, 1.0f },
    { eMovie_Viral_Carroll, "Viral_Carroll", "none", true, false, true, 1.0f },
    { eMovie_God_Intro1, "Game_Intro_1", "none", true, false, false, 1.0f },
    { eMovie_God_Intro3, "Game_Intro_3", "none", true, false, false, 1.0f },
    { eMovie_Sponsor_Board_PlanB, "Board_Promo_PlanB", "ID_SPONSORSHIPBROWSER_PLANB", false, true, true, 0.9f },
    { eMovie_Sponsor_Board_Mystery, "Board_Promo_Mystery", "ID_SPONSORSHIPBROWSER_MYSTERY", false, true, true, 0.9f },
    { eMovie_Sponsor_Board_Zero, "Board_Promo_Zero", "ID_SPONSORSHIPBROWSER_ZERO", false, true, true, 0.9f },
    { eMovie_Sponsor_Board_Baker, "Board_Promo_Baker", "ID_SPONSORSHIPBROWSER_BAKER", false, true, true, 0.9f },
    { eMovie_Sponsor_Board_Flip, "Board_Promo_Flip", "ID_SPONSORSHIPBROWSER_FLIP", false, true, true, 0.9f },
    { eMovie_Sponsor_Board_Alien, "Board_Promo_AWS", "ID_SPONSORSHIPBROWSER_ALIEN", false, true, true, 0.9f },
    { eMovie_Sponsor_Board_Almost, "Board_Promo_Almost", "ID_SPONSORSHIPBROWSER_ALMOST", false, true, true, 0.9f },
    { eMovie_Sponsor_Board_Girl, "Board_Promo_Girl", "ID_SPONSORSHIPBROWSER_GIRL", false, true, true, 0.9f },
    { eMovie_ROP_2003, "ROP_2003", "none", true, true, false, 0.72f },
    { eMovie_ROP_2004, "ROP_2004", "none", true, true, false, 0.72f },
    { eMovie_ROP_2006, "ROP_2006", "none", true, true, false, 0.72f },
    { eMovie_ROP_2007, "ROP_2007", "none", true, true, false, 0.72f },
    { eMovie_ROP_2011, "ROP_2011", "none", true, true, false, 0.72f },
    { eMovie_ROP_2012, "ROP_2012", "none", true, true, false, 0.72f },
    { eMovie_ROP_2013, "ROP_2013", "none", true, true, false, 0.72f },
    { eMovie_ROP_2014, "ROP_2014", "none", true, true, false, 0.72f },
    { eMovie_Demo_Sizzle, "Attract_DEMO", "none", false, false, false, 1.0f },
    { eMovie_Credits, "Credits", "none", false, false, true, 0.9f }
};

// 0x837FF770
/**
  \brief Starts with no movie playing, a one-second skip threshold and the attract video selected.
*/
FEMoviePlayer::FEMoviePlayer()
: mInterruptTimer(0.0f),
  mInterruptThreshold(1.0f),
  mSubtitler(NULL),
  mMovie(eMovie_Attract_Video)
{
    Initialize();
}

// 0x837FF7E0
/**
  \brief Destructor (the subtitler is freed by Stop).
*/
FEMoviePlayer::~FEMoviePlayer()
{
}

// 0x837FF7E8
/**
  \brief Advances the playing movie: counts its play time, finishes it (and logs it to Juice) once Apt has
         stopped playing it, else updates its subtitles.
  \param dT  Elapsed time in milliseconds.
*/
void FEMoviePlayer::Update(unsigned int dT)
{
    if (mMovieState == eMovieState_Playing)
    {
        mInterruptTimer += dT;
    }

    if (mMovieState == eMovieState_Playing && !TheAptIntegration::Get().getAptMovieInt()->IsPlaying())
    {
        mMovieState = eMovieState_Done;

        // FmvLogging's second parameter is "played to completion"; the shipped code passes the
        // interrupted flag there (which nothing in this file sets). Kept as in the binary.
        TheJuiceHookManager::Get().FmvLogging(FEMoviePlayer::mMovieList[mMovie].mFileName, mMovieInterupted);

        mMovieInterupted = false;
    }
    else if (mMovieState == eMovieState_Playing && mSubtitler != NULL)
    {
        mSubtitler->Update(dT);
    }
}

// 0x837FF908
/**
  \brief Whether the movie may be skipped: past the skip threshold and marked interruptible.
*/
bool FEMoviePlayer::IsInterruptible()
{
    return mInterruptTimer > mInterruptThreshold && FEMoviePlayer::mMovieList[mMovie].mIsInteruptible;
}

// 0x837FF968
/**
  \brief Whether the player may back out of the movie: past the skip threshold and marked so.
*/
bool FEMoviePlayer::CanBackOut()
{
    return mInterruptTimer > mInterruptThreshold && FEMoviePlayer::mMovieList[mMovie].mCanBackOut;
}

// 0x837FF9C8
/**
  \brief Input is not handled here.
*/
void FEMoviePlayer::ReceiveInput(int ScreenId, int keycode, int controller)
{
}

// 0x837FF9E0
/**
  \brief Starts a movie: swaps in the demo attract video when the downloadable demo is enabled, starts the
         subtitles (when the movie has them and the profile wants them), then has Apt play the movie file for
         the current language.
  \param moviename  The movie to play.
*/
void FEMoviePlayer::Play(eMovie moviename)
{
    if (kbEnableDownloadableDEMO && moviename == eMovie_Attract_Video)
    {
        moviename = eMovie_Attract_DEMO;
    }

#line 87
    XCORE_ASSERT(mMovieState != eMovieState_Playing);
    mMovieState = eMovieState_Playing;
    mMovie = moviename;

    FrontEndManager &fe = TheFrontEndManager::Instance();
    fe.GetSubtitler().EnableAutoTimeOut(false);
    fe.GetSubtitler().SetSubtitleBottom(true);

    const Sk8::BE::ProfileBackEnd *profileBackEnd = (const Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
    if (FEMoviePlayer::mMovieList[mMovie].mIsSubtitled && profileBackEnd->GetSubtitles())
    {
        mSubtitler = new (kMemCategory_BE, "BE::Subtitler", EA::Allocator::MEM_PERM) SubTitler(FEMoviePlayer::mMovieList[mMovie].mFileName);
        mSubtitler->Start();
    }
    else
    {
        FrontEndManager &fe = TheFrontEndManager::Instance();
        fe.RefreshSubtitle();
    }

    char fileName[128];
    // Only the EA intro has a Spanish version; every other movie falls back to English in Spanish.
    if (LanguageManager::GetCurrentLanguage() == LanguageManager::eLANGUAGE_SPANISH && moviename == eMovie_EA_Intro)
    {
        rw::core::stdc::Sprintf(fileName, "%s_spanish_ntsc", FEMoviePlayer::mMovieList[moviename].mFileName);
    }
    else if (LanguageManager::GetCurrentLanguage() == LanguageManager::eLANGUAGE_FRENCH)
    {
        rw::core::stdc::Sprintf(fileName, "%s_french_ntsc", FEMoviePlayer::mMovieList[moviename].mFileName);
    }
    else if (LanguageManager::GetCurrentLanguage() == LanguageManager::eLANGUAGE_GERMAN)
    {
        rw::core::stdc::Sprintf(fileName, "%s_german_ntsc", FEMoviePlayer::mMovieList[moviename].mFileName);
    }
    else
    {
        rw::core::stdc::Sprintf(fileName, "%s_english_ntsc", FEMoviePlayer::mMovieList[moviename].mFileName);
    }

    mInterruptTimer = 0.0f;
    TheAptIntegration::Get().getAptMovieInt()->Init(fileName, FEMoviePlayer::mMovieList[moviename].mVolume, true);
}

// 0x837FFCA8
/**
  \brief Stops the movie: frees the subtitler, puts the front-end subtitles back to their normal mode and
         has Apt stop the movie.
*/
void FEMoviePlayer::Stop()
{
    if (mSubtitler != NULL)
    {
        delete mSubtitler;
        mSubtitler = NULL;
    }

    FrontEndManager &fe = TheFrontEndManager::Instance();
    fe.GetSubtitler().EnableAutoTimeOut(true);
    fe.GetSubtitler().ClearSubtitle();
    fe.GetSubtitler().SetSubtitleBottom(false);

    TheAptIntegration::Get().getAptMovieInt()->Stop();
}

// 0x837FFD78
/**
  \brief Marks the player ready, with no movie playing.
*/
void FEMoviePlayer::Initialize()
{
    mMovieState = eMovieState_Initialized;
}

} // namespace FE
} // namespace Sk8
