// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The shot manager of the game camera: picks shots from the choices the camera graph offers and runs the
/// transitions between them. The #line directives put the XCORE_PRINT/XCORE_SPAM calls on the binary's lines.

#include "shotmanager.h"

#include "gamecameracontroller.h"
#include "gamecameraparameters.h"
#include "shotdatabase.h"
#include "shotdefinition.h"
#include "rw/math/vpu.h"
#include "scaffold/core/confman/consolevar.h"

#include <xboxmath.h>
SK8_MOD_highcam(namespace Mods { namespace HighCam { const char *ShotNameFor(const char *name, Sk8::Camera::ShotManager *manager); void UpdateShotManager(Sk8::Camera::ShotManager *manager, Sk8::Camera::GameCameraController *controller, float dT); } })  // MOD(highcam) HC3 / HC4

namespace Sk8 {
namespace Camera {

// Defined (static) in GameCameraController.cpp, which the camera_lib unity build includes before this file.
extern cVarBoolRef kbShowBlendDebug;

/**
  \brief Loads the shot database and makes the previous, snapshot and interpolated shot instances; no current shot.
  \param parameters            The game camera parameters.
  \param gameCameraController  The controller the shots evaluate against.
  \param filename              The shot database file.
*/
// 0x829A9D30
ShotManager::ShotManager(const GameCameraParameters *parameters, GameCameraController *gameCameraController, const char *filename)
: mParameters(parameters),
  mGameCameraController(gameCameraController),
  mCurrentShot(NULL),
  mTransitionDuration(-1.0f),
  mNextTransitionDuration(-1.0f),
  mInstantShotChange(false)
{
    mShotDatabase = new (kMemCategory_Camera, "Sk8::Camera::ShotDatabase", EA::Allocator::MEM_PERM) ShotDatabase();
    mShotDatabase->Load(filename);

    mPreviousShot.reset(new (kMemCategory_Camera, "ShotInstance", EA::Allocator::MEM_PERM) ShotInstance(mShotDatabase));
    mSnapshot.reset(new (kMemCategory_Camera, "ShotInstance", EA::Allocator::MEM_PERM) ShotInstance(mShotDatabase));
    mInterpolatedShot.reset(new (kMemCategory_Camera, "InterpolatedShotInstance", EA::Allocator::MEM_PERM) InterpolatedShotInstance(mShotDatabase));
}

/**
  \brief Deletes the previous, snapshot and interpolated shot instances (the scoped pointers; the current shot and
         the shot database are not freed).
*/
// 0x8299EC98
ShotManager::~ShotManager()
{
}

/**
  \brief Changes to the named shot of the database.
  \param name  The shot name.
*/
// 0x829A9F68
void ShotManager::SetShot(const char *name)
{
    SetShot(mShotDatabase->FindShot(name));
}

/**
  \brief Changes to a shot definition (a new instance of it), unless the current shot already plays it.
  \param newShot  The shot definition.
*/
// 0x829A7E88
void ShotManager::SetShot(ShotDefinition *newShot)
{
    if (GetCurrentShot() == NULL || GetCurrentShot()->GetShotDefinitionConst() != newShot)
    {
        ShotInstance *shotInstance = new (kMemCategory_Camera, "ShotInstance", EA::Allocator::MEM_PERM) ShotInstance(mShotDatabase, newShot);
        shotInstance->Clone(newShot);
        SetShot(shotInstance);
    }
}

/**
  \brief Makes a shot instance current (the manager takes ownership) unless it plays the current shot's definition:
         the previous shot and the snapshot become the interpolated shot (the first shot: the new shot itself,
         changed to instantly), the old current shot is deleted, and the transition to the new shot starts (its own
         transition duration, or the one MakeShotChoice set).
  \param newShot  The shot instance (NULL: no change).
*/
// 0x829A6148
void ShotManager::SetShot(ShotInstance *newShot)
{
    if (newShot == NULL)
    {
        return;
    }

    const ShotDefinition *newDefinition = newShot->GetShotDefinitionConst();
    const ShotDefinition *currentDefinition = NULL;
    if (mCurrentShot != NULL)
    {
        currentDefinition = mCurrentShot->GetShotDefinitionConst();
    }

    if (newDefinition == currentDefinition)
    {
        return;
    }

    mGameCameraController->DebugDrawShotChange(newShot);

    bool instantShotChange = mInstantShotChange;

    if (mCurrentShot != NULL)
    {
        // Transition from wherever the camera is now: the interpolated shot.
        mPreviousShot->Clone(mInterpolatedShot.get());
        mSnapshot->Clone(mInterpolatedShot.get());
        mGameCameraController->OnShotChanged();
        delete mCurrentShot;
    }
    else
    {
        mPreviousShot->Clone(newShot);
        mSnapshot->Clone(newShot);
        instantShotChange = true;
    }

    mCurrentShot = newShot;
    newShot->Activate(mShotDatabase, mInterpolatedShot.get());
    mInterpolatedShot->SetNewTransition(mPreviousShot.get(), mCurrentShot, instantShotChange);

    // A duration MakeShotChoice set is used once.
    if (mNextTransitionDuration >= 0.0f)
    {
        mTransitionDuration = mNextTransitionDuration;
        mNextTransitionDuration = -1.0f;
    }
    else
    {
        mTransitionDuration = mCurrentShot->GetTransitionDuration();
        SK8_MOD_highcam(mTransitionDuration = ::Mods::HighCam::TransitionTime(this, currentDefinition, newDefinition, mTransitionDuration);)  // MOD(highcam) HC5: Skate 3 high graph transitionOut
    }

    UpdateTime(mGameCameraController, 0.0f, false);
    mGameCameraController->ShotChangedCallback();
}

/**
  \brief Removes every shot choice.
*/
// 0x82995010
void ShotManager::ClearShotChoices()
{
    mShotChoices.clear();
}

/**
  \brief Offers a shot to the next MakeShotChoice.
  \param shot  The shot definition (NULL: ignored).
*/
// 0x829A9FB8
void ShotManager::AddShotChoice(ShotDefinition *shot)
{
    if (shot != NULL)
    {
        mShotChoices.push_back(shot);
    }
}

/**
  \brief Offers the named shot of the database to the next MakeShotChoice.
  \param name  The shot name (an unknown name is reported and ignored).
*/
// 0x829AA040
void ShotManager::AddShotChoice(const char *name)
{
    SK8_MOD_highcam(name = ::Mods::HighCam::ShotNameFor(name, this);)  // MOD(highcam) HC3: the high shot for the low one
    ShotDefinition *shot = mShotDatabase->FindShot(name);

    if (shot == NULL)
    {
#line 140
        XCORE_SPAM("Camera: Could not find shot \"%s\".", name);
    }

    AddShotChoice(shot);
}

/**
  \brief Changes to the shot choice the controller scores lowest (a single choice without scoring); the choices
         stay until ClearShotChoices.
  \param transitionOutTime  The transition duration to the chosen shot (0 or less: the shot's own).
*/
// 0x829AA108
void ShotManager::MakeShotChoice(const float transitionOutTime)
{
    ShotDefinition *bestShot = NULL;

    if (mShotChoices.size() == 1)
    {
        bestShot = mShotChoices[0];
    }
    else
    {
        float bestScore = rw::math::fpu::MAX_FLOAT;

#line 160
        XCORE_PRINT("Camera", "Start----------------\n");

        for (unsigned int choice = 0; choice < mShotChoices.size(); ++choice)
        {
            ShotDefinition *shot = mShotChoices[choice];
            const float score = mGameCameraController->EvaluateShotChoice(shot);

#line 169
            XCORE_PRINT("Camera", "  %s: %0.3f\n", shot->GetName(), score);

            if (score < bestScore)
            {
                bestScore = score;
                bestShot = shot;
            }
        }

#line 178
        XCORE_PRINT("Camera", "End----------------\n");
    }

    if (bestShot != NULL)
    {
        SetShot(bestShot);

        if (transitionOutTime > 0.0f)
        {
            mNextTransitionDuration = transitionOutTime;
        }
    }
    else
    {
#line 192
        XCORE_SPAM("Camera: No shot choices were presented.");
    }
}

/**
  \brief Updates the interpolated shot (the blend from the previous to the current shot at GetInterpolationAmount).
  \param controller  The game camera controller.
  \param dT          The frame time (seconds).
  \param shotEditor  Whether the shot editor drives the camera.
  \return            Whether the transition is still running (false without a current shot).
*/
// 0x8299ED68
bool ShotManager::UpdateTime(GameCameraController *controller, float dT, bool shotEditor)
{
    SK8_MOD_highcam(::Mods::HighCam::UpdateShotManager(this, controller, dT);)  // MOD(highcam) HC4: re-choose when the option changed
    if (!mPreviousShot || mCurrentShot == NULL)
    {
        return false;
    }

    mInterpolatedShot->UpdateInterpolated(controller, dT, shotEditor, GetInterpolationAmount(), kbShowBlendDebug);
    return mInterpolatedShot->GetTimeSinceTransition() < mTransitionDuration;
}

/**
  \brief The transition progress as an S curve: 0 at the shot change to 1 at the transition duration.
  \return  The interpolation amount (0..1).
*/
// 0x8297E430
float ShotManager::GetInterpolationAmount()
{
    const float progress = rw::math::fpu::Clamp(mInterpolatedShot->GetTimeSinceTransition() / mTransitionDuration, 0.0f, 1.0f);

    // Sin over [-PI / 2, PI / 2] mapped to 0..1 (two statements, as the binary's multiply-add).
    float interpolation = rw::math::vpu::Sin(rw::math::vpu::VecFloat(progress * rw::math::fpu::PI - rw::math::fpu::HALF_PI));
    interpolation *= 0.5f;
    interpolation += 0.5f;
    return interpolation;
}

/**
  \brief Whether the transition to the current shot is still running.
*/
// 0x8297E4E0
bool ShotManager::IsInterpolating() const
{
    return mInterpolatedShot->GetTimeSinceTransition() < mTransitionDuration;
}

/**
  \brief Ends the transition: the previous and interpolated shots become the current shot.
*/
// 0x82995020
void ShotManager::CompleteInterpolation()
{
    if (mCurrentShot != NULL)
    {
        mPreviousShot->Clone(mCurrentShot);
        mInterpolatedShot->Clone(mCurrentShot);
        mInterpolatedShot->FinishInterpolation();
    }
}

} // namespace Camera
} // namespace Sk8
