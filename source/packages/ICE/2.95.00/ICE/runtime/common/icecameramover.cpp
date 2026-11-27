// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE camera mover: evaluates the current take every frame into a world camera matrix, lens, sim time,
/// shake and collision constraints, and drives the game camera with it.

#include "icecameramover.h"

#include "icechannelmanager.h"
#include "icecontextmanager.h"
#include "icedata.h"
#include "ICE/runtime/common/interfaces/iiceanchor.h"
#include "ICE/runtime/common/interfaces/iicecamera.h"
#include "ICE/runtime/common/interfaces/iicerender.h"
#include "ICE/runtime/common/interfaces/iicescene.h"
#include "ICE/runtime/common/interfaces/iicescenemanager.h"
#include "ICE/runtime/common/interfaces/iiceworldmanager.h"

#include <stdio.h>

// Player space with lag: the camera trails the anchor by its smoothed acceleration, scaled and clamped per axis.
static ICE::Vector3 IceAccelLagMin(-1.0f, -1.0f, -0.2f);
static ICE::Vector3 IceAccelLagMax(1.0f, 1.0f, 1.0f);
static ICE::Vector3 IceAccelLagScale(0.05f, 0.05f, 0.02f);

ICERenderer *TheICERenderer;

// Screenshot capture state (UpdateScreenshots): the take parameter and frame of the last frame shot, and the
// main channel interval of the last cut shot.
static float gICEScreenshotPrevParam = 0.0f;
static float gICEScreenshotPrevFrame = 0.0f;
static int gICEScreenshotInterval = -1;

/**
  \brief Creates the camera mover of a take: allocates the shake takes and the smoothing cubics and resets the camera.
  \param viewId  View the mover drives (unused).
  \param anchor  The object the camera follows; the mover takes ownership.
  \param take    The take to play.
  \param c       The game camera to drive; the mover takes ownership.
*/
// 0x83940BD0
ICECameraMover::ICECameraMover(int viewId, ICECameraAnchor *anchor, ICETake *take, ICECamera *c)
: mAnchor(anchor),
  mTakePtr(take),
  mHardCutInterval(-1),
  mSimTime(1.0f),
  mLockToRenderObject(false),
  mPaused(false),
  mCamera(c)
{
    for (int i = 0; i < eICE_NUM_SHAKE_TYPES; i++)
        mShakeTakes[i] = new ICETake;
    RegisterShakeData();

    mCamera->Reset();
    mAccelOffset = new ICE::Cubic3D(ICE::eICE_RE_EVALUATE, 1.0f);
    mForward = new ICE::Cubic3D(ICE::eICE_RE_EVALUATE, 1.0f);

    // The bungee (player space) position and forward start at the anchor.
    ICE::Copy(&mBungeePlayerPos, mAnchor->GetPosition());
    ICE::Copy(&mBungeePlayerFwd, mAnchor->GetOrientation()->Forward());
}

/**
  \brief Releases the shake takes, the smoothing cubics, the camera and the anchor, and unregisters the mover.
*/
// 0x8393EA90
ICECameraMover::~ICECameraMover()
{
    // The shake takes only point at the shake context's data: detach it before deleting them.
    for (int i = 0; i < eICE_NUM_SHAKE_TYPES; i++)
        mShakeTakes[i]->SetDataPointers(NULL, false);
    for (int i = 0; i < eICE_NUM_SHAKE_TYPES; i++)
    {
        delete mShakeTakes[i];
        mShakeTakes[i] = NULL;
    }

    if (TheICEManager.GetChannelManager() != NULL)
        TheICEManager.GetChannelManager()->Init();

    delete mAccelOffset;
    delete mForward;

    if (mCamera != NULL)
    {
        mCamera->SetSimTimeMultiplier(1.0f);
        mCamera->Reset();
        delete mCamera;
    }

    if (mAnchor != NULL)
    {
        delete mAnchor;
        mAnchor = NULL;
    }

    TheICEManager.Register(static_cast<ICECameraMover *>(NULL));
}

/**
  \brief Points each shake take at the first take of the matching camera group of the shake data context.
*/
// 0x8393C7E8
void ICECameraMover::RegisterShakeData()
{
    ICEContext *shakeContext = TheICEContextManager.GetContextByID(eICE_SHAKE_DATA);
    if (shakeContext != NULL)
    {
        for (int i = 0; i < shakeContext->GetNumGroups(); i++)
        {
            ICETakeData *shakeData = shakeContext->GetCameraGroupByIndex(i)->GetTake(0);
            if (shakeData != NULL)
                mShakeTakes[i]->SetDataPointers(shakeData, false);
        }
    }
}

/**
  \brief Gets the number of keys of a shake take.
  \param shakeTakeType  The shake type (eICEShakeTypes).
  \return               The number of keys of its shake data channel.
*/
// 0x83935238
int ICECameraMover::GetNumShakeTakeKeys(int shakeTakeType)
{
    return mShakeTakes[shakeTakeType]->GetNumKeys(eICE_CHANNEL_SHAKE_DATA);
}

/**
  \brief Gets a key value of a shake take.
  \param shakeTakeType  The shake type (eICEShakeTypes).
  \param elementID      The element (eICE_KEY_SHAKE_*).
  \param keyIndex       The key.
  \return               The element's value at that key.
*/
// 0x8393C8D8
float ICECameraMover::GetShakeValue(int shakeTakeType, int elementID, int keyIndex)
{
    return mShakeTakes[shakeTakeType]->GetValueFloat(elementID, keyIndex);
}

/**
  \brief Resets the per-take state when the take changes and tells the channels.
*/
// 0x8393C8F8
void ICECameraMover::OnTakeChange()
{
    mSimTime = 1.0f;
    mHardCutInterval = -1;
    mLockToRenderObject = false;
    TheICEManager.GetChannelManager()->OnTakeChange();
}

/**
  \brief Resets the per-take state (as OnTakeChange) and unpauses the camera.
*/
// 0x8393C928
void ICECameraMover::ResetState()
{
    OnTakeChange();
    mPaused = false;
}

/**
  \brief Start of a frame: updates the sim time and runs the channels' start-of-frame update, unless the active scene
         is queueing.
  \param dT  Frame time in seconds.
*/
// 0x8393C988
void ICECameraMover::UpdateFrameBegin(float dT)
{
    if (mTakePtr != NULL)
    {
        ICEScene *scene = TheICESceneManager->GetActiveScene();
        if (scene == NULL || !scene->IsQueueing())
        {
            UpdateSimTime(dT);
            TheICEManager.GetChannelManager()->UpdateFrameBegin(mTakePtr, dT);
        }
    }
}

/**
  \brief End of a frame: builds the world camera matrix from the take (transformation, hard cuts, screenshots, lens,
         shake, constraints), runs the channels' end-of-frame update and hands the matrix to the camera, unless the
         active scene is queueing.
  \param dT  Frame time in seconds.
*/
// 0x8393E038
void ICECameraMover::UpdateFrameEnd(float dT)
{
    if (mTakePtr != NULL)
    {
        ICEScene *scene = TheICESceneManager->GetActiveScene();
        if (scene == NULL || !scene->IsQueueing())
        {
            ICE::Matrix4 worldCamera;
            ICE::Identity(&worldCamera);

            UpdateTransformationMatrix(&worldCamera, dT);
            UpdateForwardVector(dT);
            UpdateHardCuts(dT);
            UpdateScreenshots(dT);
            UpdateLens(dT);
            UpdateShake(&worldCamera, dT);
            UpdateConstraints(&worldCamera, dT);
            TheICEManager.GetChannelManager()->UpdateFrameEnd(mTakePtr, dT);
            mCamera->SetCameraMatrix(worldCamera, mSimTime * dT);
        }
    }
}

/**
  \brief Runs a whole frame (UpdateFrameBegin, then UpdateFrameEnd).
  \param dT  Frame time in seconds.
*/
// 0x8393E1A0
void ICECameraMover::Update(float dT)
{
    UpdateFrameBegin(dT);
    UpdateFrameEnd(dT);
}

/**
  \brief Sets the camera's field of view from the take's lens length, clamped to the lens element's range.
  \param dT  Frame time in seconds (unused).
*/
// 0x839388D0
void ICECameraMover::UpdateLens(float dT)
{
    float lens = mTakePtr->GetValueFloat(eICE_KEY_LENS_LENGTH);
    ICEElementDesc *lensDesc = TheICEElementManager.GetElementDescByID(eICE_KEY_LENS_LENGTH);
    lens = ICE::Clamp(lens, lensDesc->GetMinFloat(), lensDesc->GetMaxFloat());
    mCamera->SetFieldOfView(ICE::ConvertLensLengthToFovAngle(lens));
}

/**
  \brief On entering a new main channel interval that starts with a hard cut: resets the world effects and snaps the
         bungee position and forward to the anchor.
  \param dT  Frame time in seconds (unused).
*/
// 0x8393CA28
void ICECameraMover::UpdateHardCuts(float dT)
{
    int interval = mTakePtr->GetCurrentInterval(eICE_CHANNEL_MAIN);
    if (interval != mHardCutInterval)
    {
        mHardCutInterval = interval;
        if (mTakePtr->IsHardCut(eICE_CHANNEL_MAIN, 0))
        {
            TheICEWorldManager->ResetEffects();
            ICE::Copy(&mBungeePlayerPos, mAnchor->GetPosition());
            ICE::Copy(&mBungeePlayerFwd, mAnchor->GetOrientation()->Forward());
        }
    }
}

/**
  \brief Takes screenshots while the renderer is capturing screenshot frames: one per main channel interval for a take
         with (about) one interval per frame, otherwise one per take frame (slowed by the sim time); logs each step.
  \param dT  Frame time in seconds (unused).
*/
// 0x83935250
void ICECameraMover::UpdateScreenshots(float dT)
{
    int numFrames = ICE::RoundFloatToInt(mTakePtr->GetLength() * ICE::ICE_FPS);
    if (ICE::Abs(numFrames - mTakePtr->GetNumIntervals(eICE_CHANNEL_MAIN)) <= 1)
    {
        if (TheICERenderer->IsTakingScreenshotFrames())
        {
            float param = mTakePtr->GetParameter();
            float length = mTakePtr->GetLength();
            int interval = mTakePtr->GetCurrentInterval(eICE_CHANNEL_MAIN);

            if (interval != gICEScreenshotInterval)
            {
                if (TheICERenderer->IsScreenShotDone())
                {
                    TheICERenderer->StartScreenShot();
                    gICEScreenshotInterval = interval;
                    printf("ICE INFO: Taking OnCut Shot frame %d %.3f %.3f\n", interval, length * param * ICE::ICE_FPS, mSimTime);
                }
                else
                {
                    printf("ICE INFO: !!!!! ShotNotDone !!!!! %d %.3f %.3f\n", interval, length * param * ICE::ICE_FPS, mSimTime);
                }
            }
            else
            {
                printf("ICE INFO: !!!!!! SameFrame !!!!!! %d %.3f %.3f\n", interval, length * param * ICE::ICE_FPS, mSimTime);
            }
        }
        else
        {
            gICEScreenshotInterval = -1;
        }
    }
    else if (TheICERenderer->IsTakingScreenshotFrames())
    {
        float param = mTakePtr->GetParameter();
        float length = mTakePtr->GetLength();
        // Take frames advanced since the last shot; the sim time slows the take down, so more shots are taken.
        float frameStep = (param - gICEScreenshotPrevParam) * length * ICE::ICE_FPS / mSimTime;
        float frame = gICEScreenshotPrevFrame + frameStep;

        if (ICE::FloatToInt(gICEScreenshotPrevFrame + 0.5f) != ICE::FloatToInt(frame + 0.5f))
        {
            if (TheICERenderer->IsScreenShotDone())
            {
                TheICERenderer->StartScreenShot();
                gICEScreenshotPrevParam = param;
                gICEScreenshotPrevFrame = frame;
                printf("ICE INFO: Taking ScreenShot frame %.3f %.3f %.3f %.3f\n", frame, length * param * ICE::ICE_FPS, frameStep,
                       mSimTime);
            }
            else
            {
                printf("ICE INFO: !!!!! ShotNotDone !!!!! %.3f %.3f %.3f %.3f\n", frame, length * param * ICE::ICE_FPS, frameStep,
                       mSimTime);
            }
        }
        else
        {
            printf("ICE INFO: !!!!!! SameFrame !!!!!! %.3f %.3f %.3f %.3f\n", frame, length * param * ICE::ICE_FPS, frameStep,
                   mSimTime);
        }
    }
    else
    {
        gICEScreenshotPrevParam = 0.0f;
        gICEScreenshotPrevFrame = 0.0f;
    }
}

/**
  \brief Sets the sim time multiplier from the take's time scale (a percentage, clamped to 1..100) and passes it to the
         camera.
  \param dT  Frame time in seconds (unused).
*/
// 0x83938A50
void ICECameraMover::UpdateSimTime(float dT)
{
    mSimTime = mTakePtr->GetValueFloat(eICE_KEY_TIME_SCALE);
    mSimTime = ICE::Clamp(mSimTime * 0.01f, 0.01f, 1.0f);
    mCamera->SetSimTimeMultiplier(mSimTime);
}

/**
  \brief Applies the camera shake to the world camera matrix: the keyed shake take of the interval's shake type, or for
         the default type a procedural shake from four noise channels; both scaled by the shake amplitude.
  \param worldCamera  The world camera matrix, multiplied by the shake.
  \param dT           Frame time in seconds (unused).
*/
// 0x8393CAF8
void ICECameraMover::UpdateShake(ICE::Matrix4 *worldCamera, float dT)
{
    int shakeType = mTakePtr->GetValueInt(eICE_INTERVAL_SHAKE_TYPE);
    float amplitude = mTakePtr->GetValueFloat(eICE_KEY_SHAKE_AMPLITUDE);
    float frequency = mTakePtr->GetValueFloat(eICE_KEY_SHAKE_FREQUENCY);
    float time = mTakePtr->GetParameter() * mTakePtr->GetLength();
    ICE::Matrix4 shake_matrix;

    if (shakeType != 0)
    {
        // Keyed shake: the shake take loops, one key per frame of shake time.
        int keyIndex = ICE::SignedMod(ICE::FloatToInt(time * frequency * ICE::ICE_FPS), GetNumShakeTakeKeys(shakeType));

        // The shake data is authored in another axis convention: x, y, z here are its z, x and -y.
        ICE::Vector3 axis(GetShakeValue(shakeType, eICE_KEY_SHAKE_QUAT_Z, keyIndex) * amplitude,
                          GetShakeValue(shakeType, eICE_KEY_SHAKE_QUAT_X, keyIndex) * amplitude,
                          -GetShakeValue(shakeType, eICE_KEY_SHAKE_QUAT_Y, keyIndex) * amplitude);
        ICE::Quat rotation(axis.x, axis.y, axis.z, ICE::Sqrt(1.0f - ICE::Length(&axis)));
        ICE::QuatToMatrix(&shake_matrix, &rotation);

        ICE::Vector3 offset(-GetShakeValue(shakeType, eICE_KEY_SHAKE_POS_Z, keyIndex) * amplitude,
                            -GetShakeValue(shakeType, eICE_KEY_SHAKE_POS_X, keyIndex) * amplitude,
                            GetShakeValue(shakeType, eICE_KEY_SHAKE_POS_Y, keyIndex) * amplitude);
        ICE::Copy(&shake_matrix.v3, &offset, 1.0f);
    }
    else
    {
        // Procedural shake: noise sampled at golden-ratio multiples of the shake time, so the channels never line up.
        float shakeTime = time * frequency;
        float noise0 = ICE::Noise(shakeTime * 0.618f);
        float noise1 = ICE::Noise(shakeTime * 0.382f);
        float noise2 = ICE::Noise(shakeTime * 1.618f);
        float noise3 = ICE::Noise(shakeTime * 1.382f);

        ICE::Identity(&shake_matrix);
        float offsetY = noise0 * 0.3f * amplitude;
        float offsetZ = noise1 * 0.2f * amplitude;
        float rollDegrees = noise2 * 6.0f * amplitude;
        float yawDegrees = noise3 * 4.0f * amplitude;

        // The angles are scaled to the field of view, so the shake looks the same on screen at any zoom.
        ICE::RotateZ(&shake_matrix, &shake_matrix, ICE::FovRelativeAngle(mCamera->GetFieldOfView(), ICE::DegToAng(rollDegrees)));
        ICE::RotateY(&shake_matrix, &shake_matrix, ICE::FovRelativeAngle(mCamera->GetFieldOfView(), ICE::DegToAng(yawDegrees)));
        shake_matrix.v3.y = offsetY;
        shake_matrix.v3.z = offsetZ;
    }

    ICE::MulMatrix(worldCamera, worldCamera, &shake_matrix);
}

/**
  \brief Keeps the camera out of the world geometry when the interval asks for it: resolves the world camera matrix
         against static objects and against dynamic objects (around the anchor).
  \param worldCamera  The world camera matrix, adjusted in place.
  \param dT           Frame time in seconds (unused).
*/
// 0x83938B18
void ICECameraMover::UpdateConstraints(ICE::Matrix4 *worldCamera, float dT)
{
    if (mTakePtr->GetValueFloat(eICE_INTERVAL_AVOID_STATIC_OBJECTS) != 0.0f)
        TheICEWorldManager->ResolveAgainstStaticObjects(worldCamera, mAnchor->GetPosition());

    if (mTakePtr->GetValueFloat(eICE_INTERVAL_AVOID_DYNAMIC_OBJECTS) != 0.0f)
        TheICEWorldManager->ResolveAgainstDynamicObjects(worldCamera, mAnchor->GetPosition(), mAnchor->GetVelocity());
}

/**
  \brief Builds the world camera matrix from the take's eye and look points, each transformed from its interval's space
         into the world, with the dutch angle; also passes the eye-to-look distance to the camera.
  \param worldCamera  Receives the world camera matrix.
  \param dT           Frame time in seconds.
*/
// 0x8393CF50
void ICECameraMover::UpdateTransformationMatrix(ICE::Matrix4 *worldCamera, float dT)
{
    ICE::Vector3 eye(mTakePtr->GetValueFloat(eICE_KEY_EYE_X), mTakePtr->GetValueFloat(eICE_KEY_EYE_Y),
                     mTakePtr->GetValueFloat(eICE_KEY_EYE_Z));
    ICE::Vector3 look(mTakePtr->GetValueFloat(eICE_KEY_LOOK_X), mTakePtr->GetValueFloat(eICE_KEY_LOOK_Y),
                      mTakePtr->GetValueFloat(eICE_KEY_LOOK_Z));
    float param = mTakePtr->GetParameter();

    int lag = mTakePtr->GetValueInt(eICE_INTERVAL_PLAYER_SPACE_LAG);
    int bungee = mTakePtr->GetValueInt(eICE_INTERVAL_PLAYER_SPACE_BUNGEE);
    int eyeSpace = mTakePtr->GetValueInt(eICE_INTERVAL_SPACE_EYE);
    int eyeAvatar = mTakePtr->GetValueInt(eICE_INTERVAL_AVATAR_EYE);

    // Only an eye in player space can follow the render object (instead of the simulated one).
    mLockToRenderObject = false;
    if (eyeSpace == eICE_PLAYER_SPACE)
        mLockToRenderObject = mTakePtr->GetValueInt(eICE_INTERVAL_PLAYER_SPACE_LOCK_TO_RENDER_OBJECT) != 0;

    TransformToWorld(&eye, eyeSpace, eyeAvatar, lag, bungee, param);
    if (eyeSpace == eICE_SCENE_SPACE)
        TheICEManager.FixAnimElevation(&eye);

    int lookSpace = mTakePtr->GetValueInt(eICE_INTERVAL_SPACE_LOOK);
    TransformToWorld(&look, lookSpace, mTakePtr->GetValueInt(eICE_INTERVAL_AVATAR_LOOK), lag, bungee, param);
    if (lookSpace == eICE_SCENE_SPACE)
        TheICEManager.FixAnimElevation(&look);

    if (lag != 0)
    {
        // The lag moves eye and look together, against the anchor's smoothed acceleration.
        ICE::Vector3 accelOffset;
        UpdateAccelOffset(&accelOffset, dT);
        ICE::Sub(&eye, &eye, &accelOffset);
        ICE::Sub(&look, &look, &accelOffset);
    }

    CreateWorldCameraMatrix(worldCamera, eye, look, ICE::RevToAng(mTakePtr->GetValueFloat(eICE_KEY_DUTCH)), mLockToRenderObject);
    mCamera->SetTargetDistance(ICE::DistBetween(&eye, &look));
}

/**
  \brief Updates the smoothed anchor acceleration and returns the camera lag offset made from it.
  \param pAccelOffset  Receives the offset: the smoothed acceleration, scaled and clamped per axis.
  \param dT            Frame time in seconds.
*/
// 0x83935658
void ICECameraMover::UpdateAccelOffset(ICE::Vector3 *pAccelOffset, float dT)
{
    const ICE::Vector3 *acceleration = mAnchor->GetAcceleration();
    mAccelOffset->SetValDesired(acceleration->x, acceleration->y, acceleration->z);
    mAccelOffset->Update(mSimTime * dT);
    mAccelOffset->GetVal(pAccelOffset);
    ICE::Scale(pAccelOffset, pAccelOffset, &IceAccelLagScale);
    ICE::Clamp(pAccelOffset, &IceAccelLagMin, &IceAccelLagMax);
}

/**
  \brief Updates the smoothed forward vector (used by player space with lag): the anchor's facing, turned towards its
         direction of travel the faster it moves.
  \param dT  Frame time in seconds.
*/
// 0x83938C88
void ICECameraMover::UpdateForwardVector(float dT)
{
    ICE::Vector3 travel = *mAnchor->GetVelocity();
    const ICE::Vector3 *facing = mAnchor->GetOrientation()->Forward();

    // Moving backwards: mirror the velocity about the facing plane, so the camera does not turn around.
    float along = ICE::Dot(facing, &travel);
    if (along < 0.0f)
        ICE::ScaleAdd(&travel, &travel, facing, along * -2.0f);

    // Up to 8 units per second the facing is used as is; from 21 on the direction of travel.
    float blend = ICE::Clamp((ICE::Length(mAnchor->GetVelocity()) - 8.0f) * (1.0f / 13.0f), 0.0f, 1.0f);
    ICE::Normalize(&travel, &travel);

    ICE::Vector3 desired(facing->x * (1.0f - blend) + blend * travel.x, facing->y * (1.0f - blend) + travel.y * blend,
                         facing->z * (1.0f - blend) + travel.z * blend);
    mForward->SetValDesired(&desired);
    mForward->Update(mSimTime * dT);
}

/**
  \brief Builds a world camera matrix looking from an eye point at a center point.
  \param mat              Receives the matrix: forward, left and up rows, rolled by the dutch angle, at the eye.
  \param eye              The eye point.
  \param center           The point looked at.
  \param dutch            Roll angle about the forward axis.
  \param use_player_up    true to use the anchor's up axis, false for the world's.
*/
// 0x83938E88
void ICECameraMover::CreateWorldCameraMatrix(ICE::Matrix4 *mat, ICE::Vector3 &eye, ICE::Vector3 &center, unsigned short dutch, bool use_player_up)
{
    // The matrix rows used as vectors: forward, left, up and position.
    ICE::Vector3 *forward = (ICE::Vector3 *)&mat->v0;
    ICE::Vector3 *left = (ICE::Vector3 *)&mat->v1;
    ICE::Vector3 *up = (ICE::Vector3 *)&mat->v2;

    ICE::Identity(mat);
    ICE::Sub(forward, &center, &eye);
    ICE::Normalize(forward, forward);

    ICE::Vector3 worldUp(0.0f, 0.0f, 1.0f);
    if (use_player_up)
        ICE::Copy(&worldUp, mAnchor->GetOrientation()->Up());

    ICE::Cross(left, &worldUp, forward);
    ICE::Normalize(left, left);
    ICE::Cross(up, forward, left);
    ICE::RotateX(mat, mat, dutch);
    ICE::Copy(&mat->v3, &eye, 1.0f);
}

/**
  \brief Transforms a point from an ICE space into the world.
  \param toTransform  The point, transformed in place.
  \param space        Its space (eICESpace): player (the anchor's or an avatar's frame, optionally lagged and bungeed),
                      world (unchanged), hybrid (offset by the anchor's or an avatar's position) or scene (the
                      active scene's frame).
  \param avatar       0 for the anchor, otherwise the 1-based index of a scene avatar.
  \param lag          Player space: non-zero to orient the frame by the smoothed forward vector.
  \param bungee       Player space: non-zero to let the frame trail the player like on a bungee.
  \param param        Player space with bungee: the take parameter (the bungee tightens from 0.1 to 1 over the take).
*/
// 0x839390A8
void ICECameraMover::TransformToWorld(ICE::Vector3 *toTransform, unsigned char space, unsigned char avatar, unsigned char lag, unsigned char bungee, float param)
{
    if (space == eICE_PLAYER_SPACE)
    {
        ICE::Matrix4 playerSpace;
        ICE::Identity(&playerSpace);

        ICE::Vector3 *forward = (ICE::Vector3 *)&playerSpace.v0;
        ICE::Vector3 *left = (ICE::Vector3 *)&playerSpace.v1;
        ICE::Vector3 *up = (ICE::Vector3 *)&playerSpace.v2;
        ICE::Vector3 *position = (ICE::Vector3 *)&playerSpace.v3;

        if (lag != 0)
        {
            // Lagged: the smoothed forward vector, with the world up.
            ICE::Vector3 vForward(mForward->x.GetVal(), mForward->y.GetVal(), mForward->z.GetVal());
            ICE::Normalize(forward, &vForward);

            const ICE::Vector3 *origin;
            if (avatar > TheICEElementManager.GetElementDescByID(eICE_INTERVAL_AVATAR_EYE)->GetMinUnsignedInt())
                origin = TheICESceneManager->GetAvatarPosition(avatar - 1, mLockToRenderObject);
            else
                origin = mAnchor->GetPosition();

            ICE::Cross(left, up, forward);
            ICE::Cross(up, forward, left);
            ICE::Copy(position, origin);
        }
        else
        {
            const ICE::Vector3 *origin;
            const ICE::Matrix4 *orientation;
            if (avatar > TheICEElementManager.GetElementDescByID(eICE_INTERVAL_AVATAR_EYE)->GetMinUnsignedInt())
            {
                origin = TheICESceneManager->GetAvatarPosition(avatar - 1, mLockToRenderObject);
                orientation = TheICESceneManager->GetAvatarOrientation(avatar - 1, mLockToRenderObject);
            }
            else
            {
                origin = mAnchor->GetPosition();
                orientation = mAnchor->GetOrientation();
            }

            ICE::Copy(&playerSpace, orientation, origin);
        }

        if (bungee != 0)
        {
            // The bungee frame trails the player frame and is rebuilt around its own forward (keeping the up).
            float tightness = param * 0.9f + 0.1f;
            ICE::Lerp(&mBungeePlayerPos, &mBungeePlayerPos, position, tightness);
            ICE::Lerp(&mBungeePlayerFwd, &mBungeePlayerFwd, forward, tightness);
            ICE::Normalize(&mBungeePlayerFwd, &mBungeePlayerFwd);

            ICE::Copy(forward, &mBungeePlayerFwd);
            ICE::Cross(left, up, forward);
            ICE::Cross(up, forward, left);
            ICE::Copy(position, &mBungeePlayerPos);
        }

        ICE::MulVector(toTransform, &playerSpace, toTransform);
    }
    else if (space == eICE_HYBRID_SPACE)
    {
        const ICE::Vector3 *origin;
        if (avatar > TheICEElementManager.GetElementDescByID(eICE_INTERVAL_AVATAR_EYE)->GetMinUnsignedInt())
            origin = TheICESceneManager->GetAvatarPosition(avatar - 1, mLockToRenderObject);
        else
            origin = mAnchor->GetPosition();

        ICE::Add(toTransform, toTransform, origin);
    }
    else if (space == eICE_SCENE_SPACE)
    {
        ICE::Matrix4 sceneSpace;
        ICE::Identity(&sceneSpace);

        ICEScene *scene = TheICESceneManager->GetActiveScene();
        if (scene != NULL)
            ICE::Copy(&sceneSpace, &scene->GetOrientation(), &scene->GetPosition());

        ICE::MulMatrix(toTransform, &sceneSpace, toTransform);
    }
}

namespace ICE {

/**
  \brief Integer hash noise.
  \param ix  The lattice point.
  \return    A pseudo-random value in -1..1.
*/
// 0x83935790
float NoiseBase(int ix)
{
    ix = (ix << 13) ^ ix;
    return 1.0f - (float)((ix * (ix * ix * 15731 + 789221) + 1376312589) & 0x7fffffff) * (1.0f / 1073741824.0f);
}

/**
  \brief Value noise: NoiseBase at the integer points around x, linearly interpolated.
  \param x  Where to sample.
  \return   A value in -1..1.
*/
// 0x839357E0
float NoiseInterpolated(float x)
{
    int ix = FloatToInt(Floor(x));
    float fraction = x - (float)ix;
    float v0 = NoiseBase(ix);
    float v1 = NoiseBase(ix + 1);
    return v0 * (1.0f - fraction) + v1 * fraction;
}

/**
  \brief Fractal noise: six octaves of NoiseInterpolated, each at twice the frequency and half the amplitude.
  \param x  Where to sample.
  \return   The noise value.
*/
// 0x839358E8
float Noise(float x)
{
    float total = 0.0f;
    float frequency = 1.0f;
    float amplitude = 1.0f;

    for (int octave = 0; octave < 6; octave++)
    {
        total += NoiseInterpolated(frequency * x) * amplitude;
        frequency *= 2.0f;
        amplitude *= 0.5f;
    }

    return total;
}

/**
  \brief Scales an angle given for a 60 degree field of view to another field of view (equal size on screen).
  \param fov  The field of view.
  \param a    The angle at a 60 degree field of view.
  \return     The angle at fov.
*/
// 0x83935958
unsigned short FovRelativeAngle(unsigned short fov, unsigned short a)
{
    // 0x1555 is 30 degrees: half the reference field of view.
    return ASin(Sin(fov >> 1) * Sin(a) / Sin(0x1555));
}

} // namespace ICE
