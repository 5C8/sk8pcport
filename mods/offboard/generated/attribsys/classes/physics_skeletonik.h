// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_skeletonik: generated accessors for the "physics_skeletonik" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: all of sk83's.
/// Class key 0xC8BE3349F2BD493E = Attrib::StringHash64("physics_skeletonik"); layout 96 bytes, 8 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKELETONIK_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKELETONIK_H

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

class physics_skeletonik : private Attrib::Instance
{
    typedef float TypeOf_FeetIKMaxBlendDelta;
    typedef float TypeOf_FeetIKMaxBlendDeltaOut;
    typedef rw::math::vpu::Vector3 TypeOf_FootOnDeckPadding;
    typedef rw::math::vpu::Vector3 TypeOf_IKBoneOnDeckBBox;
    typedef rw::math::vpu::Vector3 TypeOf_IKOffPadding;
    typedef rw::math::vpu::Vector3 TypeOf_IKOnPadding;
    typedef rw::math::vpu::Vector3 TypeOf_PostIKPadding;
    typedef float TypeOf_WipeoutFeetOffset;

public:
    /// The class's layout attributes at their offsets in each collection's layout data.
    struct _LayoutStruct
    {
        TypeOf_PostIKPadding PostIKPadding;              // +0x000
        TypeOf_IKOnPadding IKOnPadding;                  // +0x010
        TypeOf_IKOffPadding IKOffPadding;                // +0x020
        TypeOf_IKBoneOnDeckBBox IKBoneOnDeckBBox;        // +0x030
        TypeOf_FootOnDeckPadding FootOnDeckPadding;      // +0x040
        TypeOf_WipeoutFeetOffset WipeoutFeetOffset;      // +0x050
        TypeOf_FeetIKMaxBlendDeltaOut FeetIKMaxBlendDeltaOut; // +0x054
        TypeOf_FeetIKMaxBlendDelta FeetIKMaxBlendDelta;  // +0x058
        unsigned char _pad05C[0x4];
    };

    static unsigned __int64 ClassKey()
    {
        return 0xC8BE3349F2BD493Eull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_skeletonik");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_skeletonik");
    }

    physics_skeletonik(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_skeletonik(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    ~physics_skeletonik()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0x39FA8C07E8356284, layout +0x058
    const TypeOf_FeetIKMaxBlendDelta &FeetIKMaxBlendDelta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FeetIKMaxBlendDelta;
    }

    // key 0x094ACE5DE06851FC, layout +0x054
    const TypeOf_FeetIKMaxBlendDeltaOut &FeetIKMaxBlendDeltaOut() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FeetIKMaxBlendDeltaOut;
    }

    // key 0x77DD00C18946C6CF, layout +0x040
    const TypeOf_FootOnDeckPadding &FootOnDeckPadding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FootOnDeckPadding;
    }

    // key 0x121E67E2B4096A41, layout +0x030
    const TypeOf_IKBoneOnDeckBBox &IKBoneOnDeckBBox() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->IKBoneOnDeckBBox;
    }

    // key 0x7CE328814F9309AE, layout +0x020
    const TypeOf_IKOffPadding &IKOffPadding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->IKOffPadding;
    }

    // key 0xAA378F2EBF7AA313, layout +0x010
    const TypeOf_IKOnPadding &IKOnPadding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->IKOnPadding;
    }

    // key 0x693453CDB831119B, layout +0x000
    const TypeOf_PostIKPadding &PostIKPadding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PostIKPadding;
    }

    // key 0x54C356704AFA0A9A, layout +0x050
    const TypeOf_WipeoutFeetOffset &WipeoutFeetOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WipeoutFeetOffset;
    }

};

// layout offsets = the vault class definitions (a mismatch here breaks the layout accessors)
static_assert(offsetof(physics_skeletonik::_LayoutStruct, PostIKPadding) == 0x0, "physics_skeletonik.PostIKPadding");
static_assert(offsetof(physics_skeletonik::_LayoutStruct, IKOnPadding) == 0x10, "physics_skeletonik.IKOnPadding");
static_assert(offsetof(physics_skeletonik::_LayoutStruct, IKOffPadding) == 0x20, "physics_skeletonik.IKOffPadding");
static_assert(offsetof(physics_skeletonik::_LayoutStruct, IKBoneOnDeckBBox) == 0x30, "physics_skeletonik.IKBoneOnDeckBBox");
static_assert(offsetof(physics_skeletonik::_LayoutStruct, FootOnDeckPadding) == 0x40, "physics_skeletonik.FootOnDeckPadding");
static_assert(offsetof(physics_skeletonik::_LayoutStruct, WipeoutFeetOffset) == 0x50, "physics_skeletonik.WipeoutFeetOffset");
static_assert(offsetof(physics_skeletonik::_LayoutStruct, FeetIKMaxBlendDeltaOut) == 0x54, "physics_skeletonik.FeetIKMaxBlendDeltaOut");
static_assert(offsetof(physics_skeletonik::_LayoutStruct, FeetIKMaxBlendDelta) == 0x58, "physics_skeletonik.FeetIKMaxBlendDelta");
static_assert(sizeof(physics_skeletonik::_LayoutStruct) == 96, "physics_skeletonik layout size");

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SKELETONIK_H
