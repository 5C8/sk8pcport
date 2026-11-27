// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::SidekickVideoCmdTranslator: the "SidekickVideo" Apt command translator.

#ifndef FE_GLOBALCMDTRANS_SIDEKICKVIDEOCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_SIDEKICKVIDEOCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions for the Sidekick video player: the video's rating, creator and label, rating it, and closing
/// the player.
class SidekickVideoCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetVideoRating;
    static AptNativeFunction *psMethod_GetCreatorName;
    static AptNativeFunction *psMethod_GetVideoLabel;
    static AptNativeFunction *psMethod_RateVideo;
    static AptNativeFunction *psMethod_LocalizeLabel;
    static AptNativeFunction *psMethod_GetHasRated;
    static AptNativeFunction *psMethod_startloadComplete;
    static AptNativeFunction *psMethod_SetPlayerClosed;

    SidekickVideoCmdTranslator()
    : AptBaseCmdTranslator("SidekickVideo")
    {
    }

    virtual ~SidekickVideoCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetVideoRating(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCreatorName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetVideoLabel(AptValue *pThis, int nParams);

    static AptValue *sMethod_RateVideo(AptValue *pThis, int nParams);

    static AptValue *sMethod_LocalizeLabel(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetHasRated(AptValue *pThis, int nParams);

    static AptValue *sMethod_startloadComplete(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetPlayerClosed(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_SIDEKICKVIDEOCMDTRANSLATOR_H
