// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_feetik: generated accessors for the "physics_feetik" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: all of sk83's.
/// File named physics_feetik_sk83.h: Skate 1 has its own physics_feetik.h (class physics_feetiK, capital K,
/// another class key); the include guard is prefixed OFFBOARD_ so both can be included.
/// Class key 0x26CBB677E20A88E1 = Attrib::StringHash64("physics_feetik"); layout 32 bytes, 5 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_FEETIK_SK83_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_FEETIK_SK83_H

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

class physics_feetik : private Attrib::Instance
{
    typedef rw::math::vpu::Vector3 TypeOf_IKBoneOnDeckBBox;
    typedef float TypeOf_distToeSide;
    typedef float TypeOf_distToeSole;
    typedef float TypeOf_distToeTip;
    typedef float TypeOf_distToeTop;

public:
    /// The class's layout attributes at their offsets in each collection's layout data.
    struct _LayoutStruct
    {
        TypeOf_IKBoneOnDeckBBox IKBoneOnDeckBBox;        // +0x000
        TypeOf_distToeTop distToeTop;                    // +0x010
        TypeOf_distToeTip distToeTip;                    // +0x014
        TypeOf_distToeSole distToeSole;                  // +0x018
        TypeOf_distToeSide distToeSide;                  // +0x01C
    };

    static unsigned __int64 ClassKey()
    {
        return 0x26CBB677E20A88E1ull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_feetik");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_feetik");
    }

    physics_feetik(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_feetik(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    ~physics_feetik()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0x121E67E2B4096A41, layout +0x000
    const TypeOf_IKBoneOnDeckBBox &IKBoneOnDeckBBox() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->IKBoneOnDeckBBox;
    }

    // key 0x1058A172BC4EEFC4, layout +0x01C
    const TypeOf_distToeSide &distToeSide() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->distToeSide;
    }

    // key 0x25BDF1629FAFFAED, layout +0x018
    const TypeOf_distToeSole &distToeSole() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->distToeSole;
    }

    // key 0x4B239BD9C3BF1F02, layout +0x014
    const TypeOf_distToeTip &distToeTip() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->distToeTip;
    }

    // key 0x6554426D1747EB20, layout +0x010
    const TypeOf_distToeTop &distToeTop() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->distToeTop;
    }

};

// layout offsets = the vault class definitions (a mismatch here breaks the layout accessors)
static_assert(offsetof(physics_feetik::_LayoutStruct, IKBoneOnDeckBBox) == 0x0, "physics_feetik.IKBoneOnDeckBBox");
static_assert(offsetof(physics_feetik::_LayoutStruct, distToeTop) == 0x10, "physics_feetik.distToeTop");
static_assert(offsetof(physics_feetik::_LayoutStruct, distToeTip) == 0x14, "physics_feetik.distToeTip");
static_assert(offsetof(physics_feetik::_LayoutStruct, distToeSole) == 0x18, "physics_feetik.distToeSole");
static_assert(offsetof(physics_feetik::_LayoutStruct, distToeSide) == 0x1C, "physics_feetik.distToeSide");
static_assert(sizeof(physics_feetik::_LayoutStruct) == 32, "physics_feetik layout size");

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_FEETIK_SK83_H
