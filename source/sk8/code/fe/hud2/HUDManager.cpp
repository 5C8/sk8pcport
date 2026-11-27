// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::HUD::HUDManager2: owns the HUD2 components (made by HUDFactory), loads and unloads them on request
/// (a request waits until the component's current load or unload has finished), updates and shows them.

#include "hudmanager.h"

#include "ihudcomponent.h"
#include "fe/hud2/components/minimapiconmanager.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace HUD {

// The #line directives put the functions on their PDB lines, so the asserts pass the binary's __LINE__.

// 0x838292E0
/**
  \brief Creates the manager: visible, not initialized, no components and no requests yet.
*/
#line 20
HUDManager2::HUDManager2()
    : mVisible(true), mIsInitialized(false), mHUDBaseID(-1)
{
    for (int i = 0; i < eHUDComponent_Count; ++i)
    {
        mHUDComponents[i] = NULL;
        mHUDRequests[i] = eHUDRequest_None;
    }
}

// 0x83829378
/**
  \brief Destroys the manager and its components (Shutdown).
*/
#line 30
HUDManager2::~HUDManager2()
{
    Shutdown();
}

// 0x838293B0
/**
  \brief Creates every component once and loads the preloaded ones.
*/
#line 35
void HUDManager2::Init()
{
    if (mIsInitialized)
        return;

    for (int i = 0; i < eHUDComponent_Count; ++i)
    {
        mHUDComponents[i] = mHUDFactory.CreateHUDComponent(static_cast<eHUDComponent>(i));
        mHUDRequests[i] = eHUDRequest_None;

        // Preloaded components stay loaded for the whole game.
        if (mHUDComponents[i]->IsPreloaded())
        {
            Load(static_cast<eHUDComponent>(i));
        }
    }

    mIsInitialized = true;
}

// 0x838294A8
/**
  \brief Unloads every component that is not preloaded, on the way back to the front end.
*/
#line 55
void HUDManager2::ExitToFE()
{
    if (!mIsInitialized)
        return;

    // The preloaded components stay loaded in the front end.
    for (int i = 0; i < eHUDComponent_Count; ++i)
    {
        XCORE_ASSERT(mHUDComponents[i] != NULL);

        if (!mHUDComponents[i]->IsPreloaded())
        {
            Unload(static_cast<eHUDComponent>(i));
        }
    }
}

// 0x83829590
/**
  \brief Deletes the components (IHUDComponent has no virtual destructor: only the memory is freed).
*/
#line 72
void HUDManager2::Shutdown()
{
    if (!mIsInitialized)
        return;

    for (int i = 0; i < eHUDComponent_Count; ++i)
    {
        if (mHUDComponents[i] != NULL)
            delete mHUDComponents[i];
    }

    mIsInitialized = false;
}

// 0x83829638
/**
  \brief A component.
  \param hudComponent  The component, below eHUDComponent_Count.
  \return              The component.
*/
#line 86
IHUDComponent &HUDManager2::GetHUD(eHUDComponent hudComponent)
{
    XCORE_ASSERT(hudComponent >= 0 && hudComponent < eHUDComponent_Count);

    return *mHUDComponents[hudComponent];
}

// 0x838296A8
/**
  \brief A component (const).
  \param hudComponent  The component, below eHUDComponent_Count.
  \return              The component.
*/
#line 93
const IHUDComponent &HUDManager2::GetHUD(eHUDComponent hudComponent) const
{
    XCORE_ASSERT(hudComponent >= 0 && hudComponent < eHUDComponent_Count);

    return *mHUDComponents[hudComponent];
}

// 0x83829718
/**
  \brief Loads a component now if it is not loaded, or asks for a load once its unload has finished.
  \param hudComponent  The component, below eHUDComponent_Count.
*/
#line 100
void HUDManager2::Load(eHUDComponent hudComponent)
{
    XCORE_ASSERT(hudComponent >= 0 && hudComponent < eHUDComponent_Count);

    IHUDComponent *hud = mHUDComponents[hudComponent];

    if (hud->GetLoadState() == eHUDLoadState_NotLoaded)
    {
        hud->Load();
    }
    else if (hud->GetLoadState() != eHUDLoadState_Loaded)
    {
        mHUDRequests[hudComponent] = eHUDRequest_Load;
    }
}

// 0x83829800
/**
  \brief Unloads a loaded component now, or asks for an unload once its load has finished.
  \param hudComponent  The component, below eHUDComponent_Count.
*/
#line 116
void HUDManager2::Unload(eHUDComponent hudComponent)
{
    XCORE_ASSERT(hudComponent >= 0 && hudComponent < eHUDComponent_Count);

    IHUDComponent *hud = mHUDComponents[hudComponent];

    if (hud->GetLoadState() == eHUDLoadState_Loaded)
    {
        hud->Unload();
    }
    else if (hud->GetLoadState() != eHUDLoadState_NotLoaded)
    {
        mHUDRequests[hudComponent] = eHUDRequest_Unload;
    }
}

// 0x838298E8
/**
  \brief Carries out the pending requests whose components have finished loading or unloading, then
         updates the loaded, visible components.
  \param dT  Elapsed time.
*/
#line 133
void HUDManager2::Update(unsigned int dT)
{
    for (int i = 0; i < eHUDComponent_Count; ++i)
    {
        IHUDComponent *hud = mHUDComponents[i];

        if (mHUDRequests[i] == eHUDRequest_Load && hud->GetLoadState() == eHUDLoadState_NotLoaded)
        {
            mHUDRequests[i] = eHUDRequest_None;
            hud->Load();
        }
        else if (mHUDRequests[i] == eHUDRequest_Unload && hud->GetLoadState() == eHUDLoadState_Loaded)
        {
            mHUDRequests[i] = eHUDRequest_None;
            hud->Unload();
        }

        if (hud->GetLoadState() == eHUDLoadState_Loaded && hud->IsVisible())
        {
            hud->Update(dT);
        }
    }
}

// 0x83829A88
/**
  \brief Shows or hides the loaded and loading components. mVisible is compared but never set here (as in
         the binary), so after the constructor only a call with false does anything.
  \param show  Show (true) or hide.
*/
#line 157
void HUDManager2::Show(bool show)
{
    if (mVisible == show)
        return;

    for (int i = 0; i < eHUDComponent_Count; ++i)
    {
        IHUDComponent *hud = mHUDComponents[i];

        if (hud->GetLoadState() == eHUDLoadState_Loaded || hud->GetLoadState() == eHUDLoadState_Loading)
        {
            hud->Show(show);
        }
    }
}

} // namespace HUD
} // namespace Sk8
