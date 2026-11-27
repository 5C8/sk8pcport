// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::SubTitler: plays the subtitles of a movie: sends each subtitle string once its start time has passed.

#include "subtitler.hpp"

#include "subtitlemanager.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgsetsubtitle.h"

namespace Sk8 {
namespace FE {

/// The front-end manager singleton.
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;

// 0x838270F8
/**
  \brief A subtitle player for a movie (its subtitles load on Start).
  \param movieName  The movie's name (the subtitles' key in the subtitle file).
*/
#line 19
SubTitler::SubTitler(const char *movieName)
: mTimeElapsed(0), mSubtitlePaused(false), mSubtitleHash(0), mCurrentKeyFrame(0), mpData(NULL)
{
    rw::core::stdc::StringCopy(mMovieName, movieName);
    mNULLHash = EA::Localizer::LocalizerManager::StringHash("NULL");




}

// 0x83827190
SubTitler::~SubTitler()
{
    Unload();
}

// 0x838271C8
/**
  \brief Looks the movie's subtitles up in the subtitle manager.
*/
#line 37
void SubTitler::Load()
{
    Unload();








    mpData = SingletonHolder<SubtitleManager, DynamicMemorySingletonTypeTraits<SubtitleManager> >::Get().GetSubtitleData(mMovieName);
















}

// 0x83827218
/**
  \brief Forgets the subtitles (the data belongs to the subtitle manager).
*/
#line 68
void SubTitler::Unload()
{
    if (mpData != NULL)
    {
        mpData = NULL;
    }
}

// 0x83827240
/**
  \brief Starts the subtitles from the beginning.
*/
#line 77
void SubTitler::Start()
{
    mCurrentKeyFrame = 0;
    mTimeElapsed = 0;

    Load();
}

// 0x83827280
void SubTitler::Pause()
{
    mSubtitlePaused = true;
}

// 0x83827298
void SubTitler::UnPause()
{
    mSubtitlePaused = false;
}

// 0x838272B0
/**
  \brief Advances the movie time; once the next subtitle's start time (in hundredths of the time unit) has passed,
         sends its string hash to the front end (0 for the "NULL" string, which clears the subtitle).
  \param dT  The elapsed time.
*/
#line 98
void SubTitler::Update(unsigned int dT)
{











    if (mpData != NULL)
    {
        PrintMovieTime(dT);

        if (mpData[mCurrentKeyFrame].startTime * 100 <= mTimeElapsed)
        {



            mSubtitleHash = mpData[mCurrentKeyFrame].stringHash;
            if (mSubtitleHash == mNULLHash)
            {
                mSubtitleHash = 0;
            }

            cMsgSetSubtitle msg(mSubtitleHash);
            TheFrontEndManager::Instance().GetBroadcaster().SendMsg(msg);
            XCORE_PRINT("Scene", "[Scene] Sent subtitle message 0x%08x\n", mSubtitleHash);

            mCurrentKeyFrame++;
        }


        mTimeElapsed += dT;
    }
}

// 0x83827408
/**
  \brief Debug print of the movie time; empty in this build.
*/
#line 139
void SubTitler::PrintMovieTime(unsigned int movieTime)
{









}

} // namespace FE
} // namespace Sk8
