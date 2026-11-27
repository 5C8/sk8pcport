// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::camera_shots: generated accessors for the "camera_shots" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: offboard, offboard_air, offboard_ground, offboard_low_air, high_offboard, high_offboard_ground, hippyjump, hippyhurdle, runout, drop_in, moving_object (+ their ancestors).
/// Class key 0xF27DD93E059EF6CB = Attrib::StringHash64("camera_shots"); layout 240 bytes, 49 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_CAMERA_SHOTS_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_CAMERA_SHOTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "attribsys/runtime/attribsys.h"
#include "rw/math/vpu/vector3.h"
#include "util/pointgraph.h"
#include "physics/physdata.h"
#include "generated/attribsys/classes/offboard_vault_types.h"   // mods/offboard/generated/attribsys/classes (include root mods/offboard)

namespace Attrib {
namespace Gen {

class camera_shots : private Attrib::Instance
{
    typedef float TypeOf_BlendPoint1;
    typedef float TypeOf_BlendPoint2;
    typedef float TypeOf_BlendPoint3;
    typedef Attrib::RefSpec TypeOf_BlendShot1;
    typedef Attrib::RefSpec TypeOf_BlendShot2;
    typedef Attrib::RefSpec TypeOf_BlendShot3;
    typedef Iris::BlendTypeID TypeOf_BlendType;
    typedef float TypeOf_BlendValue;
    typedef const char * TypeOf_CollectionName;
    typedef float TypeOf_FXBlurShot;
    typedef float TypeOf_FXBlurTransition;
    typedef float TypeOf_FXSubjectOpacity;
    typedef float TypeOf_FramingLensLength;
    typedef float TypeOf_FramingPitch;
    typedef float TypeOf_FramingRoll;
    typedef float TypeOf_FramingYaw;
    typedef bool TypeOf_Key_42659F1372174ADD;
    typedef float TypeOf_Key_D70C95EDC16A7DFC;
    typedef Iris::AnchorID TypeOf_OptionAnchor;
    typedef Iris::CollisionHint TypeOf_OptionCollisionType;
    typedef Iris::CompassNorthID TypeOf_OptionCompassNorth;
    typedef bool TypeOf_OptionFollowSubjectInAir;
    typedef bool TypeOf_OptionMirrorForStance;
    typedef bool TypeOf_OptionSnapToReferencePoint;
    typedef bool TypeOf_OptionUseDropPredictor;
    typedef bool TypeOf_OptionUseFreeCamStick;
    typedef bool TypeOf_OptionUsePreviousShot;
    typedef float TypeOf_PositionDistance;
    typedef float TypeOf_PositionElevation;
    typedef float TypeOf_PositionHeading;
    typedef float TypeOf_ReferenceBoardOffset;
    typedef float TypeOf_ReferenceWeightAnchor;
    typedef float TypeOf_ReferenceWeightBoard;
    typedef float TypeOf_ReferenceWeightCOM;
    typedef float TypeOf_ReferenceWeightDampedCOM;
    typedef float TypeOf_ReferenceWeightFeet;
    typedef float TypeOf_ReferenceWeightGrind;
    typedef float TypeOf_ReferenceWeightHead;
    typedef float TypeOf_ReferenceWeightHips;
    typedef float TypeOf_ReferenceWeightTrajectory;
    typedef Iris::ShotTypeID TypeOf_ShotType;
    typedef float TypeOf_SmoothingBlendValue;
    typedef float TypeOf_SmoothingDirection;
    typedef float TypeOf_SmoothingElevation;
    typedef float TypeOf_SmoothingPitch;
    typedef float TypeOf_SmoothingYaw;
    typedef float TypeOf_TransitionTime;
    typedef Iris::TransitionTimeType TypeOf_TransitionTimeUnits;
    typedef float TypeOf_WorldHeading;

public:
    /// The class's layout attributes at their offsets in each collection's layout data.
    struct _LayoutStruct
    {
        TypeOf_BlendShot3 BlendShot3;                    // +0x000
        TypeOf_BlendShot2 BlendShot2;                    // +0x018
        TypeOf_BlendShot1 BlendShot1;                    // +0x030
        TypeOf_CollectionName CollectionName;            // +0x048
        TypeOf_WorldHeading WorldHeading;                // +0x04C
        TypeOf_TransitionTimeUnits TransitionTimeUnits;  // +0x050
        TypeOf_TransitionTime TransitionTime;            // +0x054
        TypeOf_SmoothingYaw SmoothingYaw;                // +0x058
        TypeOf_SmoothingPitch SmoothingPitch;            // +0x05C
        TypeOf_SmoothingElevation SmoothingElevation;    // +0x060
        TypeOf_SmoothingDirection SmoothingDirection;    // +0x064
        TypeOf_SmoothingBlendValue SmoothingBlendValue;  // +0x068
        TypeOf_ShotType ShotType;                        // +0x06C
        TypeOf_ReferenceWeightTrajectory ReferenceWeightTrajectory; // +0x070
        TypeOf_Key_D70C95EDC16A7DFC Key_D70C95EDC16A7DFC; // +0x074
        TypeOf_ReferenceWeightHips ReferenceWeightHips;  // +0x078
        TypeOf_ReferenceWeightHead ReferenceWeightHead;  // +0x07C
        TypeOf_ReferenceWeightGrind ReferenceWeightGrind; // +0x080
        TypeOf_ReferenceWeightFeet ReferenceWeightFeet;  // +0x084
        TypeOf_ReferenceWeightDampedCOM ReferenceWeightDampedCOM; // +0x088
        TypeOf_ReferenceWeightCOM ReferenceWeightCOM;    // +0x08C
        TypeOf_ReferenceWeightBoard ReferenceWeightBoard; // +0x090
        TypeOf_ReferenceWeightAnchor ReferenceWeightAnchor; // +0x094
        TypeOf_ReferenceBoardOffset ReferenceBoardOffset; // +0x098
        TypeOf_PositionHeading PositionHeading;          // +0x09C
        TypeOf_PositionElevation PositionElevation;      // +0x0A0
        TypeOf_PositionDistance PositionDistance;        // +0x0A4
        TypeOf_OptionUsePreviousShot OptionUsePreviousShot; // +0x0A8
        TypeOf_OptionUseFreeCamStick OptionUseFreeCamStick; // +0x0A9
        TypeOf_OptionUseDropPredictor OptionUseDropPredictor; // +0x0AA
        TypeOf_OptionSnapToReferencePoint OptionSnapToReferencePoint; // +0x0AB
        TypeOf_OptionMirrorForStance OptionMirrorForStance; // +0x0AC
        TypeOf_OptionFollowSubjectInAir OptionFollowSubjectInAir; // +0x0AD
        unsigned char _pad0AE[0x2];
        TypeOf_OptionCompassNorth OptionCompassNorth;    // +0x0B0
        TypeOf_OptionCollisionType OptionCollisionType;  // +0x0B4
        TypeOf_OptionAnchor OptionAnchor;                // +0x0B8
        TypeOf_FXSubjectOpacity FXSubjectOpacity;        // +0x0BC
        TypeOf_FXBlurTransition FXBlurTransition;        // +0x0C0
        TypeOf_FXBlurShot FXBlurShot;                    // +0x0C4
        TypeOf_FramingYaw FramingYaw;                    // +0x0C8
        TypeOf_FramingRoll FramingRoll;                  // +0x0CC
        TypeOf_FramingPitch FramingPitch;                // +0x0D0
        TypeOf_FramingLensLength FramingLensLength;      // +0x0D4
        TypeOf_BlendValue BlendValue;                    // +0x0D8
        TypeOf_BlendType BlendType;                      // +0x0DC
        TypeOf_BlendPoint3 BlendPoint3;                  // +0x0E0
        TypeOf_BlendPoint2 BlendPoint2;                  // +0x0E4
        TypeOf_BlendPoint1 BlendPoint1;                  // +0x0E8
        unsigned char _pad0EC[0x4];
    };

    static unsigned __int64 ClassKey()
    {
        return 0xF27DD93E059EF6CBull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::camera_shots");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::camera_shots");
    }

    camera_shots(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    camera_shots(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    ~camera_shots()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0xDA5265542B0AC105, layout +0x0E8
    const TypeOf_BlendPoint1 &BlendPoint1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BlendPoint1;
    }

    // key 0x4947AB9C389DEDE3, layout +0x0E4
    const TypeOf_BlendPoint2 &BlendPoint2() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BlendPoint2;
    }

    // key 0x81DDFC8E6CA1B1CC, layout +0x0E0
    const TypeOf_BlendPoint3 &BlendPoint3() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BlendPoint3;
    }

    // key 0xB3165DA1AA8E0326, layout +0x030
    const TypeOf_BlendShot1 &BlendShot1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BlendShot1;
    }

    // key 0x2A313F5E856B9C7F, layout +0x018
    const TypeOf_BlendShot2 &BlendShot2() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BlendShot2;
    }

    // key 0xE6BA701C512E5362, layout +0x000
    const TypeOf_BlendShot3 &BlendShot3() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BlendShot3;
    }

    // key 0x51BA3A957E242FCA, layout +0x0DC
    const TypeOf_BlendType &BlendType() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BlendType;
    }

    // key 0x9CEBE137F5074FCF, layout +0x0D8
    const TypeOf_BlendValue &BlendValue() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BlendValue;
    }

    // key 0xEAE305CF43624A95, layout +0x048
    const TypeOf_CollectionName &CollectionName() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CollectionName;
    }

    // key 0x947FD7699F0DBEBA, layout +0x0C4
    const TypeOf_FXBlurShot &FXBlurShot() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FXBlurShot;
    }

    // key 0xA9F6DF4BAFC2543E, layout +0x0C0
    const TypeOf_FXBlurTransition &FXBlurTransition() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FXBlurTransition;
    }

    // key 0x75DDE16BE6A5A5F1, layout +0x0BC
    const TypeOf_FXSubjectOpacity &FXSubjectOpacity() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FXSubjectOpacity;
    }

    // key 0x4FF1E8B7010266A6, layout +0x0D4
    const TypeOf_FramingLensLength &FramingLensLength() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FramingLensLength;
    }

    // key 0xE7A8D3F5DC644B2C, layout +0x0D0
    const TypeOf_FramingPitch &FramingPitch() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FramingPitch;
    }

    // key 0x717A5CBB63FC27BC, layout +0x0CC
    const TypeOf_FramingRoll &FramingRoll() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FramingRoll;
    }

    // key 0x4FACBDC2C0A44BF3, layout +0x0C8
    const TypeOf_FramingYaw &FramingYaw() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FramingYaw;
    }

    // key 0x42659F1372174ADD
    const TypeOf_Key_42659F1372174ADD &Key_42659F1372174ADD() const
    {
        const TypeOf_Key_42659F1372174ADD *value = static_cast<const TypeOf_Key_42659F1372174ADD *>(GetAttributePointer(0x42659F1372174ADDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_42659F1372174ADD *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_42659F1372174ADD)));
    }

    // key 0xD70C95EDC16A7DFC, layout +0x074
    const TypeOf_Key_D70C95EDC16A7DFC &Key_D70C95EDC16A7DFC() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Key_D70C95EDC16A7DFC;
    }

    // key 0xD5CE943C1FB6B13C, layout +0x0B8
    const TypeOf_OptionAnchor &OptionAnchor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->OptionAnchor;
    }

    // key 0x4CB0D48A7426CEFB, layout +0x0B4
    const TypeOf_OptionCollisionType &OptionCollisionType() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->OptionCollisionType;
    }

    // key 0x740AB7113D3F29E0, layout +0x0B0
    const TypeOf_OptionCompassNorth &OptionCompassNorth() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->OptionCompassNorth;
    }

    // key 0xE2C4F6D9A0C85CE6, layout +0x0AD
    const TypeOf_OptionFollowSubjectInAir &OptionFollowSubjectInAir() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->OptionFollowSubjectInAir;
    }

    // key 0xCD54D2BAE486BEB9, layout +0x0AC
    const TypeOf_OptionMirrorForStance &OptionMirrorForStance() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->OptionMirrorForStance;
    }

    // key 0xC5616CA7144BF6B1, layout +0x0AB
    const TypeOf_OptionSnapToReferencePoint &OptionSnapToReferencePoint() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->OptionSnapToReferencePoint;
    }

    // key 0x9DE8B4973CE335C2, layout +0x0AA
    const TypeOf_OptionUseDropPredictor &OptionUseDropPredictor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->OptionUseDropPredictor;
    }

    // key 0x3858D10904B7539C, layout +0x0A9
    const TypeOf_OptionUseFreeCamStick &OptionUseFreeCamStick() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->OptionUseFreeCamStick;
    }

    // key 0xB2A4AB0C55AF5644, layout +0x0A8
    const TypeOf_OptionUsePreviousShot &OptionUsePreviousShot() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->OptionUsePreviousShot;
    }

    // key 0x7F34BF29B30BAE3D, layout +0x0A4
    const TypeOf_PositionDistance &PositionDistance() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PositionDistance;
    }

    // key 0x1A86BC9A541B12EB, layout +0x0A0
    const TypeOf_PositionElevation &PositionElevation() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PositionElevation;
    }

    // key 0x42A9FE4CD54BEFB8, layout +0x09C
    const TypeOf_PositionHeading &PositionHeading() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PositionHeading;
    }

    // key 0x479C7C841DAE4ABE, layout +0x098
    const TypeOf_ReferenceBoardOffset &ReferenceBoardOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ReferenceBoardOffset;
    }

    // key 0xA72C686DB5B416F9, layout +0x094
    const TypeOf_ReferenceWeightAnchor &ReferenceWeightAnchor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ReferenceWeightAnchor;
    }

    // key 0x01E9C792045F38A4, layout +0x090
    const TypeOf_ReferenceWeightBoard &ReferenceWeightBoard() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ReferenceWeightBoard;
    }

    // key 0xF28AFF8AD0F5A1CB, layout +0x08C
    const TypeOf_ReferenceWeightCOM &ReferenceWeightCOM() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ReferenceWeightCOM;
    }

    // key 0x80E751C1696F84DA, layout +0x088
    const TypeOf_ReferenceWeightDampedCOM &ReferenceWeightDampedCOM() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ReferenceWeightDampedCOM;
    }

    // key 0xEEC6EFC1EA719BA1, layout +0x084
    const TypeOf_ReferenceWeightFeet &ReferenceWeightFeet() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ReferenceWeightFeet;
    }

    // key 0xA0C996DC1B62D60A, layout +0x080
    const TypeOf_ReferenceWeightGrind &ReferenceWeightGrind() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ReferenceWeightGrind;
    }

    // key 0xC6D0AFB95FC3A66D, layout +0x07C
    const TypeOf_ReferenceWeightHead &ReferenceWeightHead() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ReferenceWeightHead;
    }

    // key 0xCC0E22F1BD3730D8, layout +0x078
    const TypeOf_ReferenceWeightHips &ReferenceWeightHips() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ReferenceWeightHips;
    }

    // key 0x4A9614DEF1F58DA0, layout +0x070
    const TypeOf_ReferenceWeightTrajectory &ReferenceWeightTrajectory() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ReferenceWeightTrajectory;
    }

    // key 0x91F002CD932482FE, layout +0x06C
    const TypeOf_ShotType &ShotType() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ShotType;
    }

    // key 0x20E508D78F73AB4A, layout +0x068
    const TypeOf_SmoothingBlendValue &SmoothingBlendValue() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SmoothingBlendValue;
    }

    // key 0x81ECD6416DCEF222, layout +0x064
    const TypeOf_SmoothingDirection &SmoothingDirection() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SmoothingDirection;
    }

    // key 0x8BD5142FC81E686B, layout +0x060
    const TypeOf_SmoothingElevation &SmoothingElevation() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SmoothingElevation;
    }

    // key 0x19EA0E44E92BEFBB, layout +0x05C
    const TypeOf_SmoothingPitch &SmoothingPitch() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SmoothingPitch;
    }

    // key 0x1F9E6ACBFA4A6B24, layout +0x058
    const TypeOf_SmoothingYaw &SmoothingYaw() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SmoothingYaw;
    }

    // key 0xF76EC45AE07A171B, layout +0x054
    const TypeOf_TransitionTime &TransitionTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TransitionTime;
    }

    // key 0xBE2C134BB0CFB9D9, layout +0x050
    const TypeOf_TransitionTimeUnits &TransitionTimeUnits() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TransitionTimeUnits;
    }

    // key 0x994B6EE1EC4C5FE3, layout +0x04C
    const TypeOf_WorldHeading &WorldHeading() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WorldHeading;
    }

};

// layout offsets = the vault class definitions (a mismatch here breaks the layout accessors)
static_assert(offsetof(camera_shots::_LayoutStruct, BlendShot3) == 0x0, "camera_shots.BlendShot3");
static_assert(offsetof(camera_shots::_LayoutStruct, BlendShot2) == 0x18, "camera_shots.BlendShot2");
static_assert(offsetof(camera_shots::_LayoutStruct, BlendShot1) == 0x30, "camera_shots.BlendShot1");
static_assert(offsetof(camera_shots::_LayoutStruct, CollectionName) == 0x48, "camera_shots.CollectionName");
static_assert(offsetof(camera_shots::_LayoutStruct, WorldHeading) == 0x4C, "camera_shots.WorldHeading");
static_assert(offsetof(camera_shots::_LayoutStruct, TransitionTimeUnits) == 0x50, "camera_shots.TransitionTimeUnits");
static_assert(offsetof(camera_shots::_LayoutStruct, TransitionTime) == 0x54, "camera_shots.TransitionTime");
static_assert(offsetof(camera_shots::_LayoutStruct, SmoothingYaw) == 0x58, "camera_shots.SmoothingYaw");
static_assert(offsetof(camera_shots::_LayoutStruct, SmoothingPitch) == 0x5C, "camera_shots.SmoothingPitch");
static_assert(offsetof(camera_shots::_LayoutStruct, SmoothingElevation) == 0x60, "camera_shots.SmoothingElevation");
static_assert(offsetof(camera_shots::_LayoutStruct, SmoothingDirection) == 0x64, "camera_shots.SmoothingDirection");
static_assert(offsetof(camera_shots::_LayoutStruct, SmoothingBlendValue) == 0x68, "camera_shots.SmoothingBlendValue");
static_assert(offsetof(camera_shots::_LayoutStruct, ShotType) == 0x6C, "camera_shots.ShotType");
static_assert(offsetof(camera_shots::_LayoutStruct, ReferenceWeightTrajectory) == 0x70, "camera_shots.ReferenceWeightTrajectory");
static_assert(offsetof(camera_shots::_LayoutStruct, Key_D70C95EDC16A7DFC) == 0x74, "camera_shots.Key_D70C95EDC16A7DFC");
static_assert(offsetof(camera_shots::_LayoutStruct, ReferenceWeightHips) == 0x78, "camera_shots.ReferenceWeightHips");
static_assert(offsetof(camera_shots::_LayoutStruct, ReferenceWeightHead) == 0x7C, "camera_shots.ReferenceWeightHead");
static_assert(offsetof(camera_shots::_LayoutStruct, ReferenceWeightGrind) == 0x80, "camera_shots.ReferenceWeightGrind");
static_assert(offsetof(camera_shots::_LayoutStruct, ReferenceWeightFeet) == 0x84, "camera_shots.ReferenceWeightFeet");
static_assert(offsetof(camera_shots::_LayoutStruct, ReferenceWeightDampedCOM) == 0x88, "camera_shots.ReferenceWeightDampedCOM");
static_assert(offsetof(camera_shots::_LayoutStruct, ReferenceWeightCOM) == 0x8C, "camera_shots.ReferenceWeightCOM");
static_assert(offsetof(camera_shots::_LayoutStruct, ReferenceWeightBoard) == 0x90, "camera_shots.ReferenceWeightBoard");
static_assert(offsetof(camera_shots::_LayoutStruct, ReferenceWeightAnchor) == 0x94, "camera_shots.ReferenceWeightAnchor");
static_assert(offsetof(camera_shots::_LayoutStruct, ReferenceBoardOffset) == 0x98, "camera_shots.ReferenceBoardOffset");
static_assert(offsetof(camera_shots::_LayoutStruct, PositionHeading) == 0x9C, "camera_shots.PositionHeading");
static_assert(offsetof(camera_shots::_LayoutStruct, PositionElevation) == 0xA0, "camera_shots.PositionElevation");
static_assert(offsetof(camera_shots::_LayoutStruct, PositionDistance) == 0xA4, "camera_shots.PositionDistance");
static_assert(offsetof(camera_shots::_LayoutStruct, OptionUsePreviousShot) == 0xA8, "camera_shots.OptionUsePreviousShot");
static_assert(offsetof(camera_shots::_LayoutStruct, OptionUseFreeCamStick) == 0xA9, "camera_shots.OptionUseFreeCamStick");
static_assert(offsetof(camera_shots::_LayoutStruct, OptionUseDropPredictor) == 0xAA, "camera_shots.OptionUseDropPredictor");
static_assert(offsetof(camera_shots::_LayoutStruct, OptionSnapToReferencePoint) == 0xAB, "camera_shots.OptionSnapToReferencePoint");
static_assert(offsetof(camera_shots::_LayoutStruct, OptionMirrorForStance) == 0xAC, "camera_shots.OptionMirrorForStance");
static_assert(offsetof(camera_shots::_LayoutStruct, OptionFollowSubjectInAir) == 0xAD, "camera_shots.OptionFollowSubjectInAir");
static_assert(offsetof(camera_shots::_LayoutStruct, OptionCompassNorth) == 0xB0, "camera_shots.OptionCompassNorth");
static_assert(offsetof(camera_shots::_LayoutStruct, OptionCollisionType) == 0xB4, "camera_shots.OptionCollisionType");
static_assert(offsetof(camera_shots::_LayoutStruct, OptionAnchor) == 0xB8, "camera_shots.OptionAnchor");
static_assert(offsetof(camera_shots::_LayoutStruct, FXSubjectOpacity) == 0xBC, "camera_shots.FXSubjectOpacity");
static_assert(offsetof(camera_shots::_LayoutStruct, FXBlurTransition) == 0xC0, "camera_shots.FXBlurTransition");
static_assert(offsetof(camera_shots::_LayoutStruct, FXBlurShot) == 0xC4, "camera_shots.FXBlurShot");
static_assert(offsetof(camera_shots::_LayoutStruct, FramingYaw) == 0xC8, "camera_shots.FramingYaw");
static_assert(offsetof(camera_shots::_LayoutStruct, FramingRoll) == 0xCC, "camera_shots.FramingRoll");
static_assert(offsetof(camera_shots::_LayoutStruct, FramingPitch) == 0xD0, "camera_shots.FramingPitch");
static_assert(offsetof(camera_shots::_LayoutStruct, FramingLensLength) == 0xD4, "camera_shots.FramingLensLength");
static_assert(offsetof(camera_shots::_LayoutStruct, BlendValue) == 0xD8, "camera_shots.BlendValue");
static_assert(offsetof(camera_shots::_LayoutStruct, BlendType) == 0xDC, "camera_shots.BlendType");
static_assert(offsetof(camera_shots::_LayoutStruct, BlendPoint3) == 0xE0, "camera_shots.BlendPoint3");
static_assert(offsetof(camera_shots::_LayoutStruct, BlendPoint2) == 0xE4, "camera_shots.BlendPoint2");
static_assert(offsetof(camera_shots::_LayoutStruct, BlendPoint1) == 0xE8, "camera_shots.BlendPoint1");
static_assert(sizeof(camera_shots::_LayoutStruct) == 240, "camera_shots layout size");

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_CAMERA_SHOTS_H
