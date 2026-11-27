// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The chyron: the front end banner that shows the artist, title and album of the song now playing.

#ifndef FE_FE_CHYRON_H
#define FE_FE_CHYRON_H

#if defined _MSC_VER
    #pragma once
#endif

#include "audio/music/musictasks.h"

namespace Sk8 {
namespace FE {

/// Song banner of the front end: shown with an intro animation, kept up for EXPIRY_TIME milliseconds, then
/// hidden with an outro; enabled by the kbFEShowChyron cvar.
class Chyron
{
public:
    enum eChyronState
    {
        ChyronState_Hidden = 0,
        ChyronState_Intro = 1,
        ChyronState_Showing = 2,
        ChyronState_Outro = 3,
        ChyronState_Max = 4,
    };

private:
    bool mbEnabled;
    unsigned int mTimeDisplayed;
    Chyron::eChyronState mChyronState;
    static const unsigned int EXPIRY_TIME;

public:
    Chyron();

    ~Chyron();

    void Update(unsigned int dT);

    void AptIntroDone();

    void AptOutroDone();

    void DisplayCurrentPlayingSong();

    void Display(const char *artist, const char *title, const char *album);

    void Display(ePart_ipod songId);

    void Enable(bool bEnable);

    bool IsEnabled() const
    {
        return mbEnabled;
    }

private:
    void PlayOutro();

    void SetVisible(bool bVisible);
};

} // namespace FE
} // namespace Sk8

#endif // FE_FE_CHYRON_H
