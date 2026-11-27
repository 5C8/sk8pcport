// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_state_offboard_jump: generated accessors for the "physics_state_offboard_jump" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: all of sk83's.
/// Class key 0x118B9162E0262FBF = Attrib::StringHash64("physics_state_offboard_jump"); layout 0 bytes, 2 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_STATE_OFFBOARD_JUMP_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_STATE_OFFBOARD_JUMP_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "attribsys/runtime/attribsys.h"
#include "rw/math/vpu/vector3.h"
#include "util/PointGraph.h"
#include "physics/physdata.h"
#include "generated/attribsys/classes/offboard_vault_types.h"   // mods/offboard/generated/attribsys/classes (include root mods/offboard)

namespace Attrib {
namespace Gen {

class physics_state_offboard_jump : private Attrib::Instance
{
    typedef Sk8::PointNegGraphData4 TypeOf_ApexHeightVsJumpHeight;
    typedef Sk8::PointNegGraphData8 TypeOf_ComDistVsJumpDistY;

public:
    static unsigned __int64 ClassKey()
    {
        return 0x118B9162E0262FBFull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_state_offboard_jump");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_state_offboard_jump");
    }

    physics_state_offboard_jump(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    physics_state_offboard_jump(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~physics_state_offboard_jump()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0xEC7DD184F869B215
    const TypeOf_ApexHeightVsJumpHeight &ApexHeightVsJumpHeight() const
    {
        const TypeOf_ApexHeightVsJumpHeight *value = static_cast<const TypeOf_ApexHeightVsJumpHeight *>(GetAttributePointer(0xEC7DD184F869B215ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ApexHeightVsJumpHeight *>(Attrib::DefaultDataArea(sizeof(TypeOf_ApexHeightVsJumpHeight)));
    }

    // key 0x0DBBA2EA14ABE028
    const TypeOf_ComDistVsJumpDistY &ComDistVsJumpDistY() const
    {
        const TypeOf_ComDistVsJumpDistY *value = static_cast<const TypeOf_ComDistVsJumpDistY *>(GetAttributePointer(0x0DBBA2EA14ABE028ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ComDistVsJumpDistY *>(Attrib::DefaultDataArea(sizeof(TypeOf_ComDistVsJumpDistY)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_STATE_OFFBOARD_JUMP_H
