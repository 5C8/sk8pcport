// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_state_offboard: generated accessors for the "physics_state_offboard" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: all of sk83's.
/// Class key 0x492026E0F096F283 = Attrib::StringHash64("physics_state_offboard"); layout 464 bytes, 19 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_STATE_OFFBOARD_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_STATE_OFFBOARD_H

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

class physics_state_offboard : private Attrib::Instance
{
    typedef Sk8::PointGraphData8 TypeOf_AnimSpeedVsStick;
    typedef rw::math::vpu::Vector3 TypeOf_GrabBoxOffset;
    typedef rw::math::vpu::Vector3 TypeOf_GrabBoxSize;
    typedef rw::math::vpu::Vector3 TypeOf_GrabBoxSizeGrabbing;
    typedef float TypeOf_GrabSplineAngleLimit;
    typedef float TypeOf_GrabSplineAngleLimitGrabbing;
    typedef float TypeOf_GrabSplineBlendAdjustMaxSpeed;
    typedef float TypeOf_GrabSplineEndExclusion;
    typedef float TypeOf_GrabSplineMaxAngleToHorizontal;
    typedef float TypeOf_GrabSplineMaxAngleToHorizontalGrabbing;
    typedef float TypeOf_IdleMaxTurn;
    typedef float TypeOf_InputAngularVelScalar;
    typedef float TypeOf_LocomotionBigAirMinTime;
    typedef float TypeOf_MovObj_DScalar;
    typedef float TypeOf_MovObj_PScalar;
    typedef Sk8::PointNegGraphData8 TypeOf_ObjectPushingSpeedVsInput;
    typedef Sk8::PointNegGraphData8 TypeOf_StepTurnVsDesiredTurn;
    typedef Sk8::PointGraphData8 TypeOf_TrajectoryHeightVsSpeed;
    typedef Sk8::PointNegGraphData8 TypeOf_TurnAngleVsInput;

public:
    /// The class's layout attributes at their offsets in each collection's layout data.
    struct _LayoutStruct
    {
        TypeOf_GrabBoxSizeGrabbing GrabBoxSizeGrabbing;  // +0x000
        TypeOf_GrabBoxSize GrabBoxSize;                  // +0x010
        TypeOf_GrabBoxOffset GrabBoxOffset;              // +0x020
        TypeOf_TurnAngleVsInput TurnAngleVsInput;        // +0x030
        TypeOf_StepTurnVsDesiredTurn StepTurnVsDesiredTurn; // +0x080
        TypeOf_ObjectPushingSpeedVsInput ObjectPushingSpeedVsInput; // +0x0D0
        TypeOf_TrajectoryHeightVsSpeed TrajectoryHeightVsSpeed; // +0x120
        TypeOf_AnimSpeedVsStick AnimSpeedVsStick;        // +0x160
        TypeOf_MovObj_PScalar MovObj_PScalar;            // +0x1A0
        TypeOf_MovObj_DScalar MovObj_DScalar;            // +0x1A4
        TypeOf_LocomotionBigAirMinTime LocomotionBigAirMinTime; // +0x1A8
        TypeOf_InputAngularVelScalar InputAngularVelScalar; // +0x1AC
        TypeOf_IdleMaxTurn IdleMaxTurn;                  // +0x1B0
        TypeOf_GrabSplineMaxAngleToHorizontalGrabbing GrabSplineMaxAngleToHorizontalGrabbing; // +0x1B4
        TypeOf_GrabSplineMaxAngleToHorizontal GrabSplineMaxAngleToHorizontal; // +0x1B8
        TypeOf_GrabSplineEndExclusion GrabSplineEndExclusion; // +0x1BC
        TypeOf_GrabSplineBlendAdjustMaxSpeed GrabSplineBlendAdjustMaxSpeed; // +0x1C0
        TypeOf_GrabSplineAngleLimitGrabbing GrabSplineAngleLimitGrabbing; // +0x1C4
        TypeOf_GrabSplineAngleLimit GrabSplineAngleLimit; // +0x1C8
        unsigned char _pad1CC[0x4];
    };

    static unsigned __int64 ClassKey()
    {
        return 0x492026E0F096F283ull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_state_offboard");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_state_offboard");
    }

    physics_state_offboard(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_state_offboard(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    ~physics_state_offboard()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0x9A266DA3B97D0018, layout +0x160
    const TypeOf_AnimSpeedVsStick &AnimSpeedVsStick() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AnimSpeedVsStick;
    }

    // key 0xFE50188A8336FDF9, layout +0x020
    const TypeOf_GrabBoxOffset &GrabBoxOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrabBoxOffset;
    }

    // key 0xC8B6F949FDFFEAAE, layout +0x010
    const TypeOf_GrabBoxSize &GrabBoxSize() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrabBoxSize;
    }

    // key 0xA03EA2AC5576E738, layout +0x000
    const TypeOf_GrabBoxSizeGrabbing &GrabBoxSizeGrabbing() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrabBoxSizeGrabbing;
    }

    // key 0xB631F1A5EBC5470A, layout +0x1C8
    const TypeOf_GrabSplineAngleLimit &GrabSplineAngleLimit() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrabSplineAngleLimit;
    }

    // key 0x5ACA7C5D3094E026, layout +0x1C4
    const TypeOf_GrabSplineAngleLimitGrabbing &GrabSplineAngleLimitGrabbing() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrabSplineAngleLimitGrabbing;
    }

    // key 0x1B8F17A8DA7B75AA, layout +0x1C0
    const TypeOf_GrabSplineBlendAdjustMaxSpeed &GrabSplineBlendAdjustMaxSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrabSplineBlendAdjustMaxSpeed;
    }

    // key 0x25236F554677F74F, layout +0x1BC
    const TypeOf_GrabSplineEndExclusion &GrabSplineEndExclusion() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrabSplineEndExclusion;
    }

    // key 0xE5D0E7B2FBB4F684, layout +0x1B8
    const TypeOf_GrabSplineMaxAngleToHorizontal &GrabSplineMaxAngleToHorizontal() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrabSplineMaxAngleToHorizontal;
    }

    // key 0x6B82E41E1DA0DB91, layout +0x1B4
    const TypeOf_GrabSplineMaxAngleToHorizontalGrabbing &GrabSplineMaxAngleToHorizontalGrabbing() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrabSplineMaxAngleToHorizontalGrabbing;
    }

    // key 0x9BF48A8551975CEF, layout +0x1B0
    const TypeOf_IdleMaxTurn &IdleMaxTurn() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->IdleMaxTurn;
    }

    // key 0xB0BD377B498277F3, layout +0x1AC
    const TypeOf_InputAngularVelScalar &InputAngularVelScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->InputAngularVelScalar;
    }

    // key 0x971E130C27193D76, layout +0x1A8
    const TypeOf_LocomotionBigAirMinTime &LocomotionBigAirMinTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LocomotionBigAirMinTime;
    }

    // key 0x93799ED5E27D7E4F, layout +0x1A4
    const TypeOf_MovObj_DScalar &MovObj_DScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MovObj_DScalar;
    }

    // key 0xC719F1BC7794EBD6, layout +0x1A0
    const TypeOf_MovObj_PScalar &MovObj_PScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MovObj_PScalar;
    }

    // key 0x1B008FE09DED2EAB, layout +0x0D0
    const TypeOf_ObjectPushingSpeedVsInput &ObjectPushingSpeedVsInput() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ObjectPushingSpeedVsInput;
    }

    // key 0x24E76E2CAF7A90F8, layout +0x080
    const TypeOf_StepTurnVsDesiredTurn &StepTurnVsDesiredTurn() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->StepTurnVsDesiredTurn;
    }

    // key 0x00892CDC4BF7755B, layout +0x120
    const TypeOf_TrajectoryHeightVsSpeed &TrajectoryHeightVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TrajectoryHeightVsSpeed;
    }

    // key 0xE8C68CDBC3A35230, layout +0x030
    const TypeOf_TurnAngleVsInput &TurnAngleVsInput() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TurnAngleVsInput;
    }

};

// layout offsets = the vault class definitions (a mismatch here breaks the layout accessors)
static_assert(offsetof(physics_state_offboard::_LayoutStruct, GrabBoxSizeGrabbing) == 0x0, "physics_state_offboard.GrabBoxSizeGrabbing");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, GrabBoxSize) == 0x10, "physics_state_offboard.GrabBoxSize");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, GrabBoxOffset) == 0x20, "physics_state_offboard.GrabBoxOffset");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, TurnAngleVsInput) == 0x30, "physics_state_offboard.TurnAngleVsInput");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, StepTurnVsDesiredTurn) == 0x80, "physics_state_offboard.StepTurnVsDesiredTurn");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, ObjectPushingSpeedVsInput) == 0xD0, "physics_state_offboard.ObjectPushingSpeedVsInput");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, TrajectoryHeightVsSpeed) == 0x120, "physics_state_offboard.TrajectoryHeightVsSpeed");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, AnimSpeedVsStick) == 0x160, "physics_state_offboard.AnimSpeedVsStick");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, MovObj_PScalar) == 0x1A0, "physics_state_offboard.MovObj_PScalar");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, MovObj_DScalar) == 0x1A4, "physics_state_offboard.MovObj_DScalar");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, LocomotionBigAirMinTime) == 0x1A8, "physics_state_offboard.LocomotionBigAirMinTime");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, InputAngularVelScalar) == 0x1AC, "physics_state_offboard.InputAngularVelScalar");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, IdleMaxTurn) == 0x1B0, "physics_state_offboard.IdleMaxTurn");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, GrabSplineMaxAngleToHorizontalGrabbing) == 0x1B4, "physics_state_offboard.GrabSplineMaxAngleToHorizontalGrabbing");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, GrabSplineMaxAngleToHorizontal) == 0x1B8, "physics_state_offboard.GrabSplineMaxAngleToHorizontal");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, GrabSplineEndExclusion) == 0x1BC, "physics_state_offboard.GrabSplineEndExclusion");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, GrabSplineBlendAdjustMaxSpeed) == 0x1C0, "physics_state_offboard.GrabSplineBlendAdjustMaxSpeed");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, GrabSplineAngleLimitGrabbing) == 0x1C4, "physics_state_offboard.GrabSplineAngleLimitGrabbing");
static_assert(offsetof(physics_state_offboard::_LayoutStruct, GrabSplineAngleLimit) == 0x1C8, "physics_state_offboard.GrabSplineAngleLimit");
static_assert(sizeof(physics_state_offboard::_LayoutStruct) == 464, "physics_state_offboard layout size");

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_STATE_OFFBOARD_H
