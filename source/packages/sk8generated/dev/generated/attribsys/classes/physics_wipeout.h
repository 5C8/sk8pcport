// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_wipeout: generated accessors for the "physics_wipeout" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_WIPEOUT_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_WIPEOUT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/physics_feet.h"
namespace Attrib {
namespace Gen {

/// Tuning of wipeouts (bails): when air, ground and grind situations make the skater wipe out
/// (speeds into the ground, stairs and collisions, landing angles and speeds, squash, skeleton
/// contact and displacement limits, balance), the ragdoll's drag, inverse mass and inertia,
/// friction and restitution, push forces, the times to remove drives and the hook, and teleport
/// times; read by Sk8::Physics::PhysState_WipeoutGround and Sk8::GlobalAttributeCollection.
class physics_wipeout : private Attrib::Instance
{
    typedef float TypeOf_AngularDrag;
    typedef float TypeOf_CollisionSpeed_MaxSpeed;
    typedef float TypeOf_DeckAccAIScalar;
    typedef float TypeOf_DeckAccBodyFlipScalar;
    typedef float TypeOf_DeckAccPlayerScalar;
    typedef bool TypeOf_DoAngularDrag;
    typedef bool TypeOf_DoInverseInertia;
    typedef bool TypeOf_DoInverseMass;
    typedef float TypeOf_EndLinearDrag;
    typedef int TypeOf_FramesAtStartOfAirToIgnoreDangerZone;
    typedef float TypeOf_LivingWorldPushForce;
    typedef float TypeOf_MaxAngleForGoodLandingAtMaxSpeed;
    typedef float TypeOf_MaxBoardAngleOnLanding;
    typedef float TypeOf_MaxChangeInSpeed;
    typedef Sk8::PointGraphData8 TypeOf_MaxLandingAngleForWipeoutGraph;
    typedef float TypeOf_MaxSpeedForLandingWipeout;
    typedef float TypeOf_MinSpeedBeforeCaringAboutLandingWipeout;
    typedef float TypeOf_PushForce;
    typedef float TypeOf_RagdollInvMassFactor;
    typedef float TypeOf_SkateboardFriction;
    typedef float TypeOf_SkateboardRestitution;
    typedef float TypeOf_SkaterSkaterThresholdScalar;
    typedef float TypeOf_TeleportMaxTime;
    typedef float TypeOf_TeleportMinTime;
    typedef float TypeOf_TimeToRemoveDrives;
    typedef float TypeOf_TimeToRemoveHook;
    typedef float TypeOf_Wipeout_AirBodyFlipScalar;
    typedef float TypeOf_Wipeout_AirFallingMaxAngle;
    typedef float TypeOf_Wipeout_AirFallingMinUpY;
    typedef float TypeOf_Wipeout_AirMaxSpeedIntoCollisionNearGrind;
    typedef float TypeOf_Wipeout_AirMaxSpeedIntoGround;
    typedef float TypeOf_Wipeout_AirMaxSpeedIntoStairs;
    typedef float TypeOf_Wipeout_AirMaxSquash;
    typedef float TypeOf_Wipeout_AirSkeletonMaxContact;
    typedef float TypeOf_Wipeout_AirSkeletonMaxContactArms;
    typedef float TypeOf_Wipeout_AirSkeletonMaxDisp;
    typedef float TypeOf_Wipeout_AirXZAcceleration;
    typedef float TypeOf_Wipeout_AirXZTrick;
    typedef float TypeOf_Wipeout_AirYAcceleration;
    typedef float TypeOf_Wipeout_AirYTrick;
    typedef float TypeOf_Wipeout_GrindMaxAngularDeckError;
    typedef float TypeOf_Wipeout_GrindSkeletonMaxDisp;
    typedef float TypeOf_Wipeout_GroundBalanceBase;
    typedef float TypeOf_Wipeout_GroundBalanceMinSpeed;
    typedef float TypeOf_Wipeout_GroundBalanceTotal;
    typedef float TypeOf_Wipeout_GroundLeanContactYThresh;
    typedef float TypeOf_Wipeout_GroundMaxAngularDeckError;
    typedef float TypeOf_Wipeout_GroundMaxSquash;
    typedef float TypeOf_Wipeout_GroundMaxSquashCoffin;
    typedef float TypeOf_Wipeout_GroundOpposingContact;
    typedef float TypeOf_Wipeout_GroundSkeletonMaxContact;
    typedef float TypeOf_Wipeout_GroundSkeletonMaxContactArms;
    typedef float TypeOf_Wipeout_GroundSkeletonMaxDisp;
    typedef float TypeOf_Wipeout_GroundVehicleContact;
    typedef float TypeOf_Wipeout_GroundXZAcceleration;
    typedef float TypeOf_Wipeout_GroundYAcceleration;
    typedef float TypeOf_WipeoutOverMinTime;
    typedef float TypeOf_WipeoutOverSpeed;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointGraphData8 MaxLandingAngleForWipeoutGraph;
        float Wipeout_GroundMaxAngularDeckError;
        float Wipeout_AirSkeletonMaxContact;
        float Wipeout_GroundVehicleContact;
        float Wipeout_GroundLeanContactYThresh;
        float CollisionSpeed_MaxSpeed;
        float Wipeout_AirMaxSpeedIntoGround;
        float Wipeout_AirMaxSquash;
        float PushForce;
        float Wipeout_AirMaxSpeedIntoStairs;
        float TimeToRemoveHook;
        float Wipeout_GroundMaxSquashCoffin;
        float DeckAccPlayerScalar;
        float RagdollInvMassFactor;
        float Wipeout_AirMaxSpeedIntoCollisionNearGrind;
        bool DoInverseInertia;
        float Wipeout_GroundXZAcceleration;
        float Wipeout_GroundSkeletonMaxDisp;
        float SkaterSkaterThresholdScalar;
        float Wipeout_GroundSkeletonMaxContactArms;
        float DeckAccBodyFlipScalar;
        int FramesAtStartOfAirToIgnoreDangerZone;
        float TeleportMaxTime;
        float LivingWorldPushForce;
        float MaxAngleForGoodLandingAtMaxSpeed;
        float Wipeout_AirYAcceleration;
        float Wipeout_AirXZTrick;
        bool DoAngularDrag;
        float TeleportMinTime;
        float Wipeout_AirFallingMaxAngle;
        float TimeToRemoveDrives;
        bool DoInverseMass;
        float Wipeout_GroundOpposingContact;
        float SkateboardRestitution;
        float Wipeout_GroundYAcceleration;
        float EndLinearDrag;
        float Wipeout_AirYTrick;
        float MaxSpeedForLandingWipeout;
        float Wipeout_GroundMaxSquash;
        float Wipeout_GrindMaxAngularDeckError;
        float Wipeout_AirXZAcceleration;
        float Wipeout_GroundSkeletonMaxContact;
        float Wipeout_GroundBalanceBase;
        float MaxBoardAngleOnLanding;
        float Wipeout_GroundBalanceTotal;
        float SkateboardFriction;
        float DeckAccAIScalar;
        float Wipeout_AirSkeletonMaxContactArms;
        float Wipeout_AirBodyFlipScalar;
        float Wipeout_GroundBalanceMinSpeed;
        float MinSpeedBeforeCaringAboutLandingWipeout;
        float AngularDrag;
        float MaxChangeInSpeed;
        float Wipeout_AirSkeletonMaxDisp;
        float Wipeout_GrindSkeletonMaxDisp;
        float WipeoutOverMinTime;
        float WipeoutOverSpeed;
        float Wipeout_AirFallingMinUpY;
    };

    // 0x82DBDD50
    static unsigned __int64 ClassKey()
    {
        return 0xEB844CFDBF928EFDull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AD370
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_wipeout");
    }

    static void operator delete(void *, void *);

    // 0x830AD3E8
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_wipeout");
    }

    // 0x82DBEE40
    physics_wipeout(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_wipeout(const Attrib::RefSpec &, unsigned int);

    physics_wipeout(const Attrib::Instance &);

    physics_wipeout(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82DBDD48
    ~physics_wipeout()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const physics_wipeout &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_wipeout &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_wipeout &) const;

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

    // 0x82D8DE98
    const float &AngularDrag() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AngularDrag;
    }

    bool AngularDrag(float &) const;

    bool AngularDrag(Attrib::TAttrib<float> &) const;

    bool Set_AngularDrag(const float &);

    const float &CollisionSpeed_MaxSpeed() const;

    bool CollisionSpeed_MaxSpeed(float &) const;

    bool CollisionSpeed_MaxSpeed(Attrib::TAttrib<float> &) const;

    bool Set_CollisionSpeed_MaxSpeed(const float &);

    // 0x82DD0DE8
    const float &DeckAccAIScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckAccAIScalar;
    }

    bool DeckAccAIScalar(float &) const;

    bool DeckAccAIScalar(Attrib::TAttrib<float> &) const;

    bool Set_DeckAccAIScalar(const float &);

    // 0x82DD0DF8
    const float &DeckAccBodyFlipScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckAccBodyFlipScalar;
    }

    bool DeckAccBodyFlipScalar(float &) const;

    bool DeckAccBodyFlipScalar(Attrib::TAttrib<float> &) const;

    bool Set_DeckAccBodyFlipScalar(const float &);

    // 0x82DD0E08
    const float &DeckAccPlayerScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckAccPlayerScalar;
    }

    bool DeckAccPlayerScalar(float &) const;

    bool DeckAccPlayerScalar(Attrib::TAttrib<float> &) const;

    bool Set_DeckAccPlayerScalar(const float &);

    // 0x82D8DEA8
    const bool &DoAngularDrag() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DoAngularDrag;
    }

    bool DoAngularDrag(bool &) const;

    bool DoAngularDrag(Attrib::TAttrib<bool> &) const;

    bool Set_DoAngularDrag(const bool &);

    // 0x82D8DEB8
    const bool &DoInverseInertia() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DoInverseInertia;
    }

    bool DoInverseInertia(bool &) const;

    bool DoInverseInertia(Attrib::TAttrib<bool> &) const;

    bool Set_DoInverseInertia(const bool &);

    // 0x82D8DEC8
    const bool &DoInverseMass() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DoInverseMass;
    }

    bool DoInverseMass(bool &) const;

    bool DoInverseMass(Attrib::TAttrib<bool> &) const;

    bool Set_DoInverseMass(const bool &);

    // 0x82DBEEE0
    const float &EndLinearDrag() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->EndLinearDrag;
    }

    bool EndLinearDrag(float &) const;

    bool EndLinearDrag(Attrib::TAttrib<float> &) const;

    bool Set_EndLinearDrag(const float &);

    // 0x82DD0E18
    const int &FramesAtStartOfAirToIgnoreDangerZone() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FramesAtStartOfAirToIgnoreDangerZone;
    }

    bool FramesAtStartOfAirToIgnoreDangerZone(int &) const;

    bool FramesAtStartOfAirToIgnoreDangerZone(Attrib::TAttrib<int> &) const;

    bool Set_FramesAtStartOfAirToIgnoreDangerZone(const int &);

    // 0x82DBEEF0
    const float &LivingWorldPushForce() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LivingWorldPushForce;
    }

    bool LivingWorldPushForce(float &) const;

    bool LivingWorldPushForce(Attrib::TAttrib<float> &) const;

    bool Set_LivingWorldPushForce(const float &);

    // 0x82DD0E28
    const float &MaxAngleForGoodLandingAtMaxSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxAngleForGoodLandingAtMaxSpeed;
    }

    bool MaxAngleForGoodLandingAtMaxSpeed(float &) const;

    bool MaxAngleForGoodLandingAtMaxSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MaxAngleForGoodLandingAtMaxSpeed(const float &);

    const float &MaxBoardAngleOnLanding() const;

    bool MaxBoardAngleOnLanding(float &) const;

    bool MaxBoardAngleOnLanding(Attrib::TAttrib<float> &) const;

    bool Set_MaxBoardAngleOnLanding(const float &);

    const float &MaxChangeInSpeed() const;

    bool MaxChangeInSpeed(float &) const;

    bool MaxChangeInSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MaxChangeInSpeed(const float &);

    // 0x82DD0E38
    const Sk8::PointGraphData8 &MaxLandingAngleForWipeoutGraph() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxLandingAngleForWipeoutGraph;
    }

    bool MaxLandingAngleForWipeoutGraph(Sk8::PointGraphData8 &) const;

    bool MaxLandingAngleForWipeoutGraph(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_MaxLandingAngleForWipeoutGraph(const Sk8::PointGraphData8 &);

    // 0x82DD0E48
    const float &MaxSpeedForLandingWipeout() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxSpeedForLandingWipeout;
    }

    bool MaxSpeedForLandingWipeout(float &) const;

    bool MaxSpeedForLandingWipeout(Attrib::TAttrib<float> &) const;

    bool Set_MaxSpeedForLandingWipeout(const float &);

    // 0x82DD0E58
    const float &MinSpeedBeforeCaringAboutLandingWipeout() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinSpeedBeforeCaringAboutLandingWipeout;
    }

    bool MinSpeedBeforeCaringAboutLandingWipeout(float &) const;

    bool MinSpeedBeforeCaringAboutLandingWipeout(Attrib::TAttrib<float> &) const;

    bool Set_MinSpeedBeforeCaringAboutLandingWipeout(const float &);

    const float &PushForce() const;

    bool PushForce(float &) const;

    bool PushForce(Attrib::TAttrib<float> &) const;

    bool Set_PushForce(const float &);

    // 0x82D8DED8
    const float &RagdollInvMassFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->RagdollInvMassFactor;
    }

    bool RagdollInvMassFactor(float &) const;

    bool RagdollInvMassFactor(Attrib::TAttrib<float> &) const;

    bool Set_RagdollInvMassFactor(const float &);

    // 0x82D71350
    const float &SkateboardFriction() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SkateboardFriction;
    }

    bool SkateboardFriction(float &) const;

    bool SkateboardFriction(Attrib::TAttrib<float> &) const;

    bool Set_SkateboardFriction(const float &);

    // 0x82D71360
    const float &SkateboardRestitution() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SkateboardRestitution;
    }

    bool SkateboardRestitution(float &) const;

    bool SkateboardRestitution(Attrib::TAttrib<float> &) const;

    bool Set_SkateboardRestitution(const float &);

    // 0x82DD0E68
    const float &SkaterSkaterThresholdScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SkaterSkaterThresholdScalar;
    }

    bool SkaterSkaterThresholdScalar(float &) const;

    bool SkaterSkaterThresholdScalar(Attrib::TAttrib<float> &) const;

    bool Set_SkaterSkaterThresholdScalar(const float &);

    // 0x82DBEF00
    const float &TeleportMaxTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TeleportMaxTime;
    }

    bool TeleportMaxTime(float &) const;

    bool TeleportMaxTime(Attrib::TAttrib<float> &) const;

    bool Set_TeleportMaxTime(const float &);

    const float &TeleportMinTime() const;

    bool TeleportMinTime(float &) const;

    bool TeleportMinTime(Attrib::TAttrib<float> &) const;

    bool Set_TeleportMinTime(const float &);

    // 0x82DBEF10
    const float &TimeToRemoveDrives() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TimeToRemoveDrives;
    }

    bool TimeToRemoveDrives(float &) const;

    bool TimeToRemoveDrives(Attrib::TAttrib<float> &) const;

    bool Set_TimeToRemoveDrives(const float &);

    // 0x82DBEF20
    const float &TimeToRemoveHook() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TimeToRemoveHook;
    }

    bool TimeToRemoveHook(float &) const;

    bool TimeToRemoveHook(Attrib::TAttrib<float> &) const;

    bool Set_TimeToRemoveHook(const float &);

    // 0x82DD0E78
    const float &Wipeout_AirBodyFlipScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_AirBodyFlipScalar;
    }

    bool Wipeout_AirBodyFlipScalar(float &) const;

    bool Wipeout_AirBodyFlipScalar(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_AirBodyFlipScalar(const float &);

    // 0x82DBEF30
    const float &Wipeout_AirFallingMaxAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_AirFallingMaxAngle;
    }

    bool Wipeout_AirFallingMaxAngle(float &) const;

    bool Wipeout_AirFallingMaxAngle(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_AirFallingMaxAngle(const float &);

    // 0x82DBEF40
    const float &Wipeout_AirFallingMinUpY() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_AirFallingMinUpY;
    }

    bool Wipeout_AirFallingMinUpY(float &) const;

    bool Wipeout_AirFallingMinUpY(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_AirFallingMinUpY(const float &);

    // 0x82DD0E88
    const float &Wipeout_AirMaxSpeedIntoCollisionNearGrind() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_AirMaxSpeedIntoCollisionNearGrind;
    }

    bool Wipeout_AirMaxSpeedIntoCollisionNearGrind(float &) const;

    bool Wipeout_AirMaxSpeedIntoCollisionNearGrind(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_AirMaxSpeedIntoCollisionNearGrind(const float &);

    // 0x82DD0E98
    const float &Wipeout_AirMaxSpeedIntoGround() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_AirMaxSpeedIntoGround;
    }

    bool Wipeout_AirMaxSpeedIntoGround(float &) const;

    bool Wipeout_AirMaxSpeedIntoGround(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_AirMaxSpeedIntoGround(const float &);

    // 0x82DD0EA8
    const float &Wipeout_AirMaxSpeedIntoStairs() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_AirMaxSpeedIntoStairs;
    }

    bool Wipeout_AirMaxSpeedIntoStairs(float &) const;

    bool Wipeout_AirMaxSpeedIntoStairs(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_AirMaxSpeedIntoStairs(const float &);

    // 0x82DD0EB8
    const float &Wipeout_AirMaxSquash() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_AirMaxSquash;
    }

    bool Wipeout_AirMaxSquash(float &) const;

    bool Wipeout_AirMaxSquash(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_AirMaxSquash(const float &);

    // 0x82DD0EC8
    const float &Wipeout_AirSkeletonMaxContact() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_AirSkeletonMaxContact;
    }

    bool Wipeout_AirSkeletonMaxContact(float &) const;

    bool Wipeout_AirSkeletonMaxContact(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_AirSkeletonMaxContact(const float &);

    // 0x82DD0ED8
    const float &Wipeout_AirSkeletonMaxContactArms() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_AirSkeletonMaxContactArms;
    }

    bool Wipeout_AirSkeletonMaxContactArms(float &) const;

    bool Wipeout_AirSkeletonMaxContactArms(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_AirSkeletonMaxContactArms(const float &);

    // 0x82DD0EE8
    const float &Wipeout_AirSkeletonMaxDisp() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_AirSkeletonMaxDisp;
    }

    bool Wipeout_AirSkeletonMaxDisp(float &) const;

    bool Wipeout_AirSkeletonMaxDisp(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_AirSkeletonMaxDisp(const float &);

    // 0x82DD0EF8
    const float &Wipeout_AirXZAcceleration() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_AirXZAcceleration;
    }

    bool Wipeout_AirXZAcceleration(float &) const;

    bool Wipeout_AirXZAcceleration(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_AirXZAcceleration(const float &);

    // 0x82DD0F08
    const float &Wipeout_AirXZTrick() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_AirXZTrick;
    }

    bool Wipeout_AirXZTrick(float &) const;

    bool Wipeout_AirXZTrick(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_AirXZTrick(const float &);

    // 0x82DD0F18
    const float &Wipeout_AirYAcceleration() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_AirYAcceleration;
    }

    bool Wipeout_AirYAcceleration(float &) const;

    bool Wipeout_AirYAcceleration(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_AirYAcceleration(const float &);

    // 0x82DD0F28
    const float &Wipeout_AirYTrick() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_AirYTrick;
    }

    bool Wipeout_AirYTrick(float &) const;

    bool Wipeout_AirYTrick(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_AirYTrick(const float &);

    // 0x82DD0F38
    const float &Wipeout_GrindMaxAngularDeckError() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GrindMaxAngularDeckError;
    }

    bool Wipeout_GrindMaxAngularDeckError(float &) const;

    bool Wipeout_GrindMaxAngularDeckError(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GrindMaxAngularDeckError(const float &);

    // 0x82DD0F48
    const float &Wipeout_GrindSkeletonMaxDisp() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GrindSkeletonMaxDisp;
    }

    bool Wipeout_GrindSkeletonMaxDisp(float &) const;

    bool Wipeout_GrindSkeletonMaxDisp(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GrindSkeletonMaxDisp(const float &);

    // 0x82DD0F58
    const float &Wipeout_GroundBalanceBase() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GroundBalanceBase;
    }

    bool Wipeout_GroundBalanceBase(float &) const;

    bool Wipeout_GroundBalanceBase(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GroundBalanceBase(const float &);

    // 0x82DD0F68
    const float &Wipeout_GroundBalanceMinSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GroundBalanceMinSpeed;
    }

    bool Wipeout_GroundBalanceMinSpeed(float &) const;

    bool Wipeout_GroundBalanceMinSpeed(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GroundBalanceMinSpeed(const float &);

    // 0x82DD0F78
    const float &Wipeout_GroundBalanceTotal() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GroundBalanceTotal;
    }

    bool Wipeout_GroundBalanceTotal(float &) const;

    bool Wipeout_GroundBalanceTotal(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GroundBalanceTotal(const float &);

    // 0x82DD0F88
    const float &Wipeout_GroundLeanContactYThresh() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GroundLeanContactYThresh;
    }

    bool Wipeout_GroundLeanContactYThresh(float &) const;

    bool Wipeout_GroundLeanContactYThresh(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GroundLeanContactYThresh(const float &);

    // 0x82DD0F98
    const float &Wipeout_GroundMaxAngularDeckError() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GroundMaxAngularDeckError;
    }

    bool Wipeout_GroundMaxAngularDeckError(float &) const;

    bool Wipeout_GroundMaxAngularDeckError(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GroundMaxAngularDeckError(const float &);

    // 0x82DD0FA8
    const float &Wipeout_GroundMaxSquash() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GroundMaxSquash;
    }

    bool Wipeout_GroundMaxSquash(float &) const;

    bool Wipeout_GroundMaxSquash(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GroundMaxSquash(const float &);

    // 0x82DD0FB8
    const float &Wipeout_GroundMaxSquashCoffin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GroundMaxSquashCoffin;
    }

    bool Wipeout_GroundMaxSquashCoffin(float &) const;

    bool Wipeout_GroundMaxSquashCoffin(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GroundMaxSquashCoffin(const float &);

    // 0x82DD0FC8
    const float &Wipeout_GroundOpposingContact() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GroundOpposingContact;
    }

    bool Wipeout_GroundOpposingContact(float &) const;

    bool Wipeout_GroundOpposingContact(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GroundOpposingContact(const float &);

    // 0x82DD0FD8
    const float &Wipeout_GroundSkeletonMaxContact() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GroundSkeletonMaxContact;
    }

    bool Wipeout_GroundSkeletonMaxContact(float &) const;

    bool Wipeout_GroundSkeletonMaxContact(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GroundSkeletonMaxContact(const float &);

    // 0x82DD0FE8
    const float &Wipeout_GroundSkeletonMaxContactArms() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GroundSkeletonMaxContactArms;
    }

    bool Wipeout_GroundSkeletonMaxContactArms(float &) const;

    bool Wipeout_GroundSkeletonMaxContactArms(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GroundSkeletonMaxContactArms(const float &);

    // 0x82DD0FF8
    const float &Wipeout_GroundSkeletonMaxDisp() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GroundSkeletonMaxDisp;
    }

    bool Wipeout_GroundSkeletonMaxDisp(float &) const;

    bool Wipeout_GroundSkeletonMaxDisp(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GroundSkeletonMaxDisp(const float &);

    // 0x82DD1008
    const float &Wipeout_GroundVehicleContact() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GroundVehicleContact;
    }

    bool Wipeout_GroundVehicleContact(float &) const;

    bool Wipeout_GroundVehicleContact(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GroundVehicleContact(const float &);

    // 0x82DD1018
    const float &Wipeout_GroundXZAcceleration() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GroundXZAcceleration;
    }

    bool Wipeout_GroundXZAcceleration(float &) const;

    bool Wipeout_GroundXZAcceleration(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GroundXZAcceleration(const float &);

    // 0x82DD1028
    const float &Wipeout_GroundYAcceleration() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Wipeout_GroundYAcceleration;
    }

    bool Wipeout_GroundYAcceleration(float &) const;

    bool Wipeout_GroundYAcceleration(Attrib::TAttrib<float> &) const;

    bool Set_Wipeout_GroundYAcceleration(const float &);

    // 0x82DBEF50
    const float &WipeoutOverMinTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WipeoutOverMinTime;
    }

    bool WipeoutOverMinTime(float &) const;

    bool WipeoutOverMinTime(Attrib::TAttrib<float> &) const;

    bool Set_WipeoutOverMinTime(const float &);

    // 0x82DBEF60
    const float &WipeoutOverSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WipeoutOverSpeed;
    }

    bool WipeoutOverSpeed(float &) const;

    bool WipeoutOverSpeed(Attrib::TAttrib<float> &) const;

    bool Set_WipeoutOverSpeed(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_wipeout &ConvertFromInstance(const Attrib::Instance &);

    static physics_wipeout &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_WIPEOUT_H
