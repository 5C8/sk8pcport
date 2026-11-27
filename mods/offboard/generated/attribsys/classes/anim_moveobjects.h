// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::anim_moveobjects: generated accessors for the "anim_moveobjects" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: all of sk83's.
/// Class key 0x97B0272A2A7E54F8 = Attrib::StringHash64("anim_moveobjects"); layout 320 bytes, 4 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_ANIM_MOVEOBJECTS_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_ANIM_MOVEOBJECTS_H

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

class anim_moveobjects : private Attrib::Instance
{
    typedef Sk8::PointNegGraphData8 TypeOf_RotationCoefficient;
    typedef Sk8::PointNegGraphData8 TypeOf_StrengthCoefficient;
    typedef Sk8::PointNegGraphData8 TypeOf_XSpeedCoefficient;
    typedef Sk8::PointNegGraphData8 TypeOf_ZSpeedCoefficient;

public:
    /// The class's layout attributes at their offsets in each collection's layout data.
    struct _LayoutStruct
    {
        TypeOf_ZSpeedCoefficient ZSpeedCoefficient;      // +0x000
        TypeOf_XSpeedCoefficient XSpeedCoefficient;      // +0x050
        TypeOf_StrengthCoefficient StrengthCoefficient;  // +0x0A0
        TypeOf_RotationCoefficient RotationCoefficient;  // +0x0F0
    };

    static unsigned __int64 ClassKey()
    {
        return 0x97B0272A2A7E54F8ull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::anim_moveobjects");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::anim_moveobjects");
    }

    anim_moveobjects(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    anim_moveobjects(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    ~anim_moveobjects()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0xC34677BFEBF71C7C, layout +0x0F0
    const TypeOf_RotationCoefficient &RotationCoefficient() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->RotationCoefficient;
    }

    // key 0xC3A15E5DE438066F, layout +0x0A0
    const TypeOf_StrengthCoefficient &StrengthCoefficient() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->StrengthCoefficient;
    }

    // key 0x73D2D1F1CF9E0504, layout +0x050
    const TypeOf_XSpeedCoefficient &XSpeedCoefficient() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->XSpeedCoefficient;
    }

    // key 0x4053394CE953C0E3, layout +0x000
    const TypeOf_ZSpeedCoefficient &ZSpeedCoefficient() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ZSpeedCoefficient;
    }

};

// layout offsets = the vault class definitions (a mismatch here breaks the layout accessors)
static_assert(offsetof(anim_moveobjects::_LayoutStruct, ZSpeedCoefficient) == 0x0, "anim_moveobjects.ZSpeedCoefficient");
static_assert(offsetof(anim_moveobjects::_LayoutStruct, XSpeedCoefficient) == 0x50, "anim_moveobjects.XSpeedCoefficient");
static_assert(offsetof(anim_moveobjects::_LayoutStruct, StrengthCoefficient) == 0xA0, "anim_moveobjects.StrengthCoefficient");
static_assert(offsetof(anim_moveobjects::_LayoutStruct, RotationCoefficient) == 0xF0, "anim_moveobjects.RotationCoefficient");
static_assert(sizeof(anim_moveobjects::_LayoutStruct) == 320, "anim_moveobjects layout size");

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_ANIM_MOVEOBJECTS_H
