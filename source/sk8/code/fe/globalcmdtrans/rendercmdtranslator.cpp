// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::RenderCmdTranslator: the "Render" Apt command translator, which lets the Flash screens turn the
/// front end's render effect on and off.

#include "rendercmdtranslator.h"

#include "aptvaluefactory.h"
#include "fe/fe.h"

namespace Sk8 {
namespace FE {

/// The front-end manager singleton (owner of the render effect).
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;

AptNativeFunction *RenderCmdTranslator::psMethod_SetEffect;

// 0x837C8380
/**
  \brief Creates the translator's native function and registers it under its ActionScript name.
*/
void RenderCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(SetEffect);
}

// 0x837C83D8
/**
  \brief Turns the front end's render effect on or off.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is whether the effect is on.
  \return         Undefined.
*/
AptValue *RenderCmdTranslator::sMethod_SetEffect(AptValue *pThis, int nParams)
{
    FrontEndManager &fe = TheFrontEndManager::Instance();

    bool ready = GetBoolParam(0);
    fe.EnableRenderEffect(ready);

    return AptValueFactory::CreateUndefined();
}

} // namespace FE
} // namespace Sk8
