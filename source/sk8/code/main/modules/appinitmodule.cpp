// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AppInitModule: the first application module: initializes the application, shows the splash screen
/// while the front end's core components load, and starts the application once the HUD is ready (after
/// at least four seconds).

#include "appinitmodule.h"

#include "gamemodule.h"
#include "assets/gameassetmanager.h"
#include "fe/fe.h"
#include "main/sk8appman.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/simpres/simthreadbroadcaster.h"
#include "main/splashman.h"

/// The splash screen shows for at least this long (milliseconds) before the application starts.
enum { kMinSplashTimeMs = 4000 };

namespace Sk8 {

/** \brief Makes the module: nothing loading, the application may not start yet. */
// 0x82BEC1C8
#line 22
AppInitModule::AppInitModule() : mbLoadingFECoreComponents(false), mbCanStartApp(false)
{
#line 25
}

/** \brief Loading the module initializes the application. */
// 0x82C0B328
#line 30
void AppInitModule::Load() { SK8App->InitApp(); }

/** \brief Nothing to purge. */
// 0x82BEC228
#line 37
void AppInitModule::Purge() { }

/** \brief Gaining focus restarts the splash time. */
// 0x82BEC230
#line 43
void AppInitModule::GainFocus()
{
    mCurrentTime = 0;


    XCORE_SPAM("AppInitModule::GainFocus");

}

/**
  \brief The module may always lose focus.
  \return  True.
*/
// 0x82BEC290
#line 55
bool AppInitModule::LoseFocus()
{

    XCORE_SPAM("AppInitModule::LoseFocus");

    return true;
}

/** \brief Updates the texture processing, the simulation thread's messages and the front end (16 ms per
    update); loads the front end's core components once its templates are registered and allows the
    start once the HUD is ready and the splash has shown long enough; then starts the application. */
// 0x82C0EFD8
#line 65
void AppInitModule::Update()
{
    SingletonHolder<cProcessTextureManager, DynamicMemorySingletonTypeTraits<cProcessTextureManager> >::Get().Update();


    SK8App->GetSimThreadBroadcaster().Dispatch();

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.Update(16);

    mCurrentTime += 16;

    if (fe.AreTemplatesRegistered())
    {
        if (!mbLoadingFECoreComponents)
        {
            fe.LoadCoreComponents();
            mbLoadingFECoreComponents = true;
        }

        // The application starts once the HUD is up and the splash has shown long enough.
        if (fe.GetHudManager().IsHudReady() && mCurrentTime >= kMinSplashTimeMs)
        {
            mbCanStartApp = true;
        }
    }

#line 93
    if (mbCanStartApp && !SK8App->IsAppStarted())
    {

        SK8App->StartApp();
    }
#line 99
}

/**
  \brief Renders the splash screen over a black screen (once the application is initialized, the
         presentation thread's messages and the asset arena releases run first).
  \param dT  The time since the last frame (unused).
  \return    True.
*/
// 0x82C088F8
#line 103
bool AppInitModule::Render(float dT)
{


    if (SK8App->IsAppInitialized())
    {

        SK8App->GetPresThreadBroadcaster().Dispatch();

        SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().UpdateArenaRelease();
    }


    Render::GfxMan->BeginFrame(true);
    Render::GfxMan->SetDefaultState();
    Render::GfxMan->SetClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);


    SK8App->GetSplashMan().Render();


    Render::GfxMan->EndFrame();



    return true;
}

} // namespace Sk8
