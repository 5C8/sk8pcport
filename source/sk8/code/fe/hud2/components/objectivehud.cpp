// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::HUD::ObjectiveHUD: showing, hiding and refreshing the objective HUD's Apt screen.

#include "objectivehud.h"

#include "fe/fe.h"

namespace Sk8 {
namespace HUD {

/// The front-end manager singleton (sets the HUD screen's state).
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > TheFrontEndManager;

/// Screen states the objective HUD's Apt screen understands (FrontEndManager::SetScreenState).
enum
{
    kObjectiveScreenState_Show = 1,
    kObjectiveScreenState_Hide = 2,
    kObjectiveScreenState_Refresh = 3,
};

// 0x8382FD20
/**
  \brief Creates the objective HUD on its Apt screen; no objective has failed yet.
*/
ObjectiveHUD::ObjectiveHUD()
: AptHUDComponent(Sk8::FE::eSk8FEScreenState_ObjectiveHUD), mFailed(false)
{
}

// 0x8382FD70
/**
  \brief Shows or hides the loaded screen; nothing happens while it is not loaded or already in that state.
  \param show  true to show the screen, false to hide it.
*/
void ObjectiveHUD::Show(bool show)
{
    if (mLoadState != eHUDLoadState_Loaded)
        return;

    if (mVisible == show)
        return;

    if (show)
        TheFrontEndManager::Instance().SetScreenState(mScreenId, kObjectiveScreenState_Show);
    else
        TheFrontEndManager::Instance().SetScreenState(mScreenId, kObjectiveScreenState_Hide);

    mVisible = show;
}

// 0x8382FE18
/**
  \brief Tells the visible screen to redraw its contents.
*/
void ObjectiveHUD::Refresh()
{
    if (mVisible)
        TheFrontEndManager::Instance().SetScreenState(mScreenId, kObjectiveScreenState_Refresh);
}

// 0x8382FE68
/**
  \brief Clears the failed flag.
*/
void ObjectiveHUD::Clear()
{
    mFailed = false;
}

// 0x8382FE80
/**
  \brief Per-frame update; the objective HUD has nothing to do.
  \param dT  Frame time.
*/
void ObjectiveHUD::Update(unsigned int dT)
{
}

} // namespace HUD
} // namespace Sk8
