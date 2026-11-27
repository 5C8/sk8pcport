// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_cluster: generated accessors for the "aud_cluster" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: all of sk83's.
/// Class key 0x370AF2704BFA6866 = Attrib::StringHash64("aud_cluster"); layout 24 bytes, 6 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_AUD_CLUSTER_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_AUD_CLUSTER_H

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

class aud_cluster : private Attrib::Instance
{
    typedef float TypeOf_high_pass_freq;
    typedef float TypeOf_low_pass_freq;
    typedef float TypeOf_notch_freq;
    typedef float TypeOf_notch_gain;
    typedef float TypeOf_notch_q;
    typedef float TypeOf_volume_factor;

public:
    /// The class's layout attributes at their offsets in each collection's layout data.
    struct _LayoutStruct
    {
        TypeOf_volume_factor volume_factor;              // +0x000
        TypeOf_notch_q notch_q;                          // +0x004
        TypeOf_notch_gain notch_gain;                    // +0x008
        TypeOf_notch_freq notch_freq;                    // +0x00C
        TypeOf_low_pass_freq low_pass_freq;              // +0x010
        TypeOf_high_pass_freq high_pass_freq;            // +0x014
    };

    static unsigned __int64 ClassKey()
    {
        return 0x370AF2704BFA6866ull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_cluster");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_cluster");
    }

    aud_cluster(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    aud_cluster(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    ~aud_cluster()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0x4E0F00838F472B4A, layout +0x014
    const TypeOf_high_pass_freq &high_pass_freq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->high_pass_freq;
    }

    // key 0x79D8AB26EA217567, layout +0x010
    const TypeOf_low_pass_freq &low_pass_freq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->low_pass_freq;
    }

    // key 0x805ABC23217FAC46, layout +0x00C
    const TypeOf_notch_freq &notch_freq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->notch_freq;
    }

    // key 0x7D3294EC1C443CBD, layout +0x008
    const TypeOf_notch_gain &notch_gain() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->notch_gain;
    }

    // key 0xDE9BF5C10AB2C866, layout +0x004
    const TypeOf_notch_q &notch_q() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->notch_q;
    }

    // key 0x411D1D4CE3AFA346, layout +0x000
    const TypeOf_volume_factor &volume_factor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->volume_factor;
    }

};

// layout offsets = the vault class definitions (a mismatch here breaks the layout accessors)
static_assert(offsetof(aud_cluster::_LayoutStruct, volume_factor) == 0x0, "aud_cluster.volume_factor");
static_assert(offsetof(aud_cluster::_LayoutStruct, notch_q) == 0x4, "aud_cluster.notch_q");
static_assert(offsetof(aud_cluster::_LayoutStruct, notch_gain) == 0x8, "aud_cluster.notch_gain");
static_assert(offsetof(aud_cluster::_LayoutStruct, notch_freq) == 0xC, "aud_cluster.notch_freq");
static_assert(offsetof(aud_cluster::_LayoutStruct, low_pass_freq) == 0x10, "aud_cluster.low_pass_freq");
static_assert(offsetof(aud_cluster::_LayoutStruct, high_pass_freq) == 0x14, "aud_cluster.high_pass_freq");
static_assert(sizeof(aud_cluster::_LayoutStruct) == 24, "aud_cluster layout size");

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_AUD_CLUSTER_H
