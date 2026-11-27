// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The presentation objects of the simulation, audio, camera and debug overlay data: each one is
/// submitted from its simulation source to the data system every frame (PresentationObj) and read
/// back by the presentation side, also in replays.

#ifndef PRESENTATION_PRESENTATIONOBJECTS_H
#define PRESENTATION_PRESENTATIONOBJECTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "camera/cameraframe.h"
#include "challenge/challengestatus.h"
#include "dataman/irestoreable.h"
#include "debug/debugoverlay.h"
#include "EASTL/scoped_ptr.h"
#include "generated/attribsys/classes/aud_contacts.h"
#include "generated/attribsys/classes/debugmanager.h"
#include "generated/attribsys/classes/rendering.h"
#include "interfaces/irenderobject.h"
#include "physics/output/data/physout_collision.h"
#include "util/debugstringref.h"
#include "sim/sim.h"
#include "EASTL/fixed_hash_map.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xvector.h"
#include "EASTL/map.h"
#include "physics/iphysical.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xless.h"
#include "assman/assetid.h"
#include "pegasus/pegasus.h"
#include "rw/core/resource/resourcetarget.h"
#include "scaffold/util/StringPool.h"
#include "pegasus/raindata.h"
#include "xcore/containers/xhash_map.h"
#include "xcore/containers/xstring.h"
#include "recipes/hat_types.h"
#include "recipes/recipedefs.h"
#line 28

namespace DataSystem {

class DataProvider;

} // namespace DataSystem

namespace Sk8 {
namespace Input {

class InputSK8;

} // namespace Input

namespace Camera {

class ICamera;
class ShotEditor;

} // namespace Camera

class SkaterPresEntity;
template <typename T>
class PresentationObj;

/// The simulation state the presentation needs: the simulation tick and the last known simulation
/// rate (seconds per tick).
class SimPresentation
{
    friend class PresentationObj<SimPresentation>;
    typedef Simulation SourceObject;

    void DoSubmit(DataSystem::DataProvider *provider, const Simulation *obj_) const;
    void DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent);




































    unsigned int GetMaxBufferSize() const { return 8; }    // 0x82E47A60
public:
    SimPresentation();
    float GetLastKnownSimulationRate() const { return mPresentationStateData.mLastKnownSimRate; }    // 0x82CAD320
    /// The submitted data: tick and simulation rate (one physics update until known).
    struct Data
    {
        unsigned int mTick;
        float mLastKnownSimRate;


        Data() : mTick(0), mLastKnownSimRate(kUpdateTime) {}    // 0x82E47A70
    };

private:
    SimPresentation::Data mPresentationStateData;
    const SimPresentation::Data *mData;
    DebugStringRef mDebugStringTime;
};

/// Callbacks of the skater presentation entities into their owner: hips position and bone buffer of
/// a skater, removal of a skater entity.
class ISkaterPresentationEntityCallbacks
{
public:




    ISkaterPresentationEntityCallbacks() {}             // 0x82DF0A98
    virtual ~ISkaterPresentationEntityCallbacks() {}    // 0x82DF0AB0

    virtual rw::math::vpu::Vector3 GetHipsPos(unsigned int) const = 0;

    virtual const rw::math::vpu::Matrix44 *GetSkaterBoneBuffer(unsigned int) const = 0;

    virtual void RemoveSkater(SkaterPresEntity *) = 0;
};

/// What the audio system reads of the simulation: per skater the board, body, contact and trick state
/// (SkaterData, interpolated between frames), the vehicles and pedestrians near the camera, and the
/// global sound keys and game state.
class AudioPresentation
{
    friend class PresentationObj<AudioPresentation>;
    typedef SkaterManager SourceObject;


    unsigned int GetMaxBufferSize() const { return 5124; }    // 0x82E47A90
    void DoSubmit(DataSystem::DataProvider *provider, const SkaterManager *obj_) const;
    void DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent);
public:
    /// Global audio state: emitter, ambience and reverb keys, challenge type, ranks, game mode.
    struct GlobalData
    {
        int globalStamp;
        unsigned __int64 emitterKey;
        unsigned __int64 ambienceKey;
        unsigned __int64 reverbKey;
        Challenge::eChallengeTypes challengeType;
        unsigned int isPlayerProvidingInput : 1;
        unsigned int heroRank : 2;
        unsigned int antiHeroRank : 2;
        unsigned int isInOnlineGame : 1;
        unsigned int gameMode : 3;
        unsigned int padding : 23;
    };
    /// The audio state of one skater.
    struct SkaterData
    {
        int playerIndex;
        bool local;
        bool ghosted;
        rw::math::vpu::Vector3 skaterPos;
        rw::math::vpu::Vector3 skaterLook;
        rw::math::vpu::Vector3 skaterVel;
        rw::math::vpu::Vector3 boardPos;
        rw::math::vpu::Vector3 boardLook;
        rw::math::vpu::Vector3 boardVel;
        Physics::eGrindType grindType;
        int numWheelsOnGround;
        float turn;
        float boardSpeed;
        float playerSpeed;
        float grindImpact;
        float wheelSlide;
        float timeInAir;
        float timeToLand;
        float jumpHeight;
        float jumpFraction;
        float deckTilt;
        float playerAngularVel;
        unsigned int inAir : 1;
        unsigned int isPushing : 1;
        unsigned int isGenerallyPushing : 1;
        unsigned int footBreaking : 1;
        unsigned int manualBreaking : 1;
        unsigned int isManual : 1;
        unsigned int isRailGrind : 1;
        unsigned int isPerformingTrick : 1;
        unsigned int isTrickWithScrape : 1;
        unsigned int flLanded : 1;
        unsigned int frLanded : 1;
        unsigned int rlLanded : 1;
        unsigned int rrLanded : 1;
        unsigned int flLevel : 2;
        unsigned int frLevel : 2;
        unsigned int rlLevel : 2;
        unsigned int rrLevel : 2;
        unsigned int frontTruckInContact : 1;
        unsigned int backTruckInContact : 1;
        unsigned int deckInContact : 1;
        unsigned int leftFootOnDeck : 1;
        unsigned int rightFootOnDeck : 1;
        unsigned int isWipingOut : 1;
        unsigned int isWipeOutOver : 1;
        unsigned int wheelHardness : 1;
        unsigned int isGrabbingRight : 1;
        unsigned int isGrabbingLeft : 1;
        unsigned int isReverting : 1;
        rw::math::vpu::Vector3 wheelPos[4];
        rw::math::vpu::Vector3 deckLocalXYZAngularSpeed;
        float leftFootYSpeed;
        float rightFootYSpeed;
        float leftFootAngularSpeed;
        float rightFootAngularSpeed;
        Physics::SkeletonCollisionInfoAudio skeletonCollisionInfo;
        int trickType;
        Audio::eAudioMaterialTypes wheelMaterial[4];
        pegasus::tSurfacePatternType surfacePattern[4];
        Audio::eAudioMaterialTypes frontTruckMaterial;
        Audio::eAudioMaterialTypes backTruckMaterial;
        Audio::eAudioMaterialTypes deckMaterial;
        float deckSlideSpeed;
        float deckContactForce;
        rw::math::vpu::Vector3 boardUp;
        Audio::eAudioMaterialTypes grindMaterial;
        float absorptionCompression;
        int score;
        int wipedoutTrickScore;
        int linescore;
        Audio::eSk8Characters character;
        unsigned int isAvoidingByBraking : 1;
        unsigned int isAvoidingByTurning : 1;
        unsigned int isCelebrating : 1;
        unsigned int wipeoutSeen : 1;
        unsigned int respawnSeen : 1;
        unsigned int bigTrickSeen : 1;
        unsigned int bigTrickCompleted : 1;
        unsigned int canSeePlayer : 1;
        unsigned int announcerscore : 20;
        unsigned int aiPadding : 4;
    };
    /// The audio state of one vehicle.
    struct VehicleData
    {
        int vehicleStamp;
        float acceleration;
        float speed;
        float distanceToCamera;
        int hornState;
        unsigned int vehicleID;
        int isSkidding;
        unsigned __int64 engineKey;
    };
    /// The audio state of one pedestrian.
    struct PedestrianData
    {
        int pedestrianStamp;
        unsigned int isStopped : 1;
        unsigned int isJog : 1;
        unsigned int isLeftFootInContact : 1;
        unsigned int isRightFootInContact : 1;
        unsigned int wasPlayerCollision : 1;
        unsigned int padding : 27;
        float distance;
        unsigned int pedestrianID;
        float speed;
        unsigned __int64 pedestrianKey;
        Audio::ePedestrianAudioState state;
    };
private:
    static const int mVehicleStamp = 0x12121;
    static const int mPedestrianStamp = 0x45454;
    static const int mGlobalStamp = 0x78787;
    float mGameSpeed;
    bool mIsRewinding;
    const AudioPresentation::SkaterData *mSkater;
    const AudioPresentation::SkaterData *mLocal;
    unsigned int mCount;
    Attrib::Gen::aud_contacts mContactsAttrib;
    const AudioPresentation::VehicleData *mVehicle;
    unsigned int mVehicleCount;
    const AudioPresentation::PedestrianData *mPedestrian;
    unsigned int mPedestrianCount;
    const AudioPresentation::GlobalData *mGlobalData;
    AudioPresentation::SkaterData mInterpolatedSkater[7];
    static Audio::eSk8Characters mSk8CharacterMap[45];
    bool mValidGlobalData;
    AudioPresentation::GlobalData mGlobalDataBackup;
public:
    AudioPresentation();



    float GetGameSpeed() const { return mGameSpeed; }       // 0x828BD7D0
    bool IsRewinding() const { return mIsRewinding; }       // 0x8290C760

    unsigned int GetSkaterCount() const { return mCount; }  // 0x828BD7E0
    const AudioPresentation::SkaterData &GetSkater(unsigned int idx) const { XCORE_ASSERT(idx<mCount); return mSkater[idx]; }    // 0x8290C770
    const AudioPresentation::SkaterData *GetLocalSkater() const { return mLocal; }    // 0x828BD7F0
    const AudioPresentation::SkaterData &GetInterpolatedSkater(unsigned int idx) const { XCORE_ASSERT(idx<mCount); return mInterpolatedSkater[idx]; }    // 0x82E3B8C8

    unsigned int GetVehicleCount() const { return mVehicleCount; }    // 0x82957740

    const AudioPresentation::VehicleData *GetVehicle(unsigned int idx) const { XCORE_ASSERT(idx<=mVehicleCount); return &mVehicle[idx]; }    // 0x82957750

    unsigned int GetPedestrianCount() const { return mPedestrianCount; }    // 0x829577E0

    const AudioPresentation::PedestrianData *GetPedestrian(unsigned int idx) const { XCORE_ASSERT(idx<=mPedestrianCount); return &mPedestrian[idx]; }    // 0x829577F0
    /// The global data of the last frame that had any; NULL before.
    // 0x828BD800
    const AudioPresentation::GlobalData *GetGlobalData() const { return mValidGlobalData ? &mGlobalDataBackup : NULL; }

private:
    int ConvertToImpactLevelFromForce(float value) const;

    bool TrickWithScrape(const Util::FastString<36> name) const;

    int GetTrickType(const Util::FastString<36> name) const;

    /**
      \brief The audio character of a marquee skater recipe.
      \param recipe  The recipe.
      \return       Its character; eSk8Character_Max for a recipe past the table.
    */
    // 0x82E47AA0

    Audio::eSk8Characters PresAudioCharacter(Schema::eMarqueeRecipe recipe) const
    {
        if ((unsigned int)recipe <= Schema::eMarqueeRecipe_by_filename)
            return mSk8CharacterMap[recipe];
        return Audio::eSk8Character_Max;
    }

    void TestGlobalData();
};

/// The camera the presentation renders with: the interpolated frames of the game cameras, the
/// manual (debug), shot editor and observer cameras, and the ICE (cutscene editor) camera overrides.
class CameraPresentation : private Render::IRenderObject
{
    friend class PresentationObj<CameraPresentation>;
    typedef Camera::CameraManager SourceObject;
public:
    enum
    {
        MAX_CAMERAS = 16,
    };
private:








    unsigned int GetMaxBufferSize() const { return 3072; }    // 0x82E47AD0
    void DoSubmit(DataSystem::DataProvider *provider, const Camera::CameraManager *obj_) const;
    void DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent);
public:
    CameraPresentation();
    virtual ~CameraPresentation();
    void Input(Input::InputSK8 *input, bool inReplay, bool allowTeleport, const Simulation *sim);
    void SetManualCamMode(bool bEnable);
    // Cycle through the cameras (the last one is the static camera; NextCamera skips it).
    void NextCamera() { if (mCount != 0) mCurrent = (mCurrent + 1) % (mCount - 1); }    // 0x82E47AE0
    void PrevCamera() { if (mCount != 0) mCurrent = (mCurrent == 0 ? mCount - 1 : mCurrent) - 1; }    // 0x82E47B20

    void SetCurrentCamera(unsigned int index) { mCurrent = index; }    // 0x829E74B8
    void SetCurrentCameraToStatic() { mCurrent = mCount - 1; }       // 0x829E74C8
    void SetCurrentCameraToGame() { mCurrent = 0; }                  // 0x829E74E0

    unsigned int GetCurrentCamera() const { return mCurrent; }       // 0x82DF0B28
    float GetViewportWidth() const;
    float GetViewportHeight() const;

    rw::math::vpu::Vector3 GetPosition() const { return GetMatrix().GetW(); }    // 0x828D7408
    rw::math::vpu::Vector3 GetHeading() const { return GetMatrix().GetZ(); }     // 0x828D7460
    /// The camera matrix: the ICE camera's while ICE drives the camera, else the current frame's.
    rw::math::vpu::Matrix44Affine GetMatrix() const    // 0x828034F0
    {
        if (mICECameraActive)
            return mICEMatrix;
        return GetCurrentData().GetMatrix();
    }

    /// The camera matrix of the previous frame (ICE or the current frame's).
    // 0x82EF4DC0



    rw::math::vpu::Matrix44Affine GetMatrixPrevious() const
    {
        if (mICECameraActive)
            return mICEMatrixPrevious;
        return GetCurrentData().GetMatrixPrevious();
    }

    rw::math::vpu::Vector3 GetVelocity() const;

    rw::math::vpu::Vector3 GetAngularVelocity() const;

    float GetMotionBlurMultiplier() const;

    float GetFOVY() const;

    float GetNearPlane() const;

    float GetFarPlane() const;

    float GetLetterBoxHeight() const;

    float GetDOFDepth() const;

    float GetDOFFocalDistance() const;

    float GetDOFBlurFalloff() const;

    float GetDOFBlurIntensity() const;

    // A hard cut: the next ICE matrix is also the previous one (no motion blur across the cut).
    // 0x82A69D20



























    void SetICEHardCut() { mICEFirstFrame = true; }

    // 0x82F545C8

    void StartICECamera() { mICECameraActive = true; mICEFirstFrame = true; }

    // 0x82F545E0

    void EndICECamera() { mICECameraActive = false; }
    bool IsICECamera() const { return mICECameraActive; }    // 0x82F545F0


    void SetICENearPlane(float z) { mICENearPlane = z; }    // 0x82A69D30
    // The first matrix after a hard cut is its own previous matrix.
    void SetICEMatrix(rw::math::vpu::Matrix44Affine mtx)    // 0x82A69D40
    {
        if (mICEFirstFrame)
        {
            mICEFirstFrame = false;
            mICEMatrixPrevious = mtx;
        }
        else
            mICEMatrixPrevious = mICEMatrix;
        mICEMatrix = mtx;
    }

    void SetICEFOV(float fov) { mICEFOV = fov; }                                                // 0x82A69E08
    float GetICEFOV() const { return mICEFOV; }                                                  // 0x82A69E18
    void SetICELetterBoxHeight(float height) { mICELetterBoxHeight = height; }                   // 0x82A69E28
    void SetICEDOFDepth(float depth) { mICEDOFDepth = depth; }                                   // 0x82A69E38
    void SetICEDOFFocalDistance(float focal_distance) { mICEDOFFocalDistance = focal_distance; }  // 0x82A69E48
    void SetICEDOFBlurFalloff(float blur_falloff) { mICEDOFBlurFalloff = blur_falloff; }          // 0x82A69E58
    void SetICEDOFBlurIntensity(float blur_intensity) { mICEDOFBlurIntensity = blur_intensity; }  // 0x82A69E68

    void SetManualCameraData(rw::math::vpu::Matrix44Affine manualCamMatrix);

    void SetManualCameraData(rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 dir, float fov);

    void JuiceSetManualCameraData(rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 dir, rw::math::vpu::Vector3 up, rw::math::vpu::Vector3 heading, float fov);

    void JuiceSetCameraDrawDebugPosition(bool enabled);

    void SetManualCameraPos(rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 dir);


    void EnableObserverCam(bool enable) { mEnableObserverCam = enable; }    // 0x82E47B58

    void SetShotEditorCamMode(bool bEnable, const Simulation *sim);
    bool InShotEditor() const { return mShotCamEnabled; }    // 0x82E47B68

private:
    /**
      \brief The frame of the current camera, under the manual camera lock: the frame its camera index
             override names if valid, else the shot editor camera, the manual camera (also when
             there are no cameras) or the current camera's own frame.
    */
    // 0x827F48A0








    const Camera::CameraFrame &GetCurrentData() const
    {
        // The lock is taken in a const member: the frames change under it.
        EA::Thread::Mutex &mutex = const_cast<EA::Thread::Mutex &>(mManualCamMutex);
        mutex.Lock();
        const int frameIndex = mInterpolatedData[mCurrent].GetCameraIndexOverride();
        if (frameIndex != -1 && frameIndex < (int)mCount)
        {
            mutex.Unlock();
            return mInterpolatedData[frameIndex];
        }
        if (mShotCamEnabled)
        {
            mutex.Unlock();
            return mShotCam;
        }
        if (!mManualCamEnabled && mCount != 0)
        {
            const Camera::CameraFrame &frame = mInterpolatedData[mCurrent];
            mutex.Unlock();
            return frame;
        }
        mutex.Unlock();
        return mManualCam;
    }

    void UpdateManualCam(Input::InputSK8 *input, const Simulation *sim, bool bTeleportAllowed);
    rw::math::vpu::Matrix44Affine LerpCameraMatrix(const rw::math::vpu::Matrix44Affine &, const rw::math::vpu::Matrix44Affine &, float);
    void DrawCameraInfo(rw::math::vpu::Matrix44Affine &currentMatrix, float &currentFOV);
    virtual void Draw();
    EA::Thread::Mutex mManualCamMutex;
    float camLetterBoxHeight;
    float camDOFDepth;
    float camDOFFocalDistance;
    float camDOFBlurFalloff;
    float camDOFBlurIntensity;
    Camera::CameraFrame mInterpolatedData[16];
    unsigned int mCount;
    Attrib::Gen::rendering mRenderAttribs;
    Attrib::Gen::debugmanager mDebugAttribs;
    unsigned int mCurrent;
    Camera::CameraFrame mManualCam;
    bool mManualCamEnabled;
    Camera::CameraFrame mShotCam;
    bool mShotCamEnabled;
    bool mEnableObserverCam;
    eastl::scoped_ptr<Camera::ShotEditor,eastl::smart_ptr_deleter<Camera::ShotEditor> > mShotEditor;
    eastl::scoped_ptr<Camera::ICamera,eastl::smart_ptr_deleter<Camera::ICamera> > mShotEditorCamera;
    bool mICECameraActive;
    bool mICEFirstFrame;
    rw::math::vpu::Matrix44Affine mICEMatrix;
    rw::math::vpu::Matrix44Affine mICEMatrixPrevious;
    float mICEFOV;
    float mICENearPlane;
    float mICELetterBoxHeight;
    float mICEDOFDepth;
    float mICEDOFFocalDistance;
    float mICEDOFBlurFalloff;
    float mICEDOFBlurIntensity;
};

/// The debug overlay drawn over the game: the overlay data submitted by Debug::DebugOverlay.
class DebugOverlayPresentation : private Render::IRenderObject
{
    friend class PresentationObj<DebugOverlayPresentation>;
    typedef Debug::DebugOverlay SourceObject;
    Attrib::Gen::rendering mRenderAttribs;
    const void *mData;
    unsigned int mSize;
    bool mEnabled;
    DebugStringRef mDebugBandwidth;




    unsigned int GetMaxBufferSize() const { return 0x40000; }    // 0x82E47B78
    void DoSubmit(DataSystem::DataProvider *provider, const Debug::DebugOverlay *obj_) const;
    void DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent);
public:
    DebugOverlayPresentation();
    void SetEnabled(bool enabled) { mEnabled = enabled; }    // 0x82E47B88
    virtual ~DebugOverlayPresentation();

    bool GetEnabled(bool) const;

private:
    virtual void Draw();
};

} // namespace Sk8

extern unsigned __int64 verbhash[24];

#endif // PRESENTATION_PRESENTATIONOBJECTS_H
