// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::camera: generated accessors for the "camera" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_CAMERA_H
#define GENERATED_ATTRIBSYS_CLASSES_CAMERA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "ext-include/maths/matrix.h"
#include "util/pointgraph.h"
#include "sk8extern/challenge/challengetypes.h"
namespace Attrib {
namespace Gen {

/// Camera system tuning: the physical camera rig (arm, mount, base and subject dummy masses and
/// drives), subject tracking, collision avoidance, shot transitions, near clipping and the camera
/// debug displays.
class camera : private Attrib::Instance
{
    typedef float TypeOf_AnchorTransitionDuration;
    typedef float TypeOf_AngularYawSpeedForMaxDutch;
    typedef Attrib::Types::Vector4 TypeOf_ArmAngularDrive;
    typedef Attrib::Types::Vector4 TypeOf_ArmAngularDriveColliding;
    typedef float TypeOf_ArmLength;
    typedef float TypeOf_ArmLengthChangeSpeed;
    typedef Attrib::Types::Vector4 TypeOf_ArmLinearDrive;
    typedef float TypeOf_ArmMass;
    typedef float TypeOf_ArmRadius;
    typedef Attrib::Types::Vector4 TypeOf_ArmTopAngularDrive;
    typedef Attrib::Types::Vector4 TypeOf_ArmTopLinearDrive;
    typedef float TypeOf_AvoidanceEaseOut;
    typedef float TypeOf_AvoidanceLookahead;
    typedef float TypeOf_AvoidanceSmoothing;
    typedef Attrib::Types::Vector4 TypeOf_BaseAngularDrive;
    typedef Attrib::Types::Vector4 TypeOf_BaseLinearDrive;
    typedef float TypeOf_BaseMass;
    typedef unsigned char TypeOf_BlendFunction;
    typedef float TypeOf_CollisionInterpolationDuration;
    typedef bool TypeOf_DisableAngularDrives;
    typedef bool TypeOf_DisableCollisionAvoidance;
    typedef bool TypeOf_DisableLinearDrives;
    typedef bool TypeOf_DisablePhysicalRig;
    typedef bool TypeOf_DisableReplayGameCameras;
    typedef bool TypeOf_DisableRigCollision;
    typedef float TypeOf_DutchInterpolationSpeed;
    typedef float TypeOf_HeadingChangeResponseSpeed;
    typedef float TypeOf_HeadingDamping;
    typedef float TypeOf_HeadingSmoothing;
    typedef float TypeOf_HeadingSpring;
    typedef bool TypeOf_InvertPitch;
    typedef bool TypeOf_LockCameraLookatToHorizonPoint;
    typedef bool TypeOf_LockShot;
    typedef float TypeOf_MirroringSpeed;
    typedef bool TypeOf_MirrorStanceTest;
    typedef Attrib::Types::Vector4 TypeOf_MountAngularDrive;
    typedef Attrib::Types::Vector4 TypeOf_MountLinearDrive;
    typedef float TypeOf_MountMass;
    typedef float TypeOf_MountRadius;
    typedef float TypeOf_NearClipMax;
    typedef float TypeOf_NearClipMin;
    typedef float TypeOf_NearClipTransitionTime;
    typedef const char *TypeOf_NewShotName;
    typedef float TypeOf_PanMinSmoothing;
    typedef float TypeOf_PanPenumbra;
    typedef float TypeOf_PanReactionTime;
    typedef Sk8::PointGraphData8 TypeOf_PanSmoothingCurve;
    typedef float TypeOf_PanUmbra;
    typedef float TypeOf_PumpingMinAcceleration;
    typedef float TypeOf_PumpTime;
    typedef Sk8::PointGraphData8 TypeOf_PushCurve;
    typedef float TypeOf_PushMaxSmoothing;
    typedef float TypeOf_PushMinSmoothing;
    typedef float TypeOf_PushTime;
    typedef float TypeOf_RigAngularDrag;
    typedef float TypeOf_RigCollision;
    typedef float TypeOf_RigDynamicFriction;
    typedef float TypeOf_RigLinearDrag;
    typedef float TypeOf_RigRestitution;
    typedef float TypeOf_RigStaticFriction;
    typedef Attrib::Types::Matrix TypeOf_SCurve;
    typedef bool TypeOf_ShowAvoidanceDebug;
    typedef bool TypeOf_ShowAvoidanceMeter;
    typedef bool TypeOf_ShowBlendDebug;
    typedef bool TypeOf_ShowCompassDebug;
    typedef bool TypeOf_ShowConditionValues;
    typedef bool TypeOf_ShowDebugInfo;
    typedef bool TypeOf_ShowFourThreeLimits;
    typedef bool TypeOf_ShowFrontsideAngle;
    typedef bool TypeOf_ShowHorizonLine;
    typedef bool TypeOf_ShowParameterValues;
    typedef bool TypeOf_ShowPathActual;
    typedef bool TypeOf_ShowPathAuthored;
    typedef bool TypeOf_ShowPrecisionParameters;
    typedef bool TypeOf_ShowReferencePoint;
    typedef bool TypeOf_ShowShotHeading;
    typedef bool TypeOf_ShowSkaterTrajectory;
    typedef bool TypeOf_ShowThirds;
    typedef bool TypeOf_ShowTrajectoryInfo;
    typedef float TypeOf_StaticTransitionDuration;
    typedef Attrib::Types::Vector4 TypeOf_SubjectDummyAngularDrive;
    typedef Attrib::Types::Vector4 TypeOf_SubjectDummyLinearDrive;
    typedef float TypeOf_SubjectDummyMass;
    typedef float TypeOf_SubjectTrackerAccelerationForMaxSmoothing;
    typedef float TypeOf_SubjectTrackerDamping;
    typedef float TypeOf_SubjectTrackerMaxAcceleration;
    typedef float TypeOf_SubjectTrackerMaxSpeed;
    typedef float TypeOf_SubjectTrackerReactionTime;
    typedef float TypeOf_SubjectTrackerSmoothingDuration;
    typedef float TypeOf_SubjectTrackerSmoothingMax;
    typedef float TypeOf_SubjectTrackerSmoothingMin;
    typedef Attrib::Types::Matrix TypeOf_SubjectTrackerSmoothingTimeCurve;
    typedef float TypeOf_SubjectTrackerSpring;
    typedef float TypeOf_TiltReactionTime;
    typedef float TypeOf_TurningCentredDeadzone;
    typedef float TypeOf_YOffset;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Attrib::Types::Matrix SCurve;
        Attrib::Types::Matrix SubjectTrackerSmoothingTimeCurve;
        Attrib::Types::Vector4 MountLinearDrive;
        Attrib::Types::Vector4 ArmLinearDrive;
        Attrib::Types::Vector4 ArmAngularDriveColliding;
        Attrib::Types::Vector4 ArmTopAngularDrive;
        Attrib::Types::Vector4 ArmTopLinearDrive;
        Attrib::Types::Vector4 MountAngularDrive;
        Attrib::Types::Vector4 BaseLinearDrive;
        Attrib::Types::Vector4 SubjectDummyLinearDrive;
        Attrib::Types::Vector4 SubjectDummyAngularDrive;
        Attrib::Types::Vector4 ArmAngularDrive;
        Attrib::Types::Vector4 BaseAngularDrive;
        const char *NewShotName;
        Sk8::PointGraphData8 PushCurve;
        Sk8::PointGraphData8 PanSmoothingCurve;
        bool LockCameraLookatToHorizonPoint;
        float MountRadius;
        float PanUmbra;
        float RigAngularDrag;
        bool ShowCompassDebug;
        float PanPenumbra;
        float ArmLength;
        float ArmMass;
        bool InvertPitch;
        float TurningCentredDeadzone;
        float HeadingSmoothing;
        bool ShowDebugInfo;
        float RigDynamicFriction;
        float SubjectTrackerSmoothingMin;
        float PushTime;
        float PushMaxSmoothing;
        bool DisableAngularDrives;
        float BaseMass;
        float AngularYawSpeedForMaxDutch;
        float RigCollision;
        bool ShowFourThreeLimits;
        float TiltReactionTime;
        float SubjectTrackerSmoothingMax;
        float YOffset;
        bool ShowConditionValues;
        bool ShowPathActual;
        float SubjectTrackerAccelerationForMaxSmoothing;
        float MirroringSpeed;
        bool ShowShotHeading;
        bool MirrorStanceTest;
        float AnchorTransitionDuration;
        bool ShowTrajectoryInfo;
        bool DisableRigCollision;
        bool ShowPathAuthored;
        float RigLinearDrag;
        float AvoidanceEaseOut;
        float DutchInterpolationSpeed;
        float SubjectTrackerReactionTime;
        float SubjectTrackerDamping;
        float ArmRadius;
        float CollisionInterpolationDuration;
        float SubjectTrackerSpring;
        bool ShowPrecisionParameters;
        float SubjectDummyMass;
        float SubjectTrackerMaxAcceleration;
        bool DisableReplayGameCameras;
        float PanMinSmoothing;
        bool ShowThirds;
        bool ShowAvoidanceMeter;
        bool DisableLinearDrives;
        float RigStaticFriction;
        bool LockShot;
        float HeadingDamping;
        float ArmLengthChangeSpeed;
        float RigRestitution;
        bool ShowBlendDebug;
        bool ShowHorizonLine;
        bool ShowAvoidanceDebug;
        float PushMinSmoothing;
        bool ShowReferencePoint;
        float HeadingSpring;
        float AvoidanceLookahead;
        float SubjectTrackerSmoothingDuration;
        bool DisablePhysicalRig;
        bool ShowFrontsideAngle;
        bool ShowParameterValues;
        bool DisableCollisionAvoidance;
        bool ShowSkaterTrajectory;
        float PanReactionTime;
        float MountMass;
        float HeadingChangeResponseSpeed;
        float SubjectTrackerMaxSpeed;
        unsigned char BlendFunction;
    };

    // 0x82961950
    static unsigned __int64 ClassKey()
    {
        return 0x55D801EDE7E338B6ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82971928
    camera(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    camera(const Attrib::RefSpec &, unsigned int);

    camera(const Attrib::Instance &);

    // 0x829718C8
    camera(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x829618F8
    ~camera()
    {
    }

    unsigned __int64 GetClass() const;

    // 0x82961908
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // 0x82961900
    Attrib::Instance &GetBase()
    {
        return *this;
    }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    // 0x82961910
    const camera &operator=(const Attrib::Instance &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    // 0x829719C8
    const camera &operator=(const camera &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const camera &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const camera &) const;

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::GetParent;
    using Attrib::Instance::SetParent;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::IsDynamic;
    using Attrib::Instance::GetDynamicCollection;
    using Attrib::Instance::GetConstCollection;
    using Attrib::Instance::GetParentCollection;
    using Attrib::Instance::Get;
    using Attrib::Instance::Lookup;
    using Attrib::Instance::Contains;
    using Attrib::Instance::Iterator;
    using Attrib::Instance::LocalAttribCount;
    using Attrib::Instance::Add;
    using Attrib::Instance::Remove;
    using Attrib::Instance::Unmodify;
    using Attrib::Instance::Reserve;
    using Attrib::Instance::Flatten;
    using Attrib::Instance::Clone;
    using Attrib::Instance::Merge;
    using Attrib::Instance::GetMsgPort;
    using Attrib::Instance::SetMsgPort;

    const float &AnchorTransitionDuration() const;

    bool AnchorTransitionDuration(float &) const;

    bool AnchorTransitionDuration(Attrib::TAttrib<float> &) const;

    bool Set_AnchorTransitionDuration(const float &);

    const float &AngularYawSpeedForMaxDutch() const;

    bool AngularYawSpeedForMaxDutch(float &) const;

    bool AngularYawSpeedForMaxDutch(Attrib::TAttrib<float> &) const;

    bool Set_AngularYawSpeedForMaxDutch(const float &);

    const Attrib::Types::Vector4 &ArmAngularDrive() const;

    bool ArmAngularDrive(Attrib::Types::Vector4 &) const;

    bool ArmAngularDrive(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_ArmAngularDrive(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &ArmAngularDriveColliding() const;

    bool ArmAngularDriveColliding(Attrib::Types::Vector4 &) const;

    bool ArmAngularDriveColliding(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_ArmAngularDriveColliding(const Attrib::Types::Vector4 &);

    const float &ArmLength() const;

    bool ArmLength(float &) const;

    bool ArmLength(Attrib::TAttrib<float> &) const;

    bool Set_ArmLength(const float &);

    const float &ArmLengthChangeSpeed() const;

    bool ArmLengthChangeSpeed(float &) const;

    bool ArmLengthChangeSpeed(Attrib::TAttrib<float> &) const;

    bool Set_ArmLengthChangeSpeed(const float &);

    const Attrib::Types::Vector4 &ArmLinearDrive() const;

    bool ArmLinearDrive(Attrib::Types::Vector4 &) const;

    bool ArmLinearDrive(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_ArmLinearDrive(const Attrib::Types::Vector4 &);

    const float &ArmMass() const;

    bool ArmMass(float &) const;

    bool ArmMass(Attrib::TAttrib<float> &) const;

    bool Set_ArmMass(const float &);

    const float &ArmRadius() const;

    bool ArmRadius(float &) const;

    bool ArmRadius(Attrib::TAttrib<float> &) const;

    bool Set_ArmRadius(const float &);

    const Attrib::Types::Vector4 &ArmTopAngularDrive() const;

    bool ArmTopAngularDrive(Attrib::Types::Vector4 &) const;

    bool ArmTopAngularDrive(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_ArmTopAngularDrive(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &ArmTopLinearDrive() const;

    bool ArmTopLinearDrive(Attrib::Types::Vector4 &) const;

    bool ArmTopLinearDrive(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_ArmTopLinearDrive(const Attrib::Types::Vector4 &);

    // 0x82971A08
    const float &AvoidanceEaseOut() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AvoidanceEaseOut;
    }

    bool AvoidanceEaseOut(float &) const;

    bool AvoidanceEaseOut(Attrib::TAttrib<float> &) const;

    bool Set_AvoidanceEaseOut(const float &);

    // 0x82971A18
    const float &AvoidanceLookahead() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AvoidanceLookahead;
    }

    bool AvoidanceLookahead(float &) const;

    bool AvoidanceLookahead(Attrib::TAttrib<float> &) const;

    bool Set_AvoidanceLookahead(const float &);

    // 0x82961970
    const float &AvoidanceSmoothing() const
    {
        const TypeOf_AvoidanceSmoothing *value = static_cast<const TypeOf_AvoidanceSmoothing *>(GetAttributePointer(0x4A8EB4E3CD260A0Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AvoidanceSmoothing *>(Attrib::DefaultDataArea(sizeof(TypeOf_AvoidanceSmoothing)));
    }

    bool AvoidanceSmoothing(float &) const;

    bool AvoidanceSmoothing(Attrib::TAttrib<float> &) const;

    bool Set_AvoidanceSmoothing(const float &);

    const Attrib::Types::Vector4 &BaseAngularDrive() const;

    bool BaseAngularDrive(Attrib::Types::Vector4 &) const;

    bool BaseAngularDrive(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_BaseAngularDrive(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &BaseLinearDrive() const;

    bool BaseLinearDrive(Attrib::Types::Vector4 &) const;

    bool BaseLinearDrive(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_BaseLinearDrive(const Attrib::Types::Vector4 &);

    const float &BaseMass() const;

    bool BaseMass(float &) const;

    bool BaseMass(Attrib::TAttrib<float> &) const;

    bool Set_BaseMass(const float &);

    // 0x82971A28
    const unsigned char &BlendFunction() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BlendFunction;
    }

    bool BlendFunction(unsigned char &) const;

    bool BlendFunction(Attrib::TAttrib<unsigned char> &) const;

    bool Set_BlendFunction(const unsigned char &);

    // 0x82971A38
    const float &CollisionInterpolationDuration() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CollisionInterpolationDuration;
    }

    bool CollisionInterpolationDuration(float &) const;

    bool CollisionInterpolationDuration(Attrib::TAttrib<float> &) const;

    bool Set_CollisionInterpolationDuration(const float &);

    const bool &DisableAngularDrives() const;

    bool DisableAngularDrives(bool &) const;

    bool DisableAngularDrives(Attrib::TAttrib<bool> &) const;

    bool Set_DisableAngularDrives(const bool &);

    const bool &DisableCollisionAvoidance() const;

    bool DisableCollisionAvoidance(bool &) const;

    bool DisableCollisionAvoidance(Attrib::TAttrib<bool> &) const;

    bool Set_DisableCollisionAvoidance(const bool &);

    const bool &DisableLinearDrives() const;

    bool DisableLinearDrives(bool &) const;

    bool DisableLinearDrives(Attrib::TAttrib<bool> &) const;

    bool Set_DisableLinearDrives(const bool &);

    const bool &DisablePhysicalRig() const;

    bool DisablePhysicalRig(bool &) const;

    bool DisablePhysicalRig(Attrib::TAttrib<bool> &) const;

    bool Set_DisablePhysicalRig(const bool &);

    const bool &DisableReplayGameCameras() const;

    bool DisableReplayGameCameras(bool &) const;

    bool DisableReplayGameCameras(Attrib::TAttrib<bool> &) const;

    bool Set_DisableReplayGameCameras(const bool &);

    const bool &DisableRigCollision() const;

    bool DisableRigCollision(bool &) const;

    bool DisableRigCollision(Attrib::TAttrib<bool> &) const;

    bool Set_DisableRigCollision(const bool &);

    // 0x82971CC8
    const float &DutchInterpolationSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DutchInterpolationSpeed;
    }

    bool DutchInterpolationSpeed(float &) const;

    bool DutchInterpolationSpeed(Attrib::TAttrib<float> &) const;

    bool Set_DutchInterpolationSpeed(const float &);

    // 0x82971CD8
    const float &HeadingChangeResponseSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->HeadingChangeResponseSpeed;
    }

    bool HeadingChangeResponseSpeed(float &) const;

    bool HeadingChangeResponseSpeed(Attrib::TAttrib<float> &) const;

    bool Set_HeadingChangeResponseSpeed(const float &);

    const float &HeadingDamping() const;

    bool HeadingDamping(float &) const;

    bool HeadingDamping(Attrib::TAttrib<float> &) const;

    bool Set_HeadingDamping(const float &);

    const float &HeadingSmoothing() const;

    bool HeadingSmoothing(float &) const;

    bool HeadingSmoothing(Attrib::TAttrib<float> &) const;

    bool Set_HeadingSmoothing(const float &);

    const float &HeadingSpring() const;

    bool HeadingSpring(float &) const;

    bool HeadingSpring(Attrib::TAttrib<float> &) const;

    bool Set_HeadingSpring(const float &);

    const bool &InvertPitch() const;

    bool InvertPitch(bool &) const;

    bool InvertPitch(Attrib::TAttrib<bool> &) const;

    bool Set_InvertPitch(const bool &);

    // 0x82971CE8
    const bool &LockCameraLookatToHorizonPoint() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LockCameraLookatToHorizonPoint;
    }

    bool LockCameraLookatToHorizonPoint(bool &) const;

    bool LockCameraLookatToHorizonPoint(Attrib::TAttrib<bool> &) const;

    bool Set_LockCameraLookatToHorizonPoint(const bool &);

    const bool &LockShot() const;

    bool LockShot(bool &) const;

    bool LockShot(Attrib::TAttrib<bool> &) const;

    bool Set_LockShot(const bool &);

    // 0x82971CF8
    const float &MirroringSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MirroringSpeed;
    }

    bool MirroringSpeed(float &) const;

    bool MirroringSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MirroringSpeed(const float &);

    const bool &MirrorStanceTest() const;

    bool MirrorStanceTest(bool &) const;

    bool MirrorStanceTest(Attrib::TAttrib<bool> &) const;

    bool Set_MirrorStanceTest(const bool &);

    const Attrib::Types::Vector4 &MountAngularDrive() const;

    bool MountAngularDrive(Attrib::Types::Vector4 &) const;

    bool MountAngularDrive(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_MountAngularDrive(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &MountLinearDrive() const;

    bool MountLinearDrive(Attrib::Types::Vector4 &) const;

    bool MountLinearDrive(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_MountLinearDrive(const Attrib::Types::Vector4 &);

    const float &MountMass() const;

    bool MountMass(float &) const;

    bool MountMass(Attrib::TAttrib<float> &) const;

    bool Set_MountMass(const float &);

    const float &MountRadius() const;

    bool MountRadius(float &) const;

    bool MountRadius(Attrib::TAttrib<float> &) const;

    bool Set_MountRadius(const float &);

    // 0x82961B60
    const float &NearClipMax() const
    {
        const TypeOf_NearClipMax *value = static_cast<const TypeOf_NearClipMax *>(GetAttributePointer(0x786ED757520FD296ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_NearClipMax *>(Attrib::DefaultDataArea(sizeof(TypeOf_NearClipMax)));
    }

    bool NearClipMax(float &) const;

    bool NearClipMax(Attrib::TAttrib<float> &) const;

    bool Set_NearClipMax(const float &);

    // 0x82961BC0
    const float &NearClipMin() const
    {
        const TypeOf_NearClipMin *value = static_cast<const TypeOf_NearClipMin *>(GetAttributePointer(0x5E5278B6E7C500A2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_NearClipMin *>(Attrib::DefaultDataArea(sizeof(TypeOf_NearClipMin)));
    }

    bool NearClipMin(float &) const;

    bool NearClipMin(Attrib::TAttrib<float> &) const;

    bool Set_NearClipMin(const float &);

    // 0x82961C20
    const float &NearClipTransitionTime() const
    {
        const TypeOf_NearClipTransitionTime *value = static_cast<const TypeOf_NearClipTransitionTime *>(GetAttributePointer(0x80CC1CBADE8EF0FBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_NearClipTransitionTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_NearClipTransitionTime)));
    }

    bool NearClipTransitionTime(float &) const;

    bool NearClipTransitionTime(Attrib::TAttrib<float> &) const;

    bool Set_NearClipTransitionTime(const float &);

    // 0x82971D08
    const char *const &NewShotName() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->NewShotName;
    }

    bool NewShotName(const char *&) const;

    bool NewShotName(Attrib::TAttrib<char const *> &) const;

    bool Set_NewShotName(const char *const &);

    // 0x82971D18
    const float &PanMinSmoothing() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PanMinSmoothing;
    }

    bool PanMinSmoothing(float &) const;

    bool PanMinSmoothing(Attrib::TAttrib<float> &) const;

    bool Set_PanMinSmoothing(const float &);

    // 0x82971D28
    const float &PanPenumbra() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PanPenumbra;
    }

    bool PanPenumbra(float &) const;

    bool PanPenumbra(Attrib::TAttrib<float> &) const;

    bool Set_PanPenumbra(const float &);

    const float &PanReactionTime() const;

    bool PanReactionTime(float &) const;

    bool PanReactionTime(Attrib::TAttrib<float> &) const;

    bool Set_PanReactionTime(const float &);

    // 0x82971D38
    const Sk8::PointGraphData8 &PanSmoothingCurve() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PanSmoothingCurve;
    }

    bool PanSmoothingCurve(Sk8::PointGraphData8 &) const;

    bool PanSmoothingCurve(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_PanSmoothingCurve(const Sk8::PointGraphData8 &);

    // 0x82971D48
    const float &PanUmbra() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PanUmbra;
    }

    bool PanUmbra(float &) const;

    bool PanUmbra(Attrib::TAttrib<float> &) const;

    bool Set_PanUmbra(const float &);

    // 0x82961D88
    const float &PumpingMinAcceleration() const
    {
        const TypeOf_PumpingMinAcceleration *value = static_cast<const TypeOf_PumpingMinAcceleration *>(GetAttributePointer(0x3682AFD42FE0135Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_PumpingMinAcceleration *>(Attrib::DefaultDataArea(sizeof(TypeOf_PumpingMinAcceleration)));
    }

    bool PumpingMinAcceleration(float &) const;

    bool PumpingMinAcceleration(Attrib::TAttrib<float> &) const;

    bool Set_PumpingMinAcceleration(const float &);

    const float &PumpTime() const;

    bool PumpTime(float &) const;

    bool PumpTime(Attrib::TAttrib<float> &) const;

    bool Set_PumpTime(const float &);

    const Sk8::PointGraphData8 &PushCurve() const;

    bool PushCurve(Sk8::PointGraphData8 &) const;

    bool PushCurve(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_PushCurve(const Sk8::PointGraphData8 &);

    const float &PushMaxSmoothing() const;

    bool PushMaxSmoothing(float &) const;

    bool PushMaxSmoothing(Attrib::TAttrib<float> &) const;

    bool Set_PushMaxSmoothing(const float &);

    const float &PushMinSmoothing() const;

    bool PushMinSmoothing(float &) const;

    bool PushMinSmoothing(Attrib::TAttrib<float> &) const;

    bool Set_PushMinSmoothing(const float &);

    const float &PushTime() const;

    bool PushTime(float &) const;

    bool PushTime(Attrib::TAttrib<float> &) const;

    bool Set_PushTime(const float &);

    const float &RigAngularDrag() const;

    bool RigAngularDrag(float &) const;

    bool RigAngularDrag(Attrib::TAttrib<float> &) const;

    bool Set_RigAngularDrag(const float &);

    const float &RigCollision() const;

    bool RigCollision(float &) const;

    bool RigCollision(Attrib::TAttrib<float> &) const;

    bool Set_RigCollision(const float &);

    const float &RigDynamicFriction() const;

    bool RigDynamicFriction(float &) const;

    bool RigDynamicFriction(Attrib::TAttrib<float> &) const;

    bool Set_RigDynamicFriction(const float &);

    const float &RigLinearDrag() const;

    bool RigLinearDrag(float &) const;

    bool RigLinearDrag(Attrib::TAttrib<float> &) const;

    bool Set_RigLinearDrag(const float &);

    const float &RigRestitution() const;

    bool RigRestitution(float &) const;

    bool RigRestitution(Attrib::TAttrib<float> &) const;

    bool Set_RigRestitution(const float &);

    const float &RigStaticFriction() const;

    bool RigStaticFriction(float &) const;

    bool RigStaticFriction(Attrib::TAttrib<float> &) const;

    bool Set_RigStaticFriction(const float &);

    const Attrib::Types::Matrix &SCurve() const;

    bool SCurve(Attrib::Types::Matrix &) const;

    bool SCurve(Attrib::TAttrib<Attrib::Types::Matrix> &) const;

    bool Set_SCurve(const Attrib::Types::Matrix &);

    const bool &ShowAvoidanceDebug() const;

    bool ShowAvoidanceDebug(bool &) const;

    bool ShowAvoidanceDebug(Attrib::TAttrib<bool> &) const;

    bool Set_ShowAvoidanceDebug(const bool &);

    const bool &ShowAvoidanceMeter() const;

    bool ShowAvoidanceMeter(bool &) const;

    bool ShowAvoidanceMeter(Attrib::TAttrib<bool> &) const;

    bool Set_ShowAvoidanceMeter(const bool &);

    const bool &ShowBlendDebug() const;

    bool ShowBlendDebug(bool &) const;

    bool ShowBlendDebug(Attrib::TAttrib<bool> &) const;

    bool Set_ShowBlendDebug(const bool &);

    const bool &ShowCompassDebug() const;

    bool ShowCompassDebug(bool &) const;

    bool ShowCompassDebug(Attrib::TAttrib<bool> &) const;

    bool Set_ShowCompassDebug(const bool &);

    const bool &ShowConditionValues() const;

    bool ShowConditionValues(bool &) const;

    bool ShowConditionValues(Attrib::TAttrib<bool> &) const;

    bool Set_ShowConditionValues(const bool &);

    const bool &ShowDebugInfo() const;

    bool ShowDebugInfo(bool &) const;

    bool ShowDebugInfo(Attrib::TAttrib<bool> &) const;

    bool Set_ShowDebugInfo(const bool &);

    const bool &ShowFourThreeLimits() const;

    bool ShowFourThreeLimits(bool &) const;

    bool ShowFourThreeLimits(Attrib::TAttrib<bool> &) const;

    bool Set_ShowFourThreeLimits(const bool &);

    const bool &ShowFrontsideAngle() const;

    bool ShowFrontsideAngle(bool &) const;

    bool ShowFrontsideAngle(Attrib::TAttrib<bool> &) const;

    bool Set_ShowFrontsideAngle(const bool &);

    const bool &ShowHorizonLine() const;

    bool ShowHorizonLine(bool &) const;

    bool ShowHorizonLine(Attrib::TAttrib<bool> &) const;

    bool Set_ShowHorizonLine(const bool &);

    const bool &ShowParameterValues() const;

    bool ShowParameterValues(bool &) const;

    bool ShowParameterValues(Attrib::TAttrib<bool> &) const;

    bool Set_ShowParameterValues(const bool &);

    const bool &ShowPathActual() const;

    bool ShowPathActual(bool &) const;

    bool ShowPathActual(Attrib::TAttrib<bool> &) const;

    bool Set_ShowPathActual(const bool &);

    const bool &ShowPathAuthored() const;

    bool ShowPathAuthored(bool &) const;

    bool ShowPathAuthored(Attrib::TAttrib<bool> &) const;

    bool Set_ShowPathAuthored(const bool &);

    // 0x82971D58
    const bool &ShowPrecisionParameters() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ShowPrecisionParameters;
    }

    bool ShowPrecisionParameters(bool &) const;

    bool ShowPrecisionParameters(Attrib::TAttrib<bool> &) const;

    bool Set_ShowPrecisionParameters(const bool &);

    const bool &ShowReferencePoint() const;

    bool ShowReferencePoint(bool &) const;

    bool ShowReferencePoint(Attrib::TAttrib<bool> &) const;

    bool Set_ShowReferencePoint(const bool &);

    const bool &ShowShotHeading() const;

    bool ShowShotHeading(bool &) const;

    bool ShowShotHeading(Attrib::TAttrib<bool> &) const;

    bool Set_ShowShotHeading(const bool &);

    const bool &ShowSkaterTrajectory() const;

    bool ShowSkaterTrajectory(bool &) const;

    bool ShowSkaterTrajectory(Attrib::TAttrib<bool> &) const;

    bool Set_ShowSkaterTrajectory(const bool &);

    const bool &ShowThirds() const;

    bool ShowThirds(bool &) const;

    bool ShowThirds(Attrib::TAttrib<bool> &) const;

    bool Set_ShowThirds(const bool &);

    const bool &ShowTrajectoryInfo() const;

    bool ShowTrajectoryInfo(bool &) const;

    bool ShowTrajectoryInfo(Attrib::TAttrib<bool> &) const;

    bool Set_ShowTrajectoryInfo(const bool &);

    const float &StaticTransitionDuration() const;

    bool StaticTransitionDuration(float &) const;

    bool StaticTransitionDuration(Attrib::TAttrib<float> &) const;

    bool Set_StaticTransitionDuration(const float &);

    const Attrib::Types::Vector4 &SubjectDummyAngularDrive() const;

    bool SubjectDummyAngularDrive(Attrib::Types::Vector4 &) const;

    bool SubjectDummyAngularDrive(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_SubjectDummyAngularDrive(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &SubjectDummyLinearDrive() const;

    bool SubjectDummyLinearDrive(Attrib::Types::Vector4 &) const;

    bool SubjectDummyLinearDrive(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_SubjectDummyLinearDrive(const Attrib::Types::Vector4 &);

    const float &SubjectDummyMass() const;

    bool SubjectDummyMass(float &) const;

    bool SubjectDummyMass(Attrib::TAttrib<float> &) const;

    bool Set_SubjectDummyMass(const float &);

    // 0x82971D68
    const float &SubjectTrackerAccelerationForMaxSmoothing() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SubjectTrackerAccelerationForMaxSmoothing;
    }

    bool SubjectTrackerAccelerationForMaxSmoothing(float &) const;

    bool SubjectTrackerAccelerationForMaxSmoothing(Attrib::TAttrib<float> &) const;

    bool Set_SubjectTrackerAccelerationForMaxSmoothing(const float &);

    const float &SubjectTrackerDamping() const;

    bool SubjectTrackerDamping(float &) const;

    bool SubjectTrackerDamping(Attrib::TAttrib<float> &) const;

    bool Set_SubjectTrackerDamping(const float &);

    // 0x82971D78
    const float &SubjectTrackerMaxAcceleration() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SubjectTrackerMaxAcceleration;
    }

    bool SubjectTrackerMaxAcceleration(float &) const;

    bool SubjectTrackerMaxAcceleration(Attrib::TAttrib<float> &) const;

    bool Set_SubjectTrackerMaxAcceleration(const float &);

    // 0x82971D88
    const float &SubjectTrackerMaxSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SubjectTrackerMaxSpeed;
    }

    bool SubjectTrackerMaxSpeed(float &) const;

    bool SubjectTrackerMaxSpeed(Attrib::TAttrib<float> &) const;

    bool Set_SubjectTrackerMaxSpeed(const float &);

    const float &SubjectTrackerReactionTime() const;

    bool SubjectTrackerReactionTime(float &) const;

    bool SubjectTrackerReactionTime(Attrib::TAttrib<float> &) const;

    bool Set_SubjectTrackerReactionTime(const float &);

    // 0x82971D98
    const float &SubjectTrackerSmoothingDuration() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SubjectTrackerSmoothingDuration;
    }

    bool SubjectTrackerSmoothingDuration(float &) const;

    bool SubjectTrackerSmoothingDuration(Attrib::TAttrib<float> &) const;

    bool Set_SubjectTrackerSmoothingDuration(const float &);

    const float &SubjectTrackerSmoothingMax() const;

    bool SubjectTrackerSmoothingMax(float &) const;

    bool SubjectTrackerSmoothingMax(Attrib::TAttrib<float> &) const;

    bool Set_SubjectTrackerSmoothingMax(const float &);

    const float &SubjectTrackerSmoothingMin() const;

    bool SubjectTrackerSmoothingMin(float &) const;

    bool SubjectTrackerSmoothingMin(Attrib::TAttrib<float> &) const;

    bool Set_SubjectTrackerSmoothingMin(const float &);

    const Attrib::Types::Matrix &SubjectTrackerSmoothingTimeCurve() const;

    bool SubjectTrackerSmoothingTimeCurve(Attrib::Types::Matrix &) const;

    bool SubjectTrackerSmoothingTimeCurve(Attrib::TAttrib<Attrib::Types::Matrix> &) const;

    bool Set_SubjectTrackerSmoothingTimeCurve(const Attrib::Types::Matrix &);

    const float &SubjectTrackerSpring() const;

    bool SubjectTrackerSpring(float &) const;

    bool SubjectTrackerSpring(Attrib::TAttrib<float> &) const;

    bool Set_SubjectTrackerSpring(const float &);

    const float &TiltReactionTime() const;

    bool TiltReactionTime(float &) const;

    bool TiltReactionTime(Attrib::TAttrib<float> &) const;

    bool Set_TiltReactionTime(const float &);

    // 0x82971DA8
    const float &TurningCentredDeadzone() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TurningCentredDeadzone;
    }

    bool TurningCentredDeadzone(float &) const;

    bool TurningCentredDeadzone(Attrib::TAttrib<float> &) const;

    bool Set_TurningCentredDeadzone(const float &);

    // 0x82971DB8
    const float &YOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->YOffset;
    }

    bool YOffset(float &) const;

    bool YOffset(Attrib::TAttrib<float> &) const;

    bool Set_YOffset(const float &);

private:
    static unsigned int GetLayoutSize();

    static const camera &ConvertFromInstance(const Attrib::Instance &);

    static camera &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_CAMERA_H
