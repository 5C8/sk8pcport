// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::Chyron: the front end banner that shows the song now playing (artist, title, album) through Apt.

#include "fe_chyron.h"

#include "fe.h"
#include "apt/aptintegration.h"
#include "audio/music/musicsystem.h"
#include "fe_musicplayerman.h"
#include "scaffold/util/singletonholder.h"

// The #line directives put each print on the line the binary passes as __LINE__.

namespace Sk8 {
namespace FE {

/// The front end manager singleton (owner of the music player manager).
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The Apt integration singleton (calls into the ActionScript movie).
typedef SingletonHolder<AptIntegration, DynamicMemorySingletonTypeTraits<AptIntegration> > TheAptIntegration;
/// The music system singleton.
typedef SingletonHolder<Sk8::Audio::MusicSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::MusicSystem> > TheMusicSystem;

/// Milliseconds the chyron stays up before it plays its outro.
const unsigned int Chyron::EXPIRY_TIME = 5000;

namespace {

cVarBoolRef kbFEShowChyron("FE", "kbFEShowChyron", "Show Chyron", true, NULL);

}

// 0x83801BB8
/**
  \brief Creates a disabled, hidden chyron.
*/
Chyron::Chyron()
: mbEnabled(false),
      mTimeDisplayed(0),
      mChyronState(ChyronState_Hidden)
{
}

// 0x83801BE8
/**
  \brief Destroys the chyron.
*/
Chyron::~Chyron()
{
}

// 0x83801BF0
/**
  \brief Counts the time the chyron has been shown and plays the outro once it has been up for EXPIRY_TIME.
  \param dT  Elapsed time in milliseconds.
*/
void Chyron::Update(unsigned int dT)
{
    if (!mbEnabled)
        return;

    switch (mChyronState)
    {
    case ChyronState_Hidden:
    case ChyronState_Intro:
    case ChyronState_Outro:
        break;
    case ChyronState_Showing:
        mTimeDisplayed += dT;
        if (mTimeDisplayed >= EXPIRY_TIME)
        {
            PlayOutro();
            mChyronState = ChyronState_Outro;
        }
        break;
    }
}

// 0x83801C88
/**
  \brief Shows the chyron for a song (unless the cvar, the chyron or the game music is off); restarts the display
         time and plays the intro unless the chyron is already showing.
  \param artist  Artist name.
  \param title   Song title.
  \param album   Album name.
*/
void Chyron::Display(const char *artist, const char *title, const char *album)
{
    if (kbFEShowChyron && mbEnabled)
    {
        Sk8::Audio::MusicSystem *musicSystem = &TheMusicSystem::Instance();
        if (musicSystem->GameMusicDisabled())
            return;

        if (mChyronState != ChyronState_Showing)
            mChyronState = ChyronState_Intro;
        mTimeDisplayed = 0;

        AptIntegration *aptInt = &TheAptIntegration::Get();
        aptInt->CallFunction(eASCall_DisplayChyron, true, NULL, NULL, 3, artist, title, album);
    }
}

// 0x83801D60
/**
  \brief Shows the chyron for a song of the music player.
  \param songId  The song; IPOD_INVALID shows nothing.
*/
void Chyron::Display(ePart_ipod songId)
{
    if (songId != IPOD_INVALID)
    {
        char album[64];
        char artist[64];
        char title[64];

        TheFrontEndManager::Instance().GetMusicPlayerManager().GetSongInfo(songId, artist, title, album);
        Display(artist, title, album);
    }
}

// 0x83801DC8
/**
  \brief Shows the chyron for the song the music player is playing, if any.
*/
void Chyron::DisplayCurrentPlayingSong()
{
    ePart_ipod currentSong = TheFrontEndManager::Instance().GetMusicPlayerManager().GetCurrentSongID();

    if (currentSong != IPOD_INVALID)
    {
        char album[64];
        char artist[64];
        char title[64];

        TheFrontEndManager::Instance().GetMusicPlayerManager().GetSongInfo(currentSong, artist, title, album);
        Display(artist, title, album);
    }
}

// 0x83801E40
/**
  \brief Starts the chyron's outro animation in the movie.
*/
void Chyron::PlayOutro()
{
    AptIntegration *aptInt = &TheAptIntegration::Get();
    aptInt->CallFunction(eASCall_PlayChyronOutro, true, NULL, NULL, 0);
}

// 0x83801E88
/**
  \brief Enables or disables the chyron. Enabling makes it visible (when the cvar allows); disabling plays the
         outro if it is coming in or showing, else hides it at once.
  \param bEnable  true to enable.
*/
void Chyron::Enable(bool bEnable)
{
    if (mbEnabled == bEnable)
        return;

    mbEnabled = bEnable;
    if (kbFEShowChyron && bEnable)
    {
        SetVisible(true);
#line 148
        XCORE_PRINT("FE", "FE - Chyron mbEnabled set to true \n");
    }
    else
    {
#line 152
        XCORE_PRINT("FE", "FE - Chyron mbEnabled set to false \n");
        if (mChyronState == ChyronState_Intro || mChyronState == ChyronState_Showing)
        {
            PlayOutro();
            mChyronState = ChyronState_Outro;
            return;
        }
        else
        {
            mChyronState = ChyronState_Hidden;
            mTimeDisplayed = 0;
            SetVisible(false);
        }
    }
}

// 0x83801FC8
/**
  \brief Apt callback: the intro animation has finished.
*/
void Chyron::AptIntroDone()
{
    mChyronState = ChyronState_Showing;
}

// 0x83801FE0
/**
  \brief Apt callback: the outro animation has finished; hides the chyron if it has been disabled meanwhile.
*/
void Chyron::AptOutroDone()
{
    mChyronState = ChyronState_Hidden;
    mTimeDisplayed = 0;
    if (!mbEnabled)
        SetVisible(false);
}

// 0x83802038
/**
  \brief Shows or hides the chyron's clip in the movie.
  \param bVisible  true to show.
*/
void Chyron::SetVisible(bool bVisible)
{
    const char *boolBuf;
    if (bVisible)
        boolBuf = "true";
    else
        boolBuf = "false";

    AptIntegration *aptInt = &TheAptIntegration::Get();
    aptInt->CallFunction(eASCall_SetChyronVisible, true, NULL, NULL, 1, boolBuf);
}

} // namespace FE
} // namespace Sk8
