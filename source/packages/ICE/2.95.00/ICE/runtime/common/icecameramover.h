// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE camera mover: plays a take's camera channels into the ICE camera every frame.

#ifndef ICE_RUNTIME_COMMON_ICECAMERAMOVER_H
#define ICE_RUNTIME_COMMON_ICECAMERAMOVER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"
#include "ICE/runtime/user/plugins/iceuserelements.h"
#include "icemath.h"

namespace ICE {

class Cubic3D;

} // namespace ICE

class ICECamera;
class ICECameraAnchor;
class ICERenderer;
class ICETake;

/// Moves the ICE camera along the current take: each frame it advances the simulation time, evaluates
/// the take's channels (hard cuts, lens, letter box, shake, constraints, acceleration offset and forward
/// vector) and builds the world camera matrix relative to the camera anchor.
class ICECameraMover
{
    ICECameraAnchor *mAnchor;
    ICE::Cubic3D *mAccelOffset;
    ICE::Cubic3D *mForward;
    ICETake *mTakePtr;
    ICETake *mShakeTakes[eICE_NUM_SHAKE_TYPES];
    ICE::Vector3 mBungeePlayerPos;
    ICE::Vector3 mBungeePlayerFwd;
    int mHardCutInterval;
    float mSimTime;
    bool mLockToRenderObject;
    bool mPaused;
    ICECamera *mCamera;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICECameraMover");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *ptr, unsigned int)
    {
        Sk8::UserICEFree(ptr);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICECameraMover(int viewId, ICECameraAnchor *anchor, ICETake *take, ICECamera *c);

    virtual ~ICECameraMover();

    void OnTakeChange();

    void ResetState();

    void Update(float dT);

    void UpdateFrameBegin(float dT);

    void UpdateFrameEnd(float dT);

    void SetTake(ICETake *t)
    {
        mTakePtr = t;
    }

    bool IsLockedToRenderObject() const;

    float GetSimTime() const
    {
        return mSimTime;
    }

    bool IsCameraPaused()
    {
        return mPaused;
    }

    void SetCameraPaused(bool);

    void RegisterShakeData();

    const ICECameraAnchor *GetAnchor() const
    {
        return mAnchor;
    }

    ICECamera *GetCamera()
    {
        return mCamera;
    }

    const ICECamera *GetCamera() const
    {
        return mCamera;
    }

private:
    void TransformToWorld(ICE::Vector3 *toTransform, unsigned char space, unsigned char avatar, unsigned char lag, unsigned char bungee, float param);

public:
    void TransformToWorld(ICE::Vector3 *toTransform, unsigned char space)
    {
        TransformToWorld(toTransform, space, 0, 0, 0, 0.0f);
    }

private:
    void UpdateChannelsFrameBegin(float);

    void UpdateChannelsFrameEnd(float);

    void UpdateHardCuts(float dT);

    void UpdateScreenshots(float dT);

    void UpdateSimTime(float dT);

    void UpdateShake(ICE::Matrix4 *worldCamera, float dT);

    void UpdateLens(float dT);

    void UpdateLetterBox(float);

    void UpdateConstraints(ICE::Matrix4 *worldCamera, float dT);

    void UpdateTransformationMatrix(ICE::Matrix4 *worldCamera, float dT);

    void UpdateAccelOffset(ICE::Vector3 *pAccelOffset, float dT);

    void UpdateForwardVector(float dT);

    void CreateWorldCameraMatrix(ICE::Matrix4 *mat, ICE::Vector3 &eye, ICE::Vector3 &center, unsigned short dutch, bool use_player_up);

    int GetNumShakeTakeKeys(int shakeTakeType);

    float GetShakeValue(int shakeTakeType, int elementID, int keyIndex);
};

namespace ICE {

// 1D value noise used by the camera shake.
float NoiseBase(int ix);

float NoiseInterpolated(float x);

float Noise(float x);

unsigned short FovRelativeAngle(unsigned short fov, unsigned short a);

} // namespace ICE

// The renderer the ICE runtime and editor draw with (set up by the game).
extern ICERenderer *TheICERenderer;

#endif // ICE_RUNTIME_COMMON_ICECAMERAMOVER_H
