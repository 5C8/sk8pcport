// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::SidekickVideoCmdTranslator: the "SidekickVideo" Apt command translator, which lets the Sidekick video
/// player read and set the video's rating through the SidekickVideo back-end state and localize its labels.

#include "sidekickvideocmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/bestate_sidekickvideo.h"
#include "Localizer/localizer.hpp"
#include "scaffold/util/singletonholder.h"

// The #line directives put each assert on the line the binary passes as __LINE__.

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the SidekickVideo state).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *SidekickVideoCmdTranslator::psMethod_GetVideoRating;
AptNativeFunction *SidekickVideoCmdTranslator::psMethod_GetCreatorName;
AptNativeFunction *SidekickVideoCmdTranslator::psMethod_GetVideoLabel;
AptNativeFunction *SidekickVideoCmdTranslator::psMethod_RateVideo;
AptNativeFunction *SidekickVideoCmdTranslator::psMethod_LocalizeLabel;
AptNativeFunction *SidekickVideoCmdTranslator::psMethod_GetHasRated;
AptNativeFunction *SidekickVideoCmdTranslator::psMethod_startloadComplete;
AptNativeFunction *SidekickVideoCmdTranslator::psMethod_SetPlayerClosed;

// 0x837C9B78
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void SidekickVideoCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetVideoRating);
    APT_REGISTER_METHOD(GetCreatorName);
    APT_REGISTER_METHOD(GetVideoLabel);
    APT_REGISTER_METHOD(RateVideo);
    APT_REGISTER_METHOD(LocalizeLabel);
    APT_REGISTER_METHOD(GetHasRated);
    APT_REGISTER_METHOD(startloadComplete);
    APT_REGISTER_METHOD(SetPlayerClosed);
}

// 0x837C9D38
/**
  \brief The video's rating.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The rating as an integer.
*/
AptValue *SidekickVideoCmdTranslator::sMethod_GetVideoRating(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_SidekickVideo *be_skv = static_cast<BackEndState_SidekickVideo *>(be->GetBackEndState(eSk8HUDState_SidekickVideo));
#line 44
    XCORE_ASSERT(be_skv);
    int rating = be_skv->GetVideoRating();
    return AptValueFactory::CreateInteger(rating);
}

// 0x837C9DB0
/**
  \brief The video's creator name; the shipped code returns a blank (GetVideoLabel shows the creator instead).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         " ".
*/
AptValue *SidekickVideoCmdTranslator::sMethod_GetCreatorName(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateString(" ");
}

// 0x837C9DE0
/**
  \brief The video's label: the localized string 0x6AA40A14 formatted with the creator's name.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The label as a string.
*/
AptValue *SidekickVideoCmdTranslator::sMethod_GetVideoLabel(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_SidekickVideo *be_skv = static_cast<BackEndState_SidekickVideo *>(be->GetBackEndState(eSk8HUDState_SidekickVideo));
#line 68
    XCORE_ASSERT(be_skv);
    char valTxt[128];
    valTxt[0] = '\0';
    // The binary zeroes loc_id, stores the label hash and tests it: probably a localization macro's expansion.
    unsigned int loc_id = 0;
    loc_id = 0x6AA40A14;
    if (loc_id != 0)
    {
        EA::Localizer::LocalizerManager::FormatString(valTxt, loc_id, be_skv->GetCreatorName());
    }
    return AptValueFactory::CreateString(valTxt);
}

// 0x837C9E90
/**
  \brief Rates the video.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the rating in half steps (shown as rating / 2 with one decimal).
  \return         The rating shown, localized, as a string.
*/
AptValue *SidekickVideoCmdTranslator::sMethod_RateVideo(AptValue *pThis, int nParams)
{
    int rating = GetIntParam(0);
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_SidekickVideo *be_skv = static_cast<BackEndState_SidekickVideo *>(be->GetBackEndState(eSk8HUDState_SidekickVideo));
#line 88
    XCORE_ASSERT(be_skv);
    be_skv->RateVideo(rating);
    char valTxt[16];
    valTxt[0] = '\0';
    EA::Localizer::LocalizerManager::FormatNumber(valTxt, rating / 2.0f, true, 1);
    return AptValueFactory::CreateString(valTxt);
}

// 0x837C9F58
/**
  \brief Localizes a number for a label.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the number.
  \return         The localized number as a string.
*/
AptValue *SidekickVideoCmdTranslator::sMethod_LocalizeLabel(AptValue *pThis, int nParams)
{
    int label = GetIntParam(0);
    char valTxt[16];
    valTxt[0] = '\0';
    EA::Localizer::LocalizerManager::FormatNumber(valTxt, label, true);
    return AptValueFactory::CreateString(valTxt);
}

// 0x837C9FA8
/**
  \brief Whether the local user has rated the video.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The answer as a boolean.
*/
AptValue *SidekickVideoCmdTranslator::sMethod_GetHasRated(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_SidekickVideo *be_skv = static_cast<BackEndState_SidekickVideo *>(be->GetBackEndState(eSk8HUDState_SidekickVideo));
#line 116
    XCORE_ASSERT(be_skv);
    bool hasRated = be_skv->GetHasRated();
    return AptValueFactory::CreateBoolean(hasRated);
}

// 0x837CA020
/**
  \brief The player movie finished its start load; nothing to do.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         undefined.
*/
AptValue *SidekickVideoCmdTranslator::sMethod_startloadComplete(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837CA048
/**
  \brief The video player closed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         undefined.
*/
AptValue *SidekickVideoCmdTranslator::sMethod_SetPlayerClosed(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_SidekickVideo *be_skv = static_cast<BackEndState_SidekickVideo *>(be->GetBackEndState(eSk8HUDState_SidekickVideo));
    be_skv->SetPlayerClosed();
    return AptValueFactory::CreateUndefined();
}

} // namespace FE
} // namespace Sk8
