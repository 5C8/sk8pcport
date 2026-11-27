// (c) Electronic Arts. All Rights Reserved.
/// \file
/// FESubtitle: the speech subtitle (localized text, auto timeout, screen position) and its console variables.

#include "fe_subtitle.h"

#include "fe.h"
#include "be/be_profile.h"
#include "be/bestates/bestate_manager.h"
#include "rw/core/stdc/string.h"

#include <xtl.h>

static cVarIntRef kAutoTimeOutSubtitleMinTime("FE", "kAutoTimeOutSubtitleMinTime", "Subtitle - AutoTimeOut Min", 1000, 0, 5000, NULL);
static cVarIntRef kAutoTimeOutSubtitleLetter("FE", "kAutoTimeOutSubtitleLetter", "Subtitle - Letter Cost", 45, 0, 200, NULL);

namespace Sk8 {
namespace FE {

/// The front-end manager singleton.
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The back-end state manager singleton.
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

/// No subtitle, no auto timeout, shown at the bottom.
// 0x837FFD90
FESubtitle::FESubtitle()
{
    // Assigned in the body: the binary stores in this order, not in declaration order.
    mbAutoTimeout = false;
    mbActiveSubtitle = false;
    mCounter = 0;
    mbSubtitleBottom = true;
}

// 0x837FFDD0
FESubtitle::~FESubtitle()
{
}

/**
  \brief Counts the time the subtitle has been shown and clears it when its auto timeout is over, or when a
         sidekick or loading HUD state is on top of the state stack.
  \param dT  Elapsed time in milliseconds.
*/
// 0x837FFDD8
void FESubtitle::Update(unsigned int dT)
{
    if (mbAutoTimeout)
    {
        if (mbActiveSubtitle)
        {
            mCounter += dT;

            if (mCounter >= mSpeechTimeout)
            {
                ClearSubtitle();
            }
        }
    }

    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();

    if (!be.IsStackEmpty() && (be.GetState() == eSk8HUDState_Sidekick || be.GetState() == eSk8HUDState_LoadingTips ||
                               be.GetState() == eSk8HUDState_LoadingController || be.GetState() == eSk8HUDState_LoadingQuick ||
                               be.GetState() == eSk8HUDState_LoadingBlank || be.GetState() == eSk8HUDState_LoadingWelcome))
    {
        ClearSubtitle();
    }
}

/**
  \brief Removes the subtitle and has the front end redraw it.
*/
// 0x837FFED8
void FESubtitle::ClearSubtitle()
{
    mbActiveSubtitle = false;
    mCounter = 0;
    mSubtitleText[0] = '\0';

    FrontEndManager &fe = TheFrontEndManager::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
    fe.RefreshSubtitle();
}

/**
  \brief Shows the localized string halID as the subtitle (empty when the profile has subtitles off) and has the
         front end redraw it. With auto timeout it is shown kAutoTimeOutSubtitleMinTime plus
         kAutoTimeOutSubtitleLetter per letter, or, when the text starts with "[ms]", that many milliseconds (the
         prefix is cut off the text).
  \param halID  Localizer string id; 0 clears the subtitle.
*/
// 0x837FFF30
void FESubtitle::SetSubtitleText(unsigned int halID)
{
    // halID is unsigned: the binary tests it with an unsigned greater-than, i.e. halID == 0.
    if (halID <= 0)
    {
        ClearSubtitle();
        return;
    }

    mbActiveSubtitle = true;
    mCounter = 0;

    const Sk8::BE::ProfileBackEnd *profileBackEnd = (const Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
    if (!profileBackEnd->GetSubtitles())
    {
        mSubtitleText[0] = '\0';
    }
    else
    {
        EA::Localizer::LocalizerManager::FormatString(mSubtitleText, halID);
    }

    if (mbAutoTimeout)
    {
        int length = rw::core::stdc::StringLength(mSubtitleText);

        mSpeechTimeout = kAutoTimeOutSubtitleMinTime + length * kAutoTimeOutSubtitleLetter;

        // "[1500]Text": an explicit display time in milliseconds before the text.
        if (mSubtitleText[0] == '[')
        {
            char *parser = &mSubtitleText[1];

            int c = 0;
            for (c = 0; c < length; c++)
            {
                if (mSubtitleText[c] == ']')
                {
                    mSubtitleText[c] = '\0';
                    mSpeechTimeout = rw::core::stdc::ConvertAToI(parser);

                    parser = mSubtitleText + c + 1;
                    rw::core::stdc::StringCopy(mSubtitleText, parser);
                    break;
                }
            }
        }
    }

    FrontEndManager &fe = TheFrontEndManager::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
    fe.RefreshSubtitle();
}

// 0x838000E8
const char *FESubtitle::GetSubtitleText()
{
    return mSubtitleText;
}

/**
  \brief Turns the auto timeout on or off; turning it off clears the subtitle.
  \param bEnable  Whether subtitles time out on their own.
*/
// 0x838000F8
void FESubtitle::EnableAutoTimeOut(bool bEnable)
{
    mbAutoTimeout = bEnable;
    mSpeechTimeout = 0;
    if (!mbAutoTimeout)
    {
        ClearSubtitle();
    }
}

// 0x83800150
bool FESubtitle::IsSubtitleOnBottom()
{
    return mbSubtitleBottom;
}

/**
  \brief Moves the subtitle to the bottom or the top of the screen, and the system notifications to the other edge.
  \param bBottom  Whether the subtitle is shown at the bottom.
*/
// 0x83800160
void FESubtitle::SetSubtitleBottom(bool bBottom)
{
    mbSubtitleBottom = bBottom;

    XNotifyPositionUI(bBottom ? XNOTIFYUI_POS_TOP : XNOTIFYUI_POS_BOTTOM);
}

} // namespace FE
} // namespace Sk8
