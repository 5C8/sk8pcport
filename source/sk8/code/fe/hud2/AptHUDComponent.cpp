// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::HUD::AptHUDComponent: loading and unloading of the Apt screen behind a HUD component.

#include "apthudcomponent.h"

#include "fe/fe.h"

namespace Sk8 {
namespace HUD {

/// The front-end manager singleton (opens and destroys the HUD screens).
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > TheFrontEndManager;

// The #line directive puts Unload on its PDB lines, so its assert passes the binary's __LINE__.

// 0x83829B60
/**
  \brief Creates the component for an Apt screen; the screen is not loaded yet.
  \param flashScreen  The Apt screen that draws the component.
*/
AptHUDComponent::AptHUDComponent(Sk8::FE::eSk8FEScreenState flashScreen)
: mFlashScreen(flashScreen), mLoadState(eHUDLoadState_NotLoaded), mScreenId(-1), mVisible(false), mScreenCallBack()
{
}

// 0x83829BE0
/**
  \brief Opens the component's screen on the HUD layer; OnScreenLoadedCallBack completes the load.
*/
void AptHUDComponent::Load()
{
#if defined(SK8_PC)
    // TODO(data): the zd executable's HUD2 movies (hud2/minimap.swf, hudtimer, hudobjective2,
    // testhud) are not in the shipped screens.big. Opening one anyway leaves its screen load
    // pending for ever: FrontEndManager::OpenScreen counted it in bobhack, which then never drops
    // to 0, and bobhack != 0 ("the front end is loading") stops cGameAssetManager::Update from
    // running the world stream system: the game load waits for the world for ever. A movie that
    // is not there is not opened; the component stays unloaded (it is never shown).
    {
        const char *screenUrl = Sk8::FE::gScreenTemplate[mFlashScreen].mScreenUrl;
        char path[256];
        rw::core::stdc::Snprintf(path, sizeof(path), "data\\fe\\source\\screens\\%s", screenUrl);
        char *dot = strrchr(path, '.');
        if (dot != NULL)
            rw::core::stdc::StringCopy(dot, ".apt");
        for (char *p = path; *p; ++p)
            if (*p == '/')
                *p = '\\';
        typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > FileLoaderHolder;
        if (!FileLoaderHolder::Get().FileExists(path))
        {
            xcore::ConsolePrintFunction("[sk8pc] HUD2: %s is not in the data: component not loaded\n", path);
            return;
        }
    }
#endif
    mScreenCallBack.SetCallBackObject(this);
    mScreenCallBack.SetLoadedCallBack(AptHUDComponent::OnScreenLoadedCallBack);

    Sk8::FE::FrontEndManager &fe = TheFrontEndManager::Instance();
    fe.OpenScreen(mFlashScreen, &mScreenCallBack, Sk8::FE::HUD_SCREEN_LAYER);

    mLoadState = eHUDLoadState_Loading;
}

// 0x83829C60
/**
  \brief Hides the component and destroys its loaded screen.
*/
#line 28
void AptHUDComponent::Unload()
{
    XCORE_ASSERT(mScreenId != -1);

    Show(false);

    Sk8::FE::FrontEndManager &fe = TheFrontEndManager::Instance();
    fe.DestroyScreen(mScreenId);

    mScreenId = -1;
    mLoadState = eHUDLoadState_NotLoaded;
}

// 0x83829CF8
/**
  \brief Per-frame update; an Apt component has nothing to do.
  \param dT  Frame time.
*/
void AptHUDComponent::Update(unsigned int dT)
{
}

// 0x83829D08
/**
  \brief Screen-loaded callback: stores the new screen's id in the component and marks it loaded.
  \param screenId  Id of the loaded screen.
  \param pObject   The AptHUDComponent that opened the screen.
*/
void AptHUDComponent::OnScreenLoadedCallBack(int screenId, void *pObject)
{
    AptHUDComponent *hudComponent = static_cast<AptHUDComponent *>(pObject);

    hudComponent->mScreenId = screenId;
    hudComponent->mLoadState = eHUDLoadState_Loaded;
}

} // namespace HUD
} // namespace Sk8
