// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE manager: loads the camera sets, picks and plays camera takes and owns the editor, the channel
/// handlers and the interfaces the game registers.

#include "icemanager.h"

#include "icecameramover.h"
#include "icechannelmanager.h"
#include "ICEChunk.h"
#include "icecontextmanager.h"
#include "icedata.h"
#include "ICE/runtime/common/channels/icechannelassembly.h"
#include "ICE/runtime/common/channels/icechannelmain.h"
#include "ICE/runtime/common/channels/icechannelshake.h"
#include "ICE/runtime/common/channels/icechannelsim.h"
#include "ICE/runtime/common/interfaces/iicegenericmanager.h"
#include "ICE/runtime/common/interfaces/iiceinputhandler.h"
#include "ICE/runtime/common/interfaces/iicerender.h"
#include "ICE/runtime/common/interfaces/iicescene.h"
#include "ICE/runtime/common/interfaces/iicescenemanager.h"
#include "ICE/runtime/common/interfaces/iicetimer.h"
#include "ICE/runtime/common/interfaces/iiceworldmanager.h"
#include "ICE/runtime/common/ui/icecontroller.h"

#include <stdio.h>

ICETimer *TheICETimer;
ICESceneManager *TheICESceneManager;
ICEWorldManager *TheICEWorldManager;
ICEGenericManager *TheICEGenericManager;
ICEElementManager TheICEElementManager;
ICEManager TheICEManager;

/// Group hash of "no generic camera to play" (nPlayGenericGroupHash).
#define ICE_NO_GENERIC_GROUP 0xFFFFFFFF

/**
  \brief Creates the manager with nothing loaded or registered; Init creates the editor, the channel
         handlers and the playback take.
*/
// 0x83935BC0
ICEManager::ICEManager()
: mPlaybackTake(NULL),
  mPlaybackDataSet(false),
  mSceneElevation(0.0f),
  nPlayGenericGroupHash(ICE_NO_GENERIC_GROUP),
  nPlayGenericTakeIndex(0),
  nPlayGenericContextID(0),
  bSmoothExit(false),
  mCameraMover(NULL),
  mICEController(NULL),
  mChannelManager(NULL)
{
}

/**
  \brief Destroys the manager (Purge).
*/
// 0x8393EBF8
ICEManager::~ICEManager()
{
    Purge();
}

/**
  \brief Deletes the editor, the channel manager, the camera mover, the registered game interfaces and the
         playback take.
*/
// 0x8393E238
void ICEManager::Purge()
{
    if (mICEController != NULL)
    {
        delete mICEController;
        mICEController = NULL;
    }

    if (mChannelManager != NULL)
    {
        delete mChannelManager;
        mChannelManager = NULL;
    }

    if (mCameraMover != NULL)
    {
        delete mCameraMover;
        mCameraMover = NULL;
    }

    if (TheICERenderer != NULL)
    {
        delete TheICERenderer;
        TheICERenderer = NULL;
    }

    if (TheICETimer != NULL)
    {
        delete TheICETimer;
        TheICETimer = NULL;
    }

    if (TheICESceneManager != NULL)
    {
        delete TheICESceneManager;
        TheICESceneManager = NULL;
    }

    if (TheICEGenericManager != NULL)
    {
        delete TheICEGenericManager;
        TheICEGenericManager = NULL;
    }

    if (TheICEWorldManager != NULL)
    {
        delete TheICEWorldManager;
        TheICEWorldManager = NULL;
    }

    if (mPlaybackTake != NULL)
    {
        delete mPlaybackTake;
        mPlaybackTake = NULL;
    }
}

/**
  \brief Registers the renderer the runtime and the editor draw with.
  \param r  The renderer (owned by the manager from now on).
*/
// 0x83935C50
void ICEManager::Register(ICERenderer *r)
{
    TheICERenderer = r;
}

/**
  \brief Registers the game timer.
  \param t  The timer (owned by the manager from now on).
*/
// 0x83935C60
void ICEManager::Register(ICETimer *t)
{
    TheICETimer = t;
}

/**
  \brief Registers the input handler of the editor.
  \param i  The input handler.
*/
// 0x83935C70
void ICEManager::Register(ICEInputHandler *i)
{
    if (mICEController != NULL)
        mICEController->SetInputHandler(i);
}

/**
  \brief Registers the game's scene manager.
  \param sm  The scene manager (owned by the manager from now on).
*/
// 0x83935C88
void ICEManager::Register(ICESceneManager *sm)
{
    TheICESceneManager = sm;
}

/**
  \brief Registers the game's generic camera manager and lets it create its camera groups.
  \param sm  The generic manager (owned by the manager from now on).
*/
// 0x83935C98
void ICEManager::Register(ICEGenericManager *sm)
{
    TheICEGenericManager = sm;
    sm->InitCameraGroups();
}

/**
  \brief Registers the game's world manager.
  \param w  The world manager (owned by the manager from now on).
*/
// 0x83935CB8
void ICEManager::Register(ICEWorldManager *w)
{
    TheICEWorldManager = w;
}

/**
  \brief Registers the camera mover that plays the takes; initializes the channel handlers when there is one.
  \param c  The camera mover, or NULL.
*/
// 0x8393A0C0
void ICEManager::Register(ICECameraMover *c)
{
    mCameraMover = c;
    if (c != NULL)
        mChannelManager->Init();
}

/**
  \brief Switches the editor on: playback stops and the camera mover plays the editor's take.
*/
// 0x8393A0D8
void ICEManager::EditorOn()
{
    mPlaybackDataSet = false;
    mICEController->EditorOn();

    if (mCameraMover != NULL)
        mCameraMover->SetTake(GetCameraTake());
}

/**
  \brief Switches the editor off.
*/
// 0x83935CC8
void ICEManager::EditorOff()
{
    mICEController->EditorOff();
}

/**
  \brief Tells whether the editor exists and is on.
  \return  true while the editor is on.
*/
// 0x83935CD0
bool ICEManager::IsEditorOn()
{
    return (mICEController != NULL) ? mICEController->IsEditorOn() : false;
}

/**
  \brief Tells whether the editor is off (or does not exist).
  \return  true while the editor is off.
*/
// 0x83935CE8
bool ICEManager::IsEditorOff()
{
    return (mICEController != NULL) ? mICEController->IsEditorOff() : true;
}

/**
  \brief Tells whether the editor's interface is shown.
  \return  true unless the interface is hidden.
*/
// 0x83935D00
bool ICEManager::IsInterfaceVisible()
{
    return mICEController->IsInterfaceVisible();
}

/**
  \brief Selects the context the editor works in.
  \param contextID  Id of the context.
*/
// 0x83935D18
void ICEManager::SetContextIndex(int contextID)
{
    mICEController->SetContextIndex(contextID);
}

/**
  \brief Returns the length of the take being played.
  \return  Its length in seconds, or 0 when no take is played.
*/
// 0x83935D20
float ICEManager::GetPlaybackCameraLength()
{
    if (mPlaybackDataSet)
        return mPlaybackTake->GetLength();
    return 0.0f;
}

/**
  \brief Tells whether a generic camera was asked for (SetGenericCameraToPlay) and has not finished.
  \return  true while a generic camera is set to play.
*/
// 0x83935D50
bool ICEManager::IsGenericCameraPlaying()
{
    return nPlayGenericGroupHash != ICE_NO_GENERIC_GROUP;
}

/**
  \brief Selects the generic camera that ChooseCameraPlaybackTrack plays when no scene is active.
  \param group_name  Name of the generic camera group.
  \param index       Number of the take in the group.
  \param contextID   Id of the group's context.
*/
// 0x83935D70
void ICEManager::SetGenericCameraToPlay(const char *group_name, int index, int contextID)
{
    nPlayGenericContextID = contextID;
    nPlayGenericGroupHash = ICE::StringHash(group_name);
    nPlayGenericTakeIndex = index;
}

/**
  \brief Creates the editor, the channel manager and the playback take, initializes the editor and the
         element descriptions, and registers the built-in channel handlers (main, assembly, sim, shake).
*/
// 0x83940EE0
void ICEManager::Init()
{
    mICEController = new ICEController;
    mChannelManager = new ICEChannelManager;
    mPlaybackTake = new ICETake;

    mICEController->Init();
    InitICEDescriptions();

    mChannelManager->RegisterChannel(new ICEChannelMain);
    mChannelManager->RegisterChannel(new ICEChannelAssembly);
    mChannelManager->RegisterChannel(new ICEChannelSim);
    mChannelManager->RegisterChannel(new ICEChannelShake);
}

/**
  \brief Creates a camera group for every scene of the scene manager, in the scene's context.
*/
// 0x8393EC00
void ICEManager::Resolve()
{
    unsigned int sceneCount = TheICESceneManager->GetSceneCount();
    for (unsigned int i = 0; i < sceneCount; i++)
    {
        unsigned int sceneHash = TheICESceneManager->GetSceneHash(i);
        TheICEContextManager.AddCameraGroup(TheICESceneManager->GetSceneContext(sceneHash), sceneHash);
    }
}

/**
  \brief Does nothing in this version.
*/
// 0x83935DB8
void ICEManager::ChooseReplayCamera()
{
}

/**
  \brief Tests a scene camera against the world: plays the take at its start and, for every main channel
         interval whose eye and look-at are both in player space, collides the segment from the eye to the
         look-at (moved by the scene's camera anchor) with the world.
  \param scene_hash  Hash of the scene.
  \param index       Number of the take (assembly takes first, then plain takes).
  \return            The collision result of the last interval tested (false when none is).
*/
// 0x8393ECC0
bool ICEManager::IsNisCameraViolatingTopology(unsigned int scene_hash, int index)
{
    bool violating = false;
    ICEGroup *group = TheICEContextManager.GetCameraGroup(TheICESceneManager->GetSceneContext(scene_hash), scene_hash);

    if (group != NULL)
    {
        ICETakeData *takeData = group->GetAssembly(index);
        if (takeData == NULL)
            takeData = group->GetTake(index);

        if (takeData != NULL)
        {
            ICE::Matrix4 mPlayerToWorld;
            ICE::Identity(&mPlayerToWorld);
            TheICESceneManager->PeekCameraAnchorMatrix(&mPlayerToWorld, 0, 0);

            mPlaybackTake->SetDataPointers(takeData, false);
            mPlaybackTake->SetParameter(0.0f, true, false);

            unsigned short numIntervals = mPlaybackTake->GetNumIntervals(eICE_CHANNEL_MAIN);
            for (unsigned short interval = 0; interval < numIntervals; interval++)
            {
                unsigned char eyeSpace = mPlaybackTake->GetValueInt(eICE_INTERVAL_SPACE_EYE, interval);
                unsigned char lookSpace = mPlaybackTake->GetValueInt(eICE_INTERVAL_SPACE_LOOK, interval);

                if (eyeSpace == eICE_PLAYER_SPACE && lookSpace == eICE_PLAYER_SPACE)
                {
                    unsigned short key = mPlaybackTake->GetIntervalKey(eICE_CHANNEL_MAIN, interval);

                    ICE::Vector3 eye;
                    eye.x = mPlaybackTake->GetValueFloat(eICE_KEY_EYE_X, key);
                    eye.y = mPlaybackTake->GetValueFloat(eICE_KEY_EYE_Y, key);
                    eye.z = mPlaybackTake->GetValueFloat(eICE_KEY_EYE_Z, key);

                    ICE::Vector3 look;
                    look.x = mPlaybackTake->GetValueFloat(eICE_KEY_LOOK_X, key);
                    look.y = mPlaybackTake->GetValueFloat(eICE_KEY_LOOK_Y, key);
                    look.z = mPlaybackTake->GetValueFloat(eICE_KEY_LOOK_Z, key);

                    ICE::MulMatrix(&eye, &mPlayerToWorld, &eye);
                    ICE::MulMatrix(&look, &mPlayerToWorld, &look);
                    violating = TheICEWorldManager->SegmentCollideWithWorld(&eye, &look);
                }
            }
        }
    }

    return violating;
}

/**
  \brief Returns how many cameras a scene has.
  \param contextID   Id of the scene's context.
  \param scene_hash  Hash of the scene.
  \return            The number of assembly takes of its camera group, or of plain takes when it has no
                     assembly takes; 0 when there is no group.
*/
// 0x8393E3B0
int ICEManager::GetNumberOfAvailableCameras(int contextID, unsigned int scene_hash)
{
    int numCameras = 0;
    ICEGroup *group = TheICEContextManager.GetCameraGroup(contextID, scene_hash);

    if (group != NULL)
    {
        numCameras = group->GetNumAssemblyTakes();
        if (numCameras == 0)
            numCameras = group->GetNumTakes();
    }

    return numCameras;
}

/**
  \brief Returns the length of a scene camera. For an assembly take that ends in a sub-take the length runs to
         the start of its last assembly interval (the take is set up in the playback take for this, which
         stops playback).
  \param contextID   Id of the scene's context.
  \param scene_hash  Hash of the scene.
  \param index       Number of the take (assembly takes first, then plain takes).
  \return            The length in seconds, or 0 when there is no such take.
*/
// 0x8393F078
float ICEManager::GetCameraLength(int contextID, unsigned int scene_hash, int index)
{
    float length = 0.0f;
    ICEGroup *group = TheICEContextManager.GetCameraGroup(contextID, scene_hash);

    if (group != NULL)
    {
        bool isAssembly = false;
        ICETakeData *takeData = group->GetAssembly(index);
        if (takeData != NULL)
            isAssembly = true;
        else
            takeData = group->GetTake(index);

        if (takeData != NULL)
        {
            length = takeData->GetLength();
            if (isAssembly)
            {
                mPlaybackDataSet = false;
                mPlaybackTake->SetDataPointers(takeData, false);
                mPlaybackTake->SetParameter(0.0f, true, false);

                if (mPlaybackTake->GetLength() > 0.0f && mPlaybackTake->GetValueInt(eICE_INTERVAL_CONTAINS_SUBTAKE) != 0)
                {
                    unsigned short lastInterval = ICE::Max(mPlaybackTake->GetNumIntervals(eICE_CHANNEL_ASSEMBLY) - 1, 0);
                    if (lastInterval != 0)
                        length = mPlaybackTake->GetIntervalStart(eICE_CHANNEL_ASSEMBLY, lastInterval) * length;
                }
            }
        }
    }

    return length;
}

/**
  \brief Starts playing a take of a camera group at its start: sets the take up in the playback take, tells
         the channel handlers and, for a sub-take assembly in an active scene, moves the scene to the sub-take's
         time. Points the camera mover at the result.
  \param group  The camera group, or NULL.
  \param index  Number of the take (assembly takes first, then plain takes).
  \return       true when a take of non-zero length plays.
*/
// 0x8393F228
bool ICEManager::SetPlaybackCamera(ICEGroup *group, int index)
{
    mPlaybackDataSet = false;

    if (group != NULL)
    {
        ICETakeData *takeData = group->GetAssembly(index);
        if (takeData == NULL)
            takeData = group->GetTake(index);

        if (takeData != NULL)
        {
            mPlaybackTake->SetDataPointers(takeData, false);
            mPlaybackTake->SetParameter(0.0f, true, false);
            TheICEManager.GetChannelManager()->OnTakeSetup();

            if (mPlaybackTake->GetLength() > 0.0f)
            {
                mPlaybackDataSet = true;

                ICEScene *scene = TheICESceneManager->GetActiveScene();
                if (scene != NULL && mPlaybackTake->GetValueInt(eICE_INTERVAL_CONTAINS_SUBTAKE) != 0)
                {
                    float time = mPlaybackTake->GetSubParameter() * mPlaybackTake->GetSubTakeLength();
                    scene->SetTime(time);
                    mChannelManager->OnSceneSetTime(time);
                    SetupAnimElevation();
                }
            }
        }
    }

    if (mCameraMover != NULL)
        mCameraMover->SetTake(GetCameraTake());
    return mPlaybackDataSet;
}

/**
  \brief Starts the camera of the active scene (its camera track number), or the generic camera set by
         SetGenericCameraToPlay when no scene is active.
  \return  true when the camera plays; false (with an error printed) when the take does not exist.
*/
// 0x8393F3E8
bool ICEManager::ChooseCameraPlaybackTrack()
{
    ICEScene *scene = TheICESceneManager->GetActiveScene();

    if (scene != NULL)
    {
        unsigned int sceneHash = scene->GetSceneHash();
        int trackNumber = scene->GetCameraTrackNumber();
        ICEGroup *group = TheICEContextManager.GetCameraGroup(TheICESceneManager->GetSceneContext(sceneHash), sceneHash);

        if (SetPlaybackCamera(group, trackNumber))
            return true;

        char sceneName[64];
        TheICESceneManager->GetNameOfSceneHash(sceneHash, sceneName);
        printf("ICE ERROR: Camera track %d not found for %s (%#08x) !\n", trackNumber, sceneName, sceneHash);
    }
    else
    {
        ICEGroup *group = TheICEContextManager.GetCameraGroup(nPlayGenericContextID, nPlayGenericGroupHash);
        if (SetPlaybackCamera(group, nPlayGenericTakeIndex))
            return true;

        printf("ICE ERROR: Camera track %d not found for Generic (%#08x) !\n", nPlayGenericTakeIndex, nPlayGenericGroupHash);
    }

    return false;
}

/**
  \brief Returns the eye position of a scene camera at its start (the take is set up in the playback take).
  \param contextID   Id of the scene's context.
  \param scene_hash  Hash of the scene.
  \param index       Number of the take (assembly takes first, then plain takes).
  \param v_eye       Receives the eye position.
  \param eye_space   Receives the coordinate space of the eye (eICESpace) unless NULL.
  \return            false when there is no such take.
*/
// 0x8393F540
bool ICEManager::GetCameraEyeAtTimeZero(int contextID, unsigned int scene_hash, int index, ICE::Vector3 *v_eye, int *eye_space)
{
    ICEGroup *group = TheICEContextManager.GetCameraGroup(contextID, scene_hash);
    if (group == NULL)
        return false;

    ICETakeData *takeData = group->GetAssembly(index);
    if (takeData == NULL)
    {
        takeData = group->GetTake(index);
        if (takeData == NULL)
            return false;
    }

    mPlaybackTake->SetDataPointers(takeData, false);
    mPlaybackTake->SetParameter(0.0f, true, false);
    v_eye->x = mPlaybackTake->GetValueFloat(eICE_KEY_EYE_X);
    v_eye->y = mPlaybackTake->GetValueFloat(eICE_KEY_EYE_Y);
    v_eye->z = mPlaybackTake->GetValueFloat(eICE_KEY_EYE_Z);

    if (eye_space != NULL)
        *eye_space = mPlaybackTake->GetValueInt(eICE_INTERVAL_SPACE_EYE);
    return true;
}

/**
  \brief Stops playing the camera take: tells the channel handlers and points the camera mover at the editor's
         take, if any.
*/
// 0x8393A130
void ICEManager::ReleaseCameraTake()
{
    if (mChannelManager != NULL)
        mChannelManager->OnRelease();
    mPlaybackDataSet = false;
    if (mCameraMover != NULL)
        mCameraMover->SetTake(GetCameraTake());
}

/**
  \brief Returns the take the camera plays.
  \return  The playback take while one plays, else the editor's take while the editor is on, else NULL.
*/
// 0x83935DC0
ICETake *ICEManager::GetCameraTake()
{
    if (mPlaybackDataSet)
        return mPlaybackTake;
    if (IsEditorOn())
        return mICEController->GetEditTake();
    return NULL;
}

/**
  \brief Reads the editor's input while the editor is on.
*/
// 0x83935E50
void ICEManager::UpdateInput()
{
    if (IsEditorOn())
        mICEController->UpdateInput();
}

/**
  \brief Per-frame update: the timer, the editor and, while the camera is not paused and the editor is off,
         the playback. A scene camera follows the scene's time: an assembly take that contains sub-takes
         steps through its intervals (a new interval moves the scene to the sub-take's time and resets the
         camera mover); otherwise the scene is told when the camera has finished. A generic camera runs on
         the timer at the camera mover's sim speed and clears the generic camera request when it ends.
*/
// 0x8393E410
void ICEManager::Update()
{
    if (TheICETimer != NULL)
        TheICETimer->Update();

    if (mCameraMover != NULL && mCameraMover->IsCameraPaused())
        return;

    if (IsEditorOn())
        mICEController->Update();

    if (!IsEditorOff() || !mPlaybackDataSet)
        return;

    ICEScene *scene = TheICESceneManager->GetActiveScene();
    if (scene != NULL)
    {
        if (mPlaybackTake->GetCurrentInterval(eICE_CHANNEL_ASSEMBLY) != ICE_INVALID_INTERVAL)
        {
            if (mPlaybackTake->GetValueInt(eICE_INTERVAL_CONTAINS_SUBTAKE) != 0)
            {
                // Time into the current sub-take, mapped onto the assembly take's parameter: the scene time
                // is a position in the sub-take (its length divides it; zd 0x8398C8B8 loads the length
                // from the take's pSubTakeData, +0xC), so the camera stays on the scene's clock and the
                // SetTime at a cut below moves the scene by nothing.
                float subTakeLength = mPlaybackTake->GetSubTakeLength();
                float subTakeTime = scene->GetTimeElapsed() / subTakeLength - mPlaybackTake->GetValueFloat(eICE_INTERVAL_TAKE_START);
                float param = mPlaybackTake->GetSubTakeLength() / mPlaybackTake->GetLength() * subTakeTime
                            + mPlaybackTake->GetIntervalStart(eICE_CHANNEL_ASSEMBLY, mPlaybackTake->GetCurrentInterval(eICE_CHANNEL_ASSEMBLY));

                if (mPlaybackTake->SetParameter(ICE::Clamp(param, 0.0f, 1.0f), false, false))
                {
                    scene->SetTime(mPlaybackTake->GetSubParameter() * mPlaybackTake->GetSubTakeLength());
                    TheICEWorldManager->ResetEffects();

                    if (mCameraMover != NULL)
                        mCameraMover->OnTakeChange();
                }
                return;
            }
        }
        else
        {
            float param = scene->GetTimeElapsed() / mPlaybackTake->GetLength();
            mPlaybackTake->SetParameter(param, false, false);
            if (param < 1.0f)
                return;
        }

        scene->HandleCameraFinished();
        return;
    }

    float simTime = 1.0f;
    if (mCameraMover != NULL)
        simTime = mCameraMover->GetSimTime();

    float takeLength = mPlaybackTake->GetLength();
    float param = mPlaybackTake->GetParameter() + TheICETimer->GetTimeElapsed() * (simTime / takeLength);
    mPlaybackTake->SetParameter(param, false, false);
    if (param >= 1.0f)
    {
        nPlayGenericGroupHash = ICE_NO_GENERIC_GROUP;
        nPlayGenericTakeIndex = -1;
    }
}

/**
  \brief Draws the editor (2D, then 3D).
*/
// 0x83935EA8
void ICEManager::Render()
{
    mICEController->Render2D();
    mICEController->Render3D();
}

/**
  \brief Draws the editor's 2D interface.
*/
// 0x83935EE0
void ICEManager::Render2D()
{
    mICEController->Render2D();
}

/**
  \brief Draws the editor's 3D markers.
*/
// 0x83935EE8
void ICEManager::Render3D()
{
    mICEController->Render3D();
}

/**
  \brief Records the ground elevation under the active scene, when the scene fixes the camera elevation
         (0 otherwise); the reference GetAnimElevationFixup measures against.
*/
// 0x83935EF0
void ICEManager::SetupAnimElevation()
{
    mSceneElevation = 0.0f;

    ICEScene *scene = TheICESceneManager->GetActiveScene();
    if (scene != NULL && scene->IsCameraFixingElevation())
    {
        const ICE::Vector3 &scenePosition = scene->GetPosition();
        mSceneElevation = TheICEWorldManager->GetGroundElevation(0.0f, &scenePosition);
    }
}

/**
  \brief Returns how much the ground at a position is above the scene's ground (SetupAnimElevation).
  \param position  The world position.
  \return          The height difference, or 0 when the active scene does not fix the camera elevation.
*/
// 0x83935FB0
float ICEManager::GetAnimElevationFixup(const ICE::Vector3 *position)
{
    ICEScene *scene = TheICESceneManager->GetActiveScene();
    if (scene != NULL && scene->IsCameraFixingElevation())
        return TheICEWorldManager->GetGroundElevation(mSceneElevation, position) - mSceneElevation;
    return 0.0f;
}

/**
  \brief Lifts a scene-space camera position by the ground elevation fixup at its world position.
  \param position  The position in scene space; its z is changed.
*/
// 0x83936058
void ICEManager::FixAnimElevation(ICE::Vector3 *position)
{
    ICEScene *scene = TheICESceneManager->GetActiveScene();

    if (scene != NULL && scene->IsCameraFixingElevation())
    {
        ICE::Vector3 worldPosition;
        ICE::MulMatrix(&worldPosition, &scene->GetOrientation(), position);
        position->z = GetAnimElevationFixup(&worldPosition) + position->z;
    }
}

/**
  \brief Loads a camera set chunk (byte swapped in place): its chunk id names the context; each child chunk
         holds a scene hash, a take count and the takes, which go into the scene's camera group (assembly
         takes and plain takes apart).
  \param set_chunk  The camera set chunk.
*/
// 0x83941F80
void ICEManager::LoadCameraSet(ICEChunk *set_chunk)
{
    set_chunk->EndianSwap();
    int contextID = TheICEContextManager.GetContextByChunkID(set_chunk->GetID())->GetID();

    bool warned = false;
    unsigned int size = set_chunk->GetSize();
    ICEChunk *chunk = set_chunk->GetFirst();
    ICEChunk *end = ICE::GetEnd(chunk, size);
    for (; chunk != end; chunk = chunk->GetNext())
    {
        chunk->EndianSwap();

        // Group header: the scene hash and the number of takes that follow.
        unsigned int *header = (unsigned int *)chunk->GetData();
        ICE::PlatEndianSwap(&header[0]);
        ICE::PlatEndianSwap(&header[1]);

        ICEGroup *group = TheICEContextManager.AddCameraGroup(contextID, header[0]);
        if (group == NULL)
        {
            if (!warned)
            {
                warned = true;
                printf("ICE WARNING: Could not load all Cameras.\n");
            }
            continue;
        }

        ICETakeData *takeData = (ICETakeData *)&header[2];
        int numTakes = header[1];
        for (int i = 0; i < numTakes; i++)
        {
            takeData->PlatEndianSwap();
            if (takeData->GetNumIntervals(eICE_CHANNEL_ASSEMBLY) != 0)
                group->AddAssembly(takeData);
            else
                group->AddTake(takeData);

            takeData = (ICETakeData *)((char *)takeData + takeData->ComputeActualSize());
        }
    }
}

/**
  \brief Unloads a camera set chunk loaded by LoadCameraSet: removes the camera group of each of its scenes,
         then all camera groups of its context.
  \param set_chunk  The camera set chunk.
*/
// 0x83941120
void ICEManager::UnloadCameraSet(ICEChunk *set_chunk)
{
    int contextID = TheICEContextManager.GetContextByChunkID(set_chunk->GetID())->GetID();

    unsigned int size = set_chunk->GetSize();
    ICEChunk *chunk = set_chunk->GetFirst();
    ICEChunk *end = ICE::GetEnd(chunk, size);
    for (; chunk != end; chunk = chunk->GetNext())
    {
        unsigned int sceneHash = *(unsigned int *)chunk->GetData();
        TheICEContextManager.RemoveCameraGroup(contextID, sceneHash);
    }

    TheICEContextManager.RemoveAll(contextID);
}

// LoadICECameras and UnloadICECameras sit on their lines in the original ICEManager.cpp: their asserts pass
// __LINE__ (830, 850).
/**
  \brief Loads an ICE camera bundle (byte swapped in place): every child chunk is a camera set (LoadCameraSet).
         Then lets the camera mover pick up the shake takes.
  \param ice_chunk  The bundle chunk.
*/
#line 824
// 0x83942230
void ICEManager::LoadICECameras(ICEChunk *ice_chunk)
{
    ice_chunk->EndianSwap();
    unsigned int id = ice_chunk->GetID();

    XCORE_ASSERT(id == ICE::CHUNK_ICE_BUNDLE);
    unsigned int size = ice_chunk->GetSize();
    ICEChunk *chunk = ice_chunk->GetFirst();
    ICEChunk *end = ICE::GetEnd(chunk, size);
    for (; chunk != end; chunk = chunk->GetNext())
        TheICEManager.LoadCameraSet(chunk);

    if (mCameraMover != NULL)
        mCameraMover->RegisterShakeData();
}

/**
  \brief Unloads an ICE camera bundle loaded by LoadICECameras.
  \param ice_chunk  The bundle chunk.
*/
#line 846
// 0x83941268
void ICEManager::UnloadICECameras(ICEChunk *ice_chunk)
{
    unsigned int id = ice_chunk->GetID();
    XCORE_ASSERT(id == ICE::CHUNK_ICE_BUNDLE);
    unsigned int size = ice_chunk->GetSize();
    ICEChunk *chunk = ice_chunk->GetFirst();
    ICEChunk *end = ICE::GetEnd(chunk, size);
    for (; chunk != end; chunk = chunk->GetNext())
        TheICEManager.UnloadCameraSet(chunk);
}
