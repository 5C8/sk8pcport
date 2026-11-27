// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::offboard_ext_physics_jump: generated accessors for the "offboard_ext_physics_jump" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the sk83 fields Skate 1's "physics_jump"
/// class lacks, as the mod class "offboard_ext_physics_jump" in data/db/offboard.vlt (skater.vlt stays Skate 1's). Same
/// collection keys and parents as Skate 1's physics_jump rows: construct it with the key you would give
/// Attrib::Gen::physics_jump. Values sit on the root rows (sk83 row of the same name, else sk83 default).
/// Class key 0x8E698E6AFBE70010 = Attrib::StringHash64("offboard_ext_physics_jump"); layout 0 bytes, 2 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_JUMP_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_JUMP_H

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

class offboard_ext_physics_jump : private Attrib::Instance
{
    typedef float TypeOf_HippyJumpMaxHeight;
    typedef float TypeOf_HippyJumpMinHeight;

public:
    static unsigned __int64 ClassKey()
    {
        return 0x8E698E6AFBE70010ull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::offboard_ext_physics_jump");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::offboard_ext_physics_jump");
    }

    offboard_ext_physics_jump(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    offboard_ext_physics_jump(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~offboard_ext_physics_jump()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0x7461BF1DEF2599D0
    const TypeOf_HippyJumpMaxHeight &HippyJumpMaxHeight() const
    {
        const TypeOf_HippyJumpMaxHeight *value = static_cast<const TypeOf_HippyJumpMaxHeight *>(GetAttributePointer(0x7461BF1DEF2599D0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HippyJumpMaxHeight *>(Attrib::DefaultDataArea(sizeof(TypeOf_HippyJumpMaxHeight)));
    }

    // key 0xEBDB4644F9ACD7BB
    const TypeOf_HippyJumpMinHeight &HippyJumpMinHeight() const
    {
        const TypeOf_HippyJumpMinHeight *value = static_cast<const TypeOf_HippyJumpMinHeight *>(GetAttributePointer(0xEBDB4644F9ACD7BBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HippyJumpMinHeight *>(Attrib::DefaultDataArea(sizeof(TypeOf_HippyJumpMinHeight)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_PHYSICS_JUMP_H
