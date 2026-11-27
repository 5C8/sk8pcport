// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The shot instances of the game camera: a shot definition being played (blended from up to five shots) and the
/// interpolated shot that carries the transition from one shot to the next.

#ifndef CAMERA_CONTROLLERS_GAME_SHOTINSTANCE_H
#define CAMERA_CONTROLLERS_GAME_SHOTINSTANCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ShotParameterCollection.h"

namespace Sk8 {
namespace Camera {

class GameCameraController;
class ShotDatabase;
class ShotDefinition;

/// A shot being played: its parameters (a copy of the shot definition's, blended from the blend shots by the blend
/// amount) and whether it is the snapshot proxy.
class ShotInstance : public ShotParameterCollection
{
    ShotInstance *mBlendShots[5];
    ShotDefinition *mShotDefinition;
    float mBlendAmount;
    bool mIsSnapshot;

public:
    ShotInstance(ShotDatabase *shotDatabase, ShotDefinition *shotDefinition);

    ShotInstance(ShotDatabase *shotDatabase);

    virtual ~ShotInstance();

    void Init();

    virtual const char *GetName() const;

    const ShotDefinition *GetShotDefinitionConst() const
    {
        return mShotDefinition;
    }

    void Activate(ShotDatabase *shotDatabase, ShotInstance *previousShot);

    virtual void Update(GameCameraController *controller, const float dT, bool shotEditor, bool showBlendDebug);

    void GetBlendShots(ShotInstance **shotA, ShotInstance **shotB, float &interpolation) const;

    float GetBlendAmount() const;

    float GetBlendRawValue(GameCameraController *controller, const float dT);

    void SetShotDefinition(ShotDefinition *shotDefinition);

    void DrawParameterValues(GameCameraController *controller) const;

protected:
    void UpdateSnapToReferencePoint(const ShotInstance *shotTo);

private:
    ShotDefinition *GetShotDefinition()
    {
        return mShotDefinition;
    }

    void UpdateBlended(GameCameraController *controller, const float dT, bool shotEditor, bool showBlendDebug);

    void UpdateBlendAmount(GameCameraController *controller, const float dT);

    void UpdateSnapshotPointerInBlend(GameCameraController *controller);

    BlendTypeID GetBlendTypeID() const;

    void DebugDrawHeading(Math::Angle heading, xcore::tRGBA rgba, const char *text);
};

/// The shot the camera uses during a transition: interpolates the parameters from one shot instance to the next.
class InterpolatedShotInstance : public ShotInstance
{
    ShotInstance *mShotFrom;
    ShotInstance *mShotTo;
    float mTimeSinceTransition;

public:
    // 0x829A6EE0 (the ShotInstance constructor inlined)
    InterpolatedShotInstance(ShotDatabase *shotDatabase)
    : ShotInstance(shotDatabase)
    {
    }

    void SetNewTransition(ShotInstance *shotFrom, ShotInstance *shotTo, bool instant);

    void UpdateInterpolated(GameCameraController *controller, const float dT, bool shotEditor, float interpolationAmount, bool showBlendDebug);

    float GetTimeSinceLastTransition()
    {
        return mTimeSinceTransition;
    }

    virtual void Clone(const ShotParameterCollection *shot);

    float GetTimeSinceTransition() const
    {
        return mTimeSinceTransition;
    }

    void FinishInterpolation();
};

const char *GetCompassNorthString(CompassNorthID id);

const char *GetCompassNorthName(CompassNorthID id);

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_SHOTINSTANCE_H
