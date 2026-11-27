// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BootFlowModule: the application module that runs while the boot flow plays its splash screens and
/// movies over the front end.

#include "bootflowmodule.h"

#include "gamemodule.h"
#include "assets/gameassetmanager.h"
#include "fe/fe.h"
#include "juice/skatejuiceextension.h"
#include "main/sk8appman.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/simpres/simthreadbroadcaster.h"
#include "main/splashman.h"

namespace Sk8 {

/** \brief Makes the module: the splash screens show, and the application keeps it until AllowLoseFocus. */
// 0x82BEC2F0
#line 29
BootFlowModule::BootFlowModule() : mCanLoseFocus(false), mbShowSplash(true)
{
#line 33
}

/** \brief Updates the texture processing, the simulation thread's messages, the front end and the splash
    screens (16 ms per update). */
// 0x82BFE4D0
#line 37
void BootFlowModule::Update()
{
    SingletonHolder<cProcessTextureManager, DynamicMemorySingletonTypeTraits<cProcessTextureManager> >::Get().Update();


    SK8App->GetSimThreadBroadcaster().Dispatch();

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.Update(16);

    SK8App->GetSplashMan().Update();
}

/**
  \brief Renders the front end and, until the first movie plays, the splash screens over a black screen
         (the splash screens unload once a movie plays).
  \param dT  The time since the last frame, in seconds.
  \return    True.
*/
// 0x82C08A70
#line 52
bool BootFlowModule::Render(float dT)
{



    SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().UpdateArenaRelease();

    Render::GfxMan->BeginFrame(true);

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

    fe.Render((unsigned int)(dT * 1000.0f));

    if (mbShowSplash)
    {
        Render::GfxMan->SetDefaultState();
        Render::GfxMan->SetClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);
        SK8App->GetSplashMan().Render();

        // The movies take over from the splash screens.
        if (fe.GetMoviePlayer().GetMovieState() == FE::FEMoviePlayer::eMovieState_Playing)
        {
            mbShowSplash = false;
            SK8App->GetSplashMan().Unload();
        }
    }

#line 86
    SK8App->GetPresThreadBroadcaster().Dispatch();
    SingletonHolder<Juice::SkateJuiceExtension, DynamicMemorySingletonTypeTraits<Juice::SkateJuiceExtension> >::Get().DisplayJuiceSessionId();

    Render::GfxMan->EndFrame();

    return true;
}

/** \brief Purges the module: the splash screens must have been unloaded by then. */
// 0x82BEC360
#line 97
void BootFlowModule::Purge()
{
    XCORE_ASSERT(!SK8App->GetSplashMan().IsLoaded());
}

} // namespace Sk8
