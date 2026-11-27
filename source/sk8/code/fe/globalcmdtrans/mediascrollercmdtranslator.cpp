// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::MediaScrollerCmdTranslator: the "mediascrollertrans" Apt command translator, through which the Flash
/// media scroller pages through the front end's picture thumbnails.

#include "mediascrollercmdtranslator.h"

#include "aptvaluefactory.h"
#include "AptValue/aptinteger.h"
#include "fe/fe.h"

namespace Sk8 {
namespace FE {

/// The front-end manager singleton (owner of the picture thumbnails).
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;

AptNativeFunction *MediaScrollerCmdTranslator::psMethod_GetNumThumbnails;
AptNativeFunction *MediaScrollerCmdTranslator::psMethod_UnloadThumbnails;
AptNativeFunction *MediaScrollerCmdTranslator::psMethod_MoveView;
AptNativeFunction *MediaScrollerCmdTranslator::psMethod_GetViewStartIndex;

// 0x837C2580
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void MediaScrollerCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetNumThumbnails);
    APT_REGISTER_METHOD(UnloadThumbnails);
    APT_REGISTER_METHOD(MoveView);
    APT_REGISTER_METHOD(GetViewStartIndex);
}

// 0x837C2670
/**
  \brief The number of pictures the scroller can show.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *MediaScrollerCmdTranslator::sMethod_GetNumThumbnails(AptValue *pThis, int nParams)
{
    return AptInteger::Create(TheFrontEndManager::Get().GetPicture()->GetNumPictures());
}

// 0x837C26A8
/**
  \brief Unloads the thumbnails (resets the front end's pictures).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MediaScrollerCmdTranslator::sMethod_UnloadThumbnails(AptValue *pThis, int nParams)
{
    TheFrontEndManager::Get().GetPicture()->Reset();
    return AptValueFactory::CreateUndefined();
}

// 0x837C26E0
/**
  \brief Moves the scroller's view.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the number of pictures to move by.
  \return         Undefined.
*/
AptValue *MediaScrollerCmdTranslator::sMethod_MoveView(AptValue *pThis, int nParams)
{
    int offset = GetIntParam(0);
    TheFrontEndManager::Get().GetPicture()->MoveView(offset);
    return AptValueFactory::CreateUndefined();
}

// 0x837C2738
/**
  \brief The index of the first picture in the scroller's view.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The index as an integer.
*/
AptValue *MediaScrollerCmdTranslator::sMethod_GetViewStartIndex(AptValue *pThis, int nParams)
{
    int viewIndex = TheFrontEndManager::Get().GetPicture()->GetViewStartIndex();
    return AptValueFactory::CreateInteger(viewIndex);
}

} // namespace FE
} // namespace Sk8
