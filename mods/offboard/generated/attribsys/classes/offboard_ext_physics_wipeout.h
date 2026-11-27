// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::offboard_ext_physics_wipeout: generated accessors for the "offboard_ext_physics_wipeout" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the sk83 fields Skate 1's "physics_wipeout"
/// class lacks, as the mod class "offboard_ext_physics_wipeout" in data/db/offboard.vlt (skater.vlt stays Skate 1's). Same
/// collection keys and parents as Skate 1's physics_wipeout rows: construct it with the key you would give
/// Attrib::Gen::physics_wipeout. Values sit on the root rows (sk83 row of the same name, else sk83 default).
/// Class key 0x539DEABDF59E2CF2 = Attrib::StringHash64("offboard_ext_physics_wipeout"); layout 0 bytes, 12 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_WIPEOUT_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_WIPEOUT_H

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

class offboard_ext_physics_wipeout : private Attrib::Instance
{
    typedef float TypeOf_MaxSpeedEnteringOffBoard;
    typedef float TypeOf_MaxSpeedLandingOnBoard;
    typedef float TypeOf_Wipeout_OB_Air_MinSpeed;
    typedef float TypeOf_Wipeout_OB_Air_SkelMaxContact;
    typedef float TypeOf_Wipeout_OB_Air_SkelMaxDisp;
    typedef float TypeOf_Wipeout_OB_MaxSquash;
    typedef float TypeOf_Wipeout_OB_MinSpeed;
    typedef float TypeOf_Wipeout_OB_SkeletonMaxContact;
    typedef float TypeOf_Wipeout_OB_SkeletonMaxContactArms;
    typedef float TypeOf_Wipeout_OB_SkeletonMaxDisp;
    typedef float TypeOf_Wipeout_OB_VehicleContact;
    typedef float TypeOf_Wipeout_OB_VehicleScalar;

public:
    static unsigned __int64 ClassKey()
    {
        return 0x539DEABDF59E2CF2ull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::offboard_ext_physics_wipeout");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::offboard_ext_physics_wipeout");
    }

    offboard_ext_physics_wipeout(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    offboard_ext_physics_wipeout(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~offboard_ext_physics_wipeout()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0xF784AC3BA4422FFD
    const TypeOf_MaxSpeedEnteringOffBoard &MaxSpeedEnteringOffBoard() const
    {
        const TypeOf_MaxSpeedEnteringOffBoard *value = static_cast<const TypeOf_MaxSpeedEnteringOffBoard *>(GetAttributePointer(0xF784AC3BA4422FFDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxSpeedEnteringOffBoard *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxSpeedEnteringOffBoard)));
    }

    // key 0xEE81DD78506E4A2D
    const TypeOf_MaxSpeedLandingOnBoard &MaxSpeedLandingOnBoard() const
    {
        const TypeOf_MaxSpeedLandingOnBoard *value = static_cast<const TypeOf_MaxSpeedLandingOnBoard *>(GetAttributePointer(0xEE81DD78506E4A2Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxSpeedLandingOnBoard *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxSpeedLandingOnBoard)));
    }

    // key 0x12155448D54EF4DB
    const TypeOf_Wipeout_OB_Air_MinSpeed &Wipeout_OB_Air_MinSpeed() const
    {
        const TypeOf_Wipeout_OB_Air_MinSpeed *value = static_cast<const TypeOf_Wipeout_OB_Air_MinSpeed *>(GetAttributePointer(0x12155448D54EF4DBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wipeout_OB_Air_MinSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wipeout_OB_Air_MinSpeed)));
    }

    // key 0xD513AEC17267304A
    const TypeOf_Wipeout_OB_Air_SkelMaxContact &Wipeout_OB_Air_SkelMaxContact() const
    {
        const TypeOf_Wipeout_OB_Air_SkelMaxContact *value = static_cast<const TypeOf_Wipeout_OB_Air_SkelMaxContact *>(GetAttributePointer(0xD513AEC17267304Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wipeout_OB_Air_SkelMaxContact *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wipeout_OB_Air_SkelMaxContact)));
    }

    // key 0x50C961ACB033757D
    const TypeOf_Wipeout_OB_Air_SkelMaxDisp &Wipeout_OB_Air_SkelMaxDisp() const
    {
        const TypeOf_Wipeout_OB_Air_SkelMaxDisp *value = static_cast<const TypeOf_Wipeout_OB_Air_SkelMaxDisp *>(GetAttributePointer(0x50C961ACB033757Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wipeout_OB_Air_SkelMaxDisp *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wipeout_OB_Air_SkelMaxDisp)));
    }

    // key 0xC1D64BCC60F08410
    const TypeOf_Wipeout_OB_MaxSquash &Wipeout_OB_MaxSquash() const
    {
        const TypeOf_Wipeout_OB_MaxSquash *value = static_cast<const TypeOf_Wipeout_OB_MaxSquash *>(GetAttributePointer(0xC1D64BCC60F08410ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wipeout_OB_MaxSquash *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wipeout_OB_MaxSquash)));
    }

    // key 0x3560F8C10AE6FD15
    const TypeOf_Wipeout_OB_MinSpeed &Wipeout_OB_MinSpeed() const
    {
        const TypeOf_Wipeout_OB_MinSpeed *value = static_cast<const TypeOf_Wipeout_OB_MinSpeed *>(GetAttributePointer(0x3560F8C10AE6FD15ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wipeout_OB_MinSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wipeout_OB_MinSpeed)));
    }

    // key 0x90221E4C63A299C5
    const TypeOf_Wipeout_OB_SkeletonMaxContact &Wipeout_OB_SkeletonMaxContact() const
    {
        const TypeOf_Wipeout_OB_SkeletonMaxContact *value = static_cast<const TypeOf_Wipeout_OB_SkeletonMaxContact *>(GetAttributePointer(0x90221E4C63A299C5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wipeout_OB_SkeletonMaxContact *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wipeout_OB_SkeletonMaxContact)));
    }

    // key 0x6167B20921243E65
    const TypeOf_Wipeout_OB_SkeletonMaxContactArms &Wipeout_OB_SkeletonMaxContactArms() const
    {
        const TypeOf_Wipeout_OB_SkeletonMaxContactArms *value = static_cast<const TypeOf_Wipeout_OB_SkeletonMaxContactArms *>(GetAttributePointer(0x6167B20921243E65ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wipeout_OB_SkeletonMaxContactArms *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wipeout_OB_SkeletonMaxContactArms)));
    }

    // key 0xB2B046B500EADAEE
    const TypeOf_Wipeout_OB_SkeletonMaxDisp &Wipeout_OB_SkeletonMaxDisp() const
    {
        const TypeOf_Wipeout_OB_SkeletonMaxDisp *value = static_cast<const TypeOf_Wipeout_OB_SkeletonMaxDisp *>(GetAttributePointer(0xB2B046B500EADAEEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wipeout_OB_SkeletonMaxDisp *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wipeout_OB_SkeletonMaxDisp)));
    }

    // key 0x155F79EEF9448122
    const TypeOf_Wipeout_OB_VehicleContact &Wipeout_OB_VehicleContact() const
    {
        const TypeOf_Wipeout_OB_VehicleContact *value = static_cast<const TypeOf_Wipeout_OB_VehicleContact *>(GetAttributePointer(0x155F79EEF9448122ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wipeout_OB_VehicleContact *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wipeout_OB_VehicleContact)));
    }

    // key 0xD3E52D70ACCC4432
    const TypeOf_Wipeout_OB_VehicleScalar &Wipeout_OB_VehicleScalar() const
    {
        const TypeOf_Wipeout_OB_VehicleScalar *value = static_cast<const TypeOf_Wipeout_OB_VehicleScalar *>(GetAttributePointer(0xD3E52D70ACCC4432ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wipeout_OB_VehicleScalar *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wipeout_OB_VehicleScalar)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_WIPEOUT_H
