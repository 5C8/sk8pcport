// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The shot manager of the game camera: picks shots from the choices the camera graph offers and runs the
/// transitions between them.

#ifndef CAMERA_CONTROLLERS_GAME_SHOTMANAGER_H
#define CAMERA_CONTROLLERS_GAME_SHOTMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "shotinstance.h"
#include "EASTL/fixed_vector.h"
#include "EASTL/scoped_ptr.h"

namespace Sk8 {
namespace Camera {

class GameCameraController;
struct GameCameraParameters;
class ShotDatabase;
class ShotDefinition;

/// Chooses the camera shot (from the shot choices the camera graph adds, MakeShotChoice) and transitions to it:
/// the current, previous, snapshot and interpolated shot instances.
class ShotManager
{
    typedef eastl::fixed_vector<ShotDefinition *,10,1,eastl::allocator> ShotDefinitionVector;
    const GameCameraParameters *mParameters;
    GameCameraController *mGameCameraController;
    ShotDatabase *mShotDatabase;
    eastl::fixed_vector<ShotDefinition *,10,1,eastl::allocator> mShotChoices;
    ShotInstance *mCurrentShot;
    float mTransitionDuration;
    float mNextTransitionDuration;
    eastl::scoped_ptr<ShotInstance,eastl::smart_ptr_deleter<ShotInstance> > mPreviousShot;
    eastl::scoped_ptr<ShotInstance,eastl::smart_ptr_deleter<ShotInstance> > mSnapshot;
    eastl::scoped_ptr<InterpolatedShotInstance,eastl::smart_ptr_deleter<InterpolatedShotInstance> > mInterpolatedShot;
    bool mInstantShotChange;

public:
    ShotManager(const GameCameraParameters *parameters, GameCameraController *gameCameraController, const char *filename);

    ~ShotManager();

    void SetShot(const char *name);

    void SetShot(ShotDefinition *newShot);

    void SetShot(ShotInstance *newShot);

    void ClearShotChoices();

    void AddShotChoice(const char *name);

    void AddShotChoice(ShotDefinition *shot);

    void MakeShotChoice(const float transitionOutTime);

    const ShotInstance *GetInterpolatedShot() const
    {
        return mInterpolatedShot.get();
    }

    const ShotInstance *GetPreviousShot() const
    {
        return mPreviousShot.get();
    }

    ShotInstance *GetCurrentShot()
    {
        return mCurrentShot;
    }

    const ShotInstance *GetCurrentShot() const;

    ShotInstance *GetSnapShot()
    {
        return mSnapshot.get();
    }

    float GetTimeSinceLastTransition() const
    {
        return mInterpolatedShot->GetTimeSinceTransition();
    }

    float GetInterpolationAmount();

    void CompleteInterpolation();

    bool UpdateTime(GameCameraController *controller, float dT, bool shotEditor);

    const ShotDatabase *GetShotDatabase() const
    {
        return mShotDatabase;
    }

    ShotDatabase *GetShotDatabase()
    {
        return mShotDatabase;
    }

    float GetTransitionDuration() const
    {
        return mTransitionDuration;
    }

    bool IsInterpolating() const;

    void SetInstantShotChange(const bool on)
    {
        mInstantShotChange = on;
    }
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_SHOTMANAGER_H
