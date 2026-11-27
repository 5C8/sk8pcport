// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Shared types of the living world (pedestrians, vehicles, props): its allocator base, entity and
/// timer enums, and small data records.

#ifndef LIVINGWORLD_DATATYPES_H
#define LIVINGWORLD_DATATYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/shared/animformats.h"
#include "coreallocator/icoreallocator.h"
#include "EASTL/allocator.h"
#include "EASTL/vector.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"

namespace Pathogen {

class NavRig;

} // namespace Pathogen

namespace Sk8 {

class ILivingEntity;
namespace LivingWorld {
namespace RAIN {

class IRAINItem;

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

namespace Sk8 {
namespace LivingWorld {

/// Base of the living world's allocated classes: an ICoreAllocator whose class operators new and
/// delete and Alloc/Free all forward to one shared allocator (sAllocator).
class MemBase : public EA::Allocator::ICoreAllocator
{
    static EA::Allocator::ICoreAllocator *sAllocator;

public:
    MemBase();

    virtual ~MemBase()
    {
    }

    static void *operator new(unsigned int size, const char *debug_name)
    {
        return MemBase::sAllocator->Alloc(size, debug_name, EA::Allocator::MEM_PERM);
    }

    static void *operator new(unsigned int, const char *, bool);

    static void *operator new(unsigned int, const char *, unsigned int);

    static void *operator new(unsigned int, void *place) { return place; } // not in the binary (always inlined)

    static void *operator new[](unsigned int, const char *);

    static void operator delete(void *, const char *, bool);

    static void operator delete(void *pMem)
    {
        MemBase::sAllocator->Free(pMem, 0);
    }

    static void operator delete(void *, const char *);

    static void operator delete[](void *);

    static void operator delete[](void *, const char *);

    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags)
    {
        return MemBase::sAllocator->Alloc(size, name, flags);
    }

    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags, unsigned int align, unsigned int alignOffset)
    {
        return MemBase::sAllocator->Alloc(size, name, flags, align, alignOffset);
    }

    virtual void Free(void *block, unsigned int size)
    {
        MemBase::sAllocator->Free(block, size);
    }

    void FreeMemory(void *);
};

/// The kinds of living world entity (skater, pedestrian, vehicle, prop, pedestrian group).
enum eBaseEntityType
{
    eBaseEntityType_SKATERTYPE = 0,
    eBaseEntityType_PEDESTRIANTYPE = 1,
    eBaseEntityType_VEHICLETYPE = 2,
    eBaseEntityType_PROPTYPE = 3,
    eBaseEntityType_PEDGROUPTYPE = 4,
    eBaseEntityType_Count = 5,
    eBaseEntityType_Invalid = 6,
};

/// Pedestrian types the debug spawner can create.
enum eDebugSpawnType
{
    eDebugSpawnType_BizMan = 0,
    eDebugSpawnType_BizWoman = 1,
    eDebugSpawnType_Jock01 = 2,
    eDebugSpawnType_Jock02 = 3,
    eDebugSpawnType_Jock03 = 4,
    eDebugSpawnType_Granny = 5,
    eDebugSpawnType_Security = 6,
    eDebugSpawnType_TeenMale01 = 7,
    eDebugSpawnType_TeenFemale01 = 8,
    eDebugSpawnType_TeenFemale02 = 9,
    eDebugSpawnType_AdultMale01 = 10,
    eDebugSpawnType_AdultMale02 = 11,
    eDebugSpawnType_AdultFemale01 = 12,
    eDebugSpawnType_AdultFemale02 = 13,
};

/// Whether an entity is locked in place or free to be picked up and moved.
enum eEntityPickupMode
{
    eEntityPickupMode_Locked = 0,
    eEntityPickupMode_Free = 1,
};

/// Ids of the game's callbacks for the animation command system's extract data commands
/// (matrices, SQTs).
enum eExtraxtMatrixCallbackID
{
    eExtraxtMatrixCallbackID_PoseBuffer = 2,
};

enum eExtraxtSQTCallbackID
{
    eExtraxtSQTCallbackID_LocalPose = 2,
};

/// Level of detail of an entity's presentation and of its simulation: high, low, none.
enum eLODType
{
    eLODType_HiFI = 0,
    eLODType_LoFI = 1,
    eLODType_NoFI = 2,
};

enum eLOSimType
{
    eLOSimType_HiFI = 0,
    eLOSimType_LoFI = 1,
    eLOSimType_NoFI = 2,
};

/// Categories of living world models (regular and marquee pedestrians, props, vehicles).
enum eLivingWorldModelCategory
{
    eLivingWorldModelCategory_RegularPedestrian = 0,
    eLivingWorldModelCategory_MarqueePedestrian = 1,
    eLivingWorldModelCategory_Prop = 2,
    eLivingWorldModelCategory_Vehicle = 3,
    eLivingWorldModelCategory_Count = 4,
};

/// How a navigation target is reached: chosen automatically, by an explicit A* search, or
/// directly (no seek, no A*).
enum eNavTargetMode
{
    eNavTargetMode_Auto = 0,
    eNavTargetMode_ExplicitDoAStar = 1,
    eNavTargetMode_ExplicitNoSeekNoAstar = 2,
};

/// The pedestrian bones a look-at post-adjustment turns (head to spine), and the hand/face
/// skeleton variants of pedestrian models.
enum ePedestrianBoneAdjust
{
    ePedestrianBoneAdjust_Head = 0,
    ePedestrianBoneAdjust_Neck1 = 1,
    ePedestrianBoneAdjust_Neck = 2,
    ePedestrianBoneAdjust_Spine3 = 3,
    ePedestrianBoneAdjust_Spine2 = 4,
    ePedestrianBoneAdjust_Spine1 = 5,
    ePedestrianBoneAdjust_Count = 6,
};

enum ePedestrianHandFaceTypes
{
    ePedestrianHandFaceTypes_4BoneHands6BoneFace = 0,
    ePedestrianHandFaceTypes_17BoneHands48BoneFace = 1,
    ePedestrianHandFaceTypes_Count = 2,
};

/// The parts of the road and intersection network (RAIN): roads and intersections.
enum eRAINItemType
{
    eRAINItemType_Road = 0,
    eRAINItemType_Intersection = 1,
    eRAINItemType_NumTypes = 2,
};

/// Ids of the game's callbacks for the animation command system's set data commands (matrices,
/// SQTs).
enum eSetMatrixCallbackID
{
    eSetMatrixCallbackID_InverseBindPose = 2,
};

enum eSetSQTCallbackID
{
    eSetSQTCallbackID_BindPose = 2,
    eSetSQTCallbackID_HeadTracking = 3,
};

/// Progress of a security guard's takedown of the skater.
enum eTakedownStatus
{
    eTakedownStatus_NotComplete = 0,
    eTakedownStatus_SuccessWaitForAnim = 1,
    eTakedownStatus_Success = 2,
    eTakedownStatus_Fail = 3,
};

/// The timers of a pedestrian's behaviour (warnings, chases, spectating, waiting...).
enum eTimerType
{
    eTimerType_NextWarnTimer = 0,
    eTimerType_InvestigateTimer = 1,
    eTimerType_ChaseSkaterOutViewTimer = 2,
    eTimerType_ChaseExhaustionTimer = 3,
    eTimerType_RestTimer = 4,
    eTimerType_OutOfViewTimer = 5,
    eTimerType_LookAtTimer = 6,
    eTimerType_AlertTimer = 7,
    eTimerType_TimedRangeRandom = 8,
    eTimerType_SpectatorBoredomTimer = 9,
    eTimerType_SpectatorCheerTimer = 10,
    eTimerType_AmbientBehaviourTimer = 11,
    eTimerType_CellPhoneTimer = 12,
    eTimerType_GatherTimer = 13,
    eTimerType_WanderWaitTimer = 14,
    eTimerType_NoSkateBuffer = 15,
    eTimerType_AttemptTakeDownTimeout = 16,
    eTimerType_TakeDownSuccessTimeout = 17,
    eTimerType_ReturnToGuardAreaIgnoreTimeout = 18,
    eTimerType_ProRecTimer = 19,
    eTimerType_TargetConverse = 20,
    eTimerType_AlternatePathingTimer = 21,
    eTimerType_StartChase = 22,
    eTimerType_ForceWarnTimer = 23,
    eTimerType_WaitAfterCheer = 24,
    eTimerType_FREETIMER = 25,
};

/// How the debug tools move an entity's transform: freely, snapped to the ground, locked, or not.
enum eTransformDebugMode
{
    eTransformDebugMode_Free = 0,
    eTransformDebugMode_ForceToGround = 1,
    eTransformDebugMode_Locked = 2,
    eTransformDebugMode_None = 3,
};

/// One census criterion: at least minEntities entities of a type and key. Defined ahead of
/// tCensusControlNode, whose EASTL vector of it needs it complete.
struct tCriteriaEntry
{
    eBaseEntityType entityType;
    unsigned __int64 entityKey;
    unsigned int minEntities;

    tCriteriaEntry(eBaseEntityType, unsigned __int64, unsigned int);

    bool operator<(const tCriteriaEntry &) const;
};

/// A census control point: within radius of position, the criteria list the entities the census
/// keeps there.
struct tCensusControlNode
{
    rw::math::vpu::VecFloat radius;
    rw::math::vpu::Vector3 position;
    eastl::vector<tCriteriaEntry,eastl::allocator> criteria;

    void AddCriteria(tCriteriaEntry);

    tCensusControlNode();

    ~tCensusControlNode();
};

/// Distance of an entity to the viewer, one entry per viewport: the distance vector, its length,
/// its rate of change and the surface normal.
struct tDistanceStack
{
    enum
    {
        maxViewports = 1,
    };

    const rw::math::vpu::VecFloat mMagnitude[1];
    const rw::math::vpu::VecFloat mMagnitudeDelta[1];
    const rw::math::vpu::Vector3 mVector[1];
    const rw::math::vpu::Vector3 mNormal[1];

    tDistanceStack()
    {
    }

    /**
      \brief Records a new distance for a viewport.
      \param magnitude  Length of the distance vector.
      \param distance   The distance vector.
      \param normal     The surface normal.
      \param idx        The viewport.
    */
    void Set(const rw::math::vpu::VecFloat &magnitude, const rw::math::vpu::Vector3 &distance, const rw::math::vpu::Vector3 &normal, unsigned int idx)
    {
        // The members are const for the readers; Set is their one writer. The delta is how far
        // the distance vector moved since the last Set, times 60 (one 60 Hz frame to a second).
        const_cast<rw::math::vpu::VecFloat &>(mMagnitudeDelta[idx]) = rw::math::vpu::Magnitude((mVector[idx] - distance) * 60.0f);
        const_cast<rw::math::vpu::VecFloat &>(mMagnitude[idx]) = magnitude;
        const_cast<rw::math::vpu::Vector3 &>(mVector[idx]) = distance;
        const_cast<rw::math::vpu::Vector3 &>(mNormal[idx]) = normal;
    }
};

/// An entity to update and its time step (sorted for execution).
struct tExecutionTarget
{
    Sk8::ILivingEntity *pEntity;
    float dT;

    tExecutionTarget(Sk8::ILivingEntity *pEntity, float dT)
    : dT(dT),
          pEntity(pEntity)
    {
    }

    bool operator<(const tExecutionTarget &rhs) const;
};

/// A line-of-sight test of a navigation rig queued for a batched ray cast, with its result.
struct tLineTestBatchEntry
{
    rw::math::vpu::Vector3 start;
    rw::math::vpu::Vector3 end;
    float fatness;
    float distance;
    Pathogen::NavRig *mpNavRig;
    unsigned int mRayId;
    bool mbTestSubmitted;

    tLineTestBatchEntry()
    {
    }

    virtual ~tLineTestBatchEntry()
    {
    }
};

/// A pedestrian locomotion speed and the major intent and turn intents used at it.
struct tLocomotionSpeedIntentMapping
{
    enum
    {
        kMaxAllowableTurnIntents = 5,
    };

    float Velocity;
    const char *MajorIntent;
    const char *AllowableTurnIntentValues[5];
};

/// The largest angle a look-at adjustment may turn one pedestrian bone.
struct tPedestrianBoneAdjustMap
{
    ePedestrianBoneAdjust BoneIndex;
    float MaxAngle;
};

/// Pedestrian replay records: a bone post-adjustment (bone and rotation), and a pedestrian's
/// blend pose buffer and bone adjustments.
struct tReplayBonePostAdjust
{
    char mBoneIndex;
    Anim::tQuatAxisAngle mBonePostAdjustQuat;
};

struct tPedestrianReplayData
{
    char BlendPoseBufferIndex;
    tReplayBonePostAdjust BoneAdjusts[6];
};

/// A road network (RAIN) item and the index of one of its parts.
struct tRAINItemData
{
    RAIN::IRAINItem *mpRAINItem;
    int mPartIndex;

    tRAINItemData(RAIN::IRAINItem *pRAINItem, int partIndex)
    : mpRAINItem(pRAINItem),
          mPartIndex(partIndex)
    {
    }

    tRAINItemData();

    bool operator<(const tRAINItemData &) const;
};

/// When ground and crouch collisions end during a pedestrian's recovery animation.
struct tRecoveryCollisionIntervals
{
    float GroundCollisionEndTime;
    float CrouchCollisionEndTime;
};

/// What to spawn: the entity type and its model key.
struct tSpawnData
{
    eBaseEntityType type;
    unsigned __int64 key;

    tSpawnData(eBaseEntityType, unsigned __int64);

    virtual ~tSpawnData();
};

/// Vehicle replay record: wheel spin and turn angles and the lights, packed in one word.
struct tVehicleReplayData
{
    unsigned int WheelSpinAngle : 16;
    unsigned int WheelTurnAngle : 8;
    unsigned int LightsStatus : 8;
};

/// A point a vehicle checks for pedestrians ahead: position and radius, whether it must stop
/// there, and the pedestrian found (eInvalidPedestrian for none).
struct tVehicleVisionCheckingPoint
{
    enum
    {
        eInvalidPedestrian = -1,
    };

    rw::math::vpu::Vector3 mPoint;
    rw::math::vpu::VecFloat mRadius;
    bool mCompulsoryStop;
    int mPedestrianId;

    tVehicleVisionCheckingPoint(const rw::math::vpu::Vector3 &_point, rw::math::vpu::VecFloat _radius, bool _compulsoryStop)
    : mPoint(_point),
          mRadius(_radius),
          mCompulsoryStop(_compulsoryStop),
          mPedestrianId(-1)
    {
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_DATATYPES_H
