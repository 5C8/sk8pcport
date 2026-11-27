// (c) Electronic Arts. All Rights Reserved.

/// \file
/// InstallModule: the application module that installs the game data to the hard disk cache behind the
/// splash screen, then hands over to AppInitModule (the background install goes on).

#include "installmodule.h"

#include "appinitmodule.h"
#include "gamemodule.h"
#include "main/hdcacheman.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/simpres/presthreadmsgs.h"
#include "main/sk8appman.h"
#include "main/splashman.h"
#include "render/texturepackmanager.h"

namespace Sk8 {

/** \brief Makes the module: the hard disk cache is not mounted yet. */
// 0x82BEC070
#line 24
InstallModule::InstallModule() : mInstallState(kState_PreMount), mbLoseFocusAllowed(false), mbDiskEjected(false)
{
#line 27
}

/** \brief Loads the splash screen: waits until its textures are in (the presentation thread's messages keep
    being dispatched meanwhile). */
// 0x82BFE2E8
#line 31
void InstallModule::Load()
{

    SK8App->GetSplashMan().Load();
    while (SingletonHolder<cTexturePackManager, DynamicMemorySingletonTypeTraits<cTexturePackManager> >::Get().IsPendingRequests())
    {


        SK8App->GetPresThreadBroadcaster().Dispatch();
        EA::Thread::ThreadSleep(1);
    }
    SK8App->GetSplashMan().Update();
    XCORE_ASSERT(SK8App->GetSplashMan().IsLoaded());
}

/** \brief Gaining focus only logs. */
// 0x82BEC0C0
#line 48
void InstallModule::GainFocus()
{

    XCORE_SPAM("InstallModule::GainFocus");

}

/**
  \brief The module may always lose focus.
  \return  True.
*/
// 0x82BEC118
#line 58
bool InstallModule::LoseFocus()
{

    XCORE_SPAM("InstallModule::LoseFocus");

    return true;
}

/** \brief Steps the install: mounts the cache drive, starts the install, waits for the pre-install (when
    the cache still needs it), then starts AppInitModule while the background install runs. */
// 0x82C085D8
#line 69
void InstallModule::Update()
{
    switch (mInstallState)
    {
        case kState_PreMount:


            SK8App->GetHDCacheMan().MountDrive();
            mInstallState = kState_Mounted;
            break;

        case kState_Mounted:
#line 82
            SK8App->GetHDCacheMan().Install();
            mInstallState = kState_PreInstallStart;
            break;

        case kState_PreInstallStart:
#line 89
            if (SK8App->GetHDCacheMan().IsInstallReady())
            {
                // A cache that is pre-installed already goes straight to the background install.
                float percent;
                mInstallState = SK8App->GetHDCacheMan().IsPreInstallDone(percent) ? kState_BackgroundInstalling : kState_PreInstalling;
            }
            break;

        case kState_PreInstalling:
        {
#line 111
            float percent;
            if (SK8App->GetHDCacheMan().IsPreInstallDone(percent))
            {
                mInstallState = kState_PreInstallEnd;
            }
            break;
        }

        case kState_PreInstallEnd:
#line 121
            mInstallState = kState_BackgroundInstalling;
            break;

        default:
            // Background install: the application initializes meanwhile (once no module is loading).
#line 129
            if (SK8App->GetNextModule() == NULL)
            {
                xcore::ConsolePrintFunction("InstallModule::SetNextModule AppInitModule\n");
                SK8App->SetNextModule(new (kMemCategory_System, "AppInitModule", 0) AppInitModule());
            }
            break;
    }
#line 140
}

/**
  \brief Renders the splash screen over a black screen.
  \param dT  The time since the last frame (unused).
  \return    True.
*/
// 0x82C087F8
#line 144
bool InstallModule::Render(float dT)
{


    Render::GfxMan->BeginFrame(true);
    Render::GfxMan->SetDefaultState();
    Render::GfxMan->SetClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);


    SK8App->GetSplashMan().Render();


    Render::GfxMan->EndFrame();



    return true;
}

/**
  \brief The install shows no progress bar of its own (the splash screen covers it).
  \return  True.
*/
// 0x82BEC178
#line 199
bool InstallModule::CreateProgressBar()
{
    return true;
}

/**
  \brief No progress bar to update.
  \param fPercent  The install progress (unused).
*/
// 0x82BEC188
#line 217
void InstallModule::UpdateProgressBar(float fPercent) { }

/** \brief No progress bar to destroy. */
// 0x82BEC190
#line 226
void InstallModule::DestroyProgressBar() { }

/** \brief The disc was ejected during the install. */
// 0x82BEC198
#line 232
void InstallModule::OnDiskEject()
{
    mbDiskEjected = true;
#line 240
}

/** \brief The disc is back. */
// 0x82BEC1A8
#line 245
void InstallModule::OnDiskRecover()
{
    mbDiskEjected = false;
#line 255
}

/**
  \brief No progress bar message.
  \return  NULL.
*/
// 0x82BEC1B8
#line 301
const char *InstallModule::GetProgressBarMsgString()
{
    return NULL;
}

} // namespace Sk8
