// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_biped: generated accessors for the "physics_biped" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: all of sk83's.
/// Class key 0x02F3C65A5A6AC6D3 = Attrib::StringHash64("physics_biped"); layout 904 bytes, 12 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_BIPED_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_BIPED_H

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

class physics_biped : private Attrib::Instance
{
    typedef Sk8::PointNegGraphData8 TypeOf_AutoTurnVsAngle;
    typedef float TypeOf_JumpHeight;
    typedef float TypeOf_JumpSpeedScalar;
    typedef Sk8::PointNegGraphData8 TypeOf_Key_31309236050A8F09;
    typedef Sk8::PointNegGraphData8 TypeOf_Key_6B93C51256A30FB4;
    typedef Sk8::PointNegGraphData4 TypeOf_Key_7209DCFDF3015EBF;
    typedef Sk8::PointNegGraphData16 TypeOf_Key_CE8C0D4C6B92FD27;
    typedef Sk8::PointNegGraphData8 TypeOf_SlideVsSlope;
    typedef Sk8::PointNegGraphData8 TypeOf_SlideVsSpeed;
    typedef Sk8::PointNegGraphData16 TypeOf_SpeedVsInput;
    typedef Sk8::PointNegGraphData8 TypeOf_TurnDeltaVsSpeed;
    typedef Sk8::PointNegGraphData8 TypeOf_TurnVsSpeed;

public:
    /// The class's layout attributes at their offsets in each collection's layout data.
    struct _LayoutStruct
    {
        TypeOf_Key_CE8C0D4C6B92FD27 Key_CE8C0D4C6B92FD27; // +0x000
        TypeOf_SpeedVsInput SpeedVsInput;                // +0x090
        TypeOf_TurnVsSpeed TurnVsSpeed;                  // +0x120
        TypeOf_TurnDeltaVsSpeed TurnDeltaVsSpeed;        // +0x170
        TypeOf_Key_6B93C51256A30FB4 Key_6B93C51256A30FB4; // +0x1C0
        TypeOf_SlideVsSpeed SlideVsSpeed;                // +0x210
        TypeOf_SlideVsSlope SlideVsSlope;                // +0x260
        TypeOf_Key_31309236050A8F09 Key_31309236050A8F09; // +0x2B0
        TypeOf_AutoTurnVsAngle AutoTurnVsAngle;          // +0x300
        TypeOf_Key_7209DCFDF3015EBF Key_7209DCFDF3015EBF; // +0x350
        TypeOf_JumpSpeedScalar JumpSpeedScalar;          // +0x380
        TypeOf_JumpHeight JumpHeight;                    // +0x384
    };

    static unsigned __int64 ClassKey()
    {
        return 0x02F3C65A5A6AC6D3ull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_biped");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_biped");
    }

    physics_biped(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_biped(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    ~physics_biped()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0x3C99BC4FFAF04D2C, layout +0x300
    const TypeOf_AutoTurnVsAngle &AutoTurnVsAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AutoTurnVsAngle;
    }

    // key 0x45C5A49D09A5A3E3, layout +0x384
    const TypeOf_JumpHeight &JumpHeight() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JumpHeight;
    }

    // key 0x5DC5A36C8CAAA929, layout +0x380
    const TypeOf_JumpSpeedScalar &JumpSpeedScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JumpSpeedScalar;
    }

    // key 0x31309236050A8F09, layout +0x2B0
    const TypeOf_Key_31309236050A8F09 &Key_31309236050A8F09() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Key_31309236050A8F09;
    }

    // key 0x6B93C51256A30FB4, layout +0x1C0
    const TypeOf_Key_6B93C51256A30FB4 &Key_6B93C51256A30FB4() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Key_6B93C51256A30FB4;
    }

    // key 0x7209DCFDF3015EBF, layout +0x350
    const TypeOf_Key_7209DCFDF3015EBF &Key_7209DCFDF3015EBF() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Key_7209DCFDF3015EBF;
    }

    // key 0xCE8C0D4C6B92FD27, layout +0x000
    const TypeOf_Key_CE8C0D4C6B92FD27 &Key_CE8C0D4C6B92FD27() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Key_CE8C0D4C6B92FD27;
    }

    // key 0xF0263B108212FCD0, layout +0x260
    const TypeOf_SlideVsSlope &SlideVsSlope() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SlideVsSlope;
    }

    // key 0x6BDA26A323071F53, layout +0x210
    const TypeOf_SlideVsSpeed &SlideVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SlideVsSpeed;
    }

    // key 0x6D2FF849DB66765B, layout +0x090
    const TypeOf_SpeedVsInput &SpeedVsInput() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SpeedVsInput;
    }

    // key 0x75AACD52893C1EB3, layout +0x170
    const TypeOf_TurnDeltaVsSpeed &TurnDeltaVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TurnDeltaVsSpeed;
    }

    // key 0x2F41728BA4D5E506, layout +0x120
    const TypeOf_TurnVsSpeed &TurnVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TurnVsSpeed;
    }

};

// layout offsets = the vault class definitions (a mismatch here breaks the layout accessors)
static_assert(offsetof(physics_biped::_LayoutStruct, Key_CE8C0D4C6B92FD27) == 0x0, "physics_biped.Key_CE8C0D4C6B92FD27");
static_assert(offsetof(physics_biped::_LayoutStruct, SpeedVsInput) == 0x90, "physics_biped.SpeedVsInput");
static_assert(offsetof(physics_biped::_LayoutStruct, TurnVsSpeed) == 0x120, "physics_biped.TurnVsSpeed");
static_assert(offsetof(physics_biped::_LayoutStruct, TurnDeltaVsSpeed) == 0x170, "physics_biped.TurnDeltaVsSpeed");
static_assert(offsetof(physics_biped::_LayoutStruct, Key_6B93C51256A30FB4) == 0x1C0, "physics_biped.Key_6B93C51256A30FB4");
static_assert(offsetof(physics_biped::_LayoutStruct, SlideVsSpeed) == 0x210, "physics_biped.SlideVsSpeed");
static_assert(offsetof(physics_biped::_LayoutStruct, SlideVsSlope) == 0x260, "physics_biped.SlideVsSlope");
static_assert(offsetof(physics_biped::_LayoutStruct, Key_31309236050A8F09) == 0x2B0, "physics_biped.Key_31309236050A8F09");
static_assert(offsetof(physics_biped::_LayoutStruct, AutoTurnVsAngle) == 0x300, "physics_biped.AutoTurnVsAngle");
static_assert(offsetof(physics_biped::_LayoutStruct, Key_7209DCFDF3015EBF) == 0x350, "physics_biped.Key_7209DCFDF3015EBF");
static_assert(offsetof(physics_biped::_LayoutStruct, JumpSpeedScalar) == 0x380, "physics_biped.JumpSpeedScalar");
static_assert(offsetof(physics_biped::_LayoutStruct, JumpHeight) == 0x384, "physics_biped.JumpHeight");
static_assert(sizeof(physics_biped::_LayoutStruct) == 904, "physics_biped layout size");

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_BIPED_H
