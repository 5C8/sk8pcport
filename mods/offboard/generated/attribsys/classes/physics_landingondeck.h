// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_landingondeck: generated accessors for the "physics_landingondeck" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: all of sk83's.
/// Class key 0x2377CEF0FF59C4D2 = Attrib::StringHash64("physics_landingondeck"); layout 28 bytes, 7 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_LANDINGONDECK_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_LANDINGONDECK_H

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

class physics_landingondeck : private Attrib::Instance
{
    typedef float TypeOf_ApproxCOMHeightOnLanding;
    typedef float TypeOf_BodySpinDeltaAuto;
    typedef float TypeOf_BodySpinDeltaInput;
    typedef float TypeOf_BodySpinSpeed;
    typedef float TypeOf_BodySpinSpeedAuto;
    typedef float TypeOf_DeckMinUprightness;
    typedef float TypeOf_MinAngleToAutoTurn;

public:
    /// The class's layout attributes at their offsets in each collection's layout data.
    struct _LayoutStruct
    {
        TypeOf_MinAngleToAutoTurn MinAngleToAutoTurn;    // +0x000
        TypeOf_DeckMinUprightness DeckMinUprightness;    // +0x004
        TypeOf_BodySpinSpeedAuto BodySpinSpeedAuto;      // +0x008
        TypeOf_BodySpinSpeed BodySpinSpeed;              // +0x00C
        TypeOf_BodySpinDeltaInput BodySpinDeltaInput;    // +0x010
        TypeOf_BodySpinDeltaAuto BodySpinDeltaAuto;      // +0x014
        TypeOf_ApproxCOMHeightOnLanding ApproxCOMHeightOnLanding; // +0x018
    };

    static unsigned __int64 ClassKey()
    {
        return 0x2377CEF0FF59C4D2ull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_landingondeck");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_landingondeck");
    }

    physics_landingondeck(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_landingondeck(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    ~physics_landingondeck()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0xA2CB5A7BD91DFBD6, layout +0x018
    const TypeOf_ApproxCOMHeightOnLanding &ApproxCOMHeightOnLanding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ApproxCOMHeightOnLanding;
    }

    // key 0xCE82748B1A0A32C4, layout +0x014
    const TypeOf_BodySpinDeltaAuto &BodySpinDeltaAuto() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BodySpinDeltaAuto;
    }

    // key 0x29D08B5221EFB58F, layout +0x010
    const TypeOf_BodySpinDeltaInput &BodySpinDeltaInput() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BodySpinDeltaInput;
    }

    // key 0x07292400DC2F83EB, layout +0x00C
    const TypeOf_BodySpinSpeed &BodySpinSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BodySpinSpeed;
    }

    // key 0xC91812C54DB2E23B, layout +0x008
    const TypeOf_BodySpinSpeedAuto &BodySpinSpeedAuto() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BodySpinSpeedAuto;
    }

    // key 0x6793FB9B11675BEB, layout +0x004
    const TypeOf_DeckMinUprightness &DeckMinUprightness() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckMinUprightness;
    }

    // key 0x2B77BE5C70B65127, layout +0x000
    const TypeOf_MinAngleToAutoTurn &MinAngleToAutoTurn() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinAngleToAutoTurn;
    }

};

// layout offsets = the vault class definitions (a mismatch here breaks the layout accessors)
static_assert(offsetof(physics_landingondeck::_LayoutStruct, MinAngleToAutoTurn) == 0x0, "physics_landingondeck.MinAngleToAutoTurn");
static_assert(offsetof(physics_landingondeck::_LayoutStruct, DeckMinUprightness) == 0x4, "physics_landingondeck.DeckMinUprightness");
static_assert(offsetof(physics_landingondeck::_LayoutStruct, BodySpinSpeedAuto) == 0x8, "physics_landingondeck.BodySpinSpeedAuto");
static_assert(offsetof(physics_landingondeck::_LayoutStruct, BodySpinSpeed) == 0xC, "physics_landingondeck.BodySpinSpeed");
static_assert(offsetof(physics_landingondeck::_LayoutStruct, BodySpinDeltaInput) == 0x10, "physics_landingondeck.BodySpinDeltaInput");
static_assert(offsetof(physics_landingondeck::_LayoutStruct, BodySpinDeltaAuto) == 0x14, "physics_landingondeck.BodySpinDeltaAuto");
static_assert(offsetof(physics_landingondeck::_LayoutStruct, ApproxCOMHeightOnLanding) == 0x18, "physics_landingondeck.ApproxCOMHeightOnLanding");
static_assert(sizeof(physics_landingondeck::_LayoutStruct) == 28, "physics_landingondeck layout size");

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_LANDINGONDECK_H
