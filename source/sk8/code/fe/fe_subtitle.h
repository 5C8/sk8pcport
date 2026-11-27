// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::FESubtitle: the subtitle shown for speech.

#ifndef FE_FE_SUBTITLE_H
#define FE_FE_SUBTITLE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace FE {

/// The subtitle of the speech being played: SetSubtitleText formats the localized string halID (empty when the profile
/// has subtitles off) into mSubtitleText and, with auto timeout, sets how long to show it (kAutoTimeOutSubtitleMinTime
/// plus kAutoTimeOutSubtitleLetter per letter, or the milliseconds in a leading "[...]" of the text); Update counts the
/// time and clears the subtitle when it is over or when a loading or sidekick HUD state comes up. It is shown at the
/// bottom of the screen unless SetSubtitleBottom says otherwise.
class FESubtitle
{
    bool mbAutoTimeout;
    unsigned int mCounter;
    char mSubtitleText[1024];
    bool mbActiveSubtitle;
    unsigned int mSpeechTimeout;
    bool mbSubtitleBottom;

public:
    FESubtitle();

    ~FESubtitle();

    void SetSubtitleText(unsigned int halID);

    void ClearSubtitle();

    const char *GetSubtitleText();

    void Update(unsigned int dT);

    void EnableAutoTimeOut(bool bEnable);

    void SetSubtitleBottom(bool bBottom);

    bool IsSubtitleOnBottom();
};

} // namespace FE
} // namespace Sk8

#endif // FE_FE_SUBTITLE_H
