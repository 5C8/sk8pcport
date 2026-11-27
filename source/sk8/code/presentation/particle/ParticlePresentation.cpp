// (c) Electronic Arts. All Rights Reserved.
/// \file ParticlePresentation.cpp
/// Sk8::ParticlePresentation: owns the Lion effects manager and the particle controllers, and
/// updates and draws the particle effects each presentation frame.

#include "particlepresentation.h"

#include "particlepresentity.h"
#include "skaterparticlemanager.h"
#include "lionrec/lionrecmanager.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "physics/phystypes.h"
#include "presentation/interfaces/itimecontroller.h"
#include "presentation/presentation.h"
#line 15
static const float LION_MAX_FRAME_DELTA = 15.0f;
static cVarBoolRef kRenderParticleSystems("Render_Settings", "kRenderParticleSystems", "Render Particle Systems", true, NULL);
static cVarBoolRef kRenderDebugParticleWayPoints("Render_Debug_Particle", "kRenderDebugParticleWayPoints", "Show Particle Waypoints", false, NULL);

namespace Sk8 {

/// Number of skater particle controllers (mSkaterPSController).
enum { kNumSkaterParticleControllers = 7 };

/**
  \brief Creates the Lion effects manager and one particle controller per skater, then Init.
*/
// 0x82E45D00
#line 54
ParticlePresentation::ParticlePresentation()
{
    mpLionRECManager = new (kMemCategory_Particles, "LionRECManager", EA::Allocator::MEM_PERM) LionRECManager;
    for (int i = 0; i < kNumSkaterParticleControllers; ++i)
    {
        mSkaterPSController[i] = new (kMemCategory_Particles, "SkaterManager", EA::Allocator::MEM_PERM) Particle::cSkaterParticleManager;
        mSkaterPSController[i]->SetSkaterId(static_cast<unsigned char>(i));
    }
    Init();
}

// 0x82E44B78
#line 64
ParticlePresentation::~ParticlePresentation()
{
    for (int i = 0; i < kNumSkaterParticleControllers; ++i)
    {
        delete mSkaterPSController[i];
    }
    delete mpLionRECManager;
}

/// Resets the frame timing, creates the Lion material scope and initialises the Lion manager.
// 0x82E3E968
#line 74
void ParticlePresentation::Init()
{
    mPrevFrame = -LION_MAX_FRAME_DELTA;
    mPrevDelta = 0.0f;
    mParticleDefManager.Init();
    cInstanceScope *pScope = const_cast<cInstanceScope *>(mParticleDefManager.GetEffectScope());
    mpLionRECManager->Init(pScope, &SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get(), "data\\particles/");
    mUpdated = false;
}

/// Loads the preloaded particle effects into the Lion manager.
// 0x82E44D00
#line 83
void ParticlePresentation::InitParticleDefinitions()
{
    mParticleDefManager.InitPreloadedParticleEffects(*mpLionRECManager);
}

/// Purges every particle controller and the preloaded effects, destroys the Lion material scope and purges the Lion manager.
// 0x82E415D8
#line 88
void ParticlePresentation::Purge()
{
    for (int i = 0; i < kNumSkaterParticleControllers; ++i)
    {
        mSkaterPSController[i]->Purge();
    }
    mWorldPSController.Purge();
    mParticleDefManager.PurgePreloadedParticleEffects(*mpLionRECManager);
    mParticleDefManager.Purge();
    mpLionRECManager->Purge();
    mUpdated = false;
}

/// Kills every live particle effect (the effect definitions stay loaded).
// 0x82E3BF00
#line 100
void ParticlePresentation::Flush()
{
    for (int i = 0; i < kNumSkaterParticleControllers; ++i)
    {
        mSkaterPSController[i]->Purge();
    }
    mWorldPSController.Purge();
    mUpdated = false;
}

/**
  \brief Advances the particle effects by the time of the presentation frames since the last update.
  \param dT  Frame time (unused: the time comes from the presentation time controller's ticks).
*/
// 0x82E41688
#line 110
void ParticlePresentation::Update(float dT)
{
    PROFILE_FUNCTION();

    ITimeController::TimeInfo timeInfo = Presentation::Get()->GetDataSys().GetTimeController()->GetTickCount();
    float frameDelta = static_cast<float>(timeInfo._frame) - mPrevFrame;
    float lionDT;
    if (frameDelta < LION_MAX_FRAME_DELTA && frameDelta > -LION_MAX_FRAME_DELTA)
    {
        lionDT = (timeInfo._delta - mPrevDelta) + frameDelta;
        lionDT *= kUpdateTime;
        lionDT = (lionDT >= 0.0f) ? lionDT : -lionDT;   // replays run backwards
    }
    else
    {
        // A jump in the presentation time (a cut, a replay seek): no particle time passes.
        lionDT = 0.0f;
    }

    if (kRenderParticleSystems && static_cast<GameModule *>(SK8App->GetActiveModule())->IsGameLoaded())
    {
        mWorldPSController.Update(lionDT);
        for (int i = 0; i < kNumSkaterParticleControllers; ++i)
            mSkaterPSController[i]->Update(lionDT);

        // The camera rotation only (Transpose drops the translation): Lion orients its sprites with it.
        rw::math::vpu::Matrix44 camMat(rw::math::vpu::Transpose(Presentation::Get()->GetCameraPresentation().GetMatrix()));
        mpLionRECManager->Update(camMat, lionDT);
        mUpdated = true;
    }

    mPrevFrame = static_cast<float>(timeInfo._frame);
    mPrevDelta = timeInfo._delta;
}

/// Draws the particle effects of the last update (once per update).
// 0x82E3BF78
#line 143
void ParticlePresentation::Draw()
{
    if (kRenderParticleSystems && static_cast<GameModule *>(SK8App->GetActiveModule())->IsGameLoaded() && mUpdated)
    {
        Render::GfxMan->GetMaterialMan().Dispatch(const_cast<cInstanceScope *>(mParticleDefManager.GetEffectScope()), cMaterialManager::DISPATCHFLAG_NOFORCE);
        mpLionRECManager->Draw();
        mUpdated = false;
    }
}

/// Draws the world particle waypoints when kRenderDebugParticleWayPoints is set.
// 0x82E42CD8
#line 152
void ParticlePresentation::DebugDraw()
{
    if (kRenderDebugParticleWayPoints)
    {
        mWorldPSController.DebugDrawWaypoints();
    }
}

} // namespace Sk8
