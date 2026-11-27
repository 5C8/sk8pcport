// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::offboard_ext_aud_clothing: generated accessors for the "offboard_ext_aud_clothing" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the sk83 fields Skate 1's "aud_clothing"
/// class lacks, as the mod class "offboard_ext_aud_clothing" in data/db/offboard.vlt (skater.vlt stays Skate 1's). Same
/// collection keys and parents as Skate 1's aud_clothing rows: construct it with the key you would give
/// Attrib::Gen::aud_clothing. Values sit on the root rows (sk83 row of the same name, else sk83 default).
/// Class key 0x17B8A03286BA4601 = Attrib::StringHash64("offboard_ext_aud_clothing"); layout 0 bytes, 10 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_AUD_CLOTHING_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_AUD_CLOTHING_H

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

class offboard_ext_aud_clothing : private Attrib::Instance
{
    typedef sk82_cloth_foley TypeOf_Key_200AB82413E0FF3D;
    typedef sk82_cloth_foley TypeOf_Key_616CE02AA10D596F;
    typedef sk82_cloth_foley TypeOf_Key_65E8997F265A4191;
    typedef sk82_cloth_foley TypeOf_Key_6FD273157742AC4B;
    typedef sk82_cloth_foley TypeOf_Key_76DE6529A45AC896;
    typedef sk82_cloth_foley TypeOf_Key_8AA9F40C9CEABCA6;
    typedef sk82_cloth_foley TypeOf_Key_9913D205D51E5F24;
    typedef sk82_cloth_foley TypeOf_Key_A3A1BB4E3ACD6927;
    typedef sk82_cloth_foley TypeOf_Key_F0F46BA2D527E511;
    typedef sk82_cloth_foley TypeOf_Key_FCBAFB90598F3B83;

public:
    static unsigned __int64 ClassKey()
    {
        return 0x17B8A03286BA4601ull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::offboard_ext_aud_clothing");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::offboard_ext_aud_clothing");
    }

    offboard_ext_aud_clothing(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    offboard_ext_aud_clothing(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    ~offboard_ext_aud_clothing()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0x200AB82413E0FF3D
    const TypeOf_Key_200AB82413E0FF3D &Key_200AB82413E0FF3D() const
    {
        const TypeOf_Key_200AB82413E0FF3D *value = static_cast<const TypeOf_Key_200AB82413E0FF3D *>(GetAttributePointer(0x200AB82413E0FF3Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_200AB82413E0FF3D *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_200AB82413E0FF3D)));
    }

    // key 0x616CE02AA10D596F
    const TypeOf_Key_616CE02AA10D596F &Key_616CE02AA10D596F() const
    {
        const TypeOf_Key_616CE02AA10D596F *value = static_cast<const TypeOf_Key_616CE02AA10D596F *>(GetAttributePointer(0x616CE02AA10D596Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_616CE02AA10D596F *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_616CE02AA10D596F)));
    }

    // key 0x65E8997F265A4191
    const TypeOf_Key_65E8997F265A4191 &Key_65E8997F265A4191() const
    {
        const TypeOf_Key_65E8997F265A4191 *value = static_cast<const TypeOf_Key_65E8997F265A4191 *>(GetAttributePointer(0x65E8997F265A4191ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_65E8997F265A4191 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_65E8997F265A4191)));
    }

    // key 0x6FD273157742AC4B
    const TypeOf_Key_6FD273157742AC4B &Key_6FD273157742AC4B() const
    {
        const TypeOf_Key_6FD273157742AC4B *value = static_cast<const TypeOf_Key_6FD273157742AC4B *>(GetAttributePointer(0x6FD273157742AC4Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_6FD273157742AC4B *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_6FD273157742AC4B)));
    }

    // key 0x76DE6529A45AC896
    const TypeOf_Key_76DE6529A45AC896 &Key_76DE6529A45AC896() const
    {
        const TypeOf_Key_76DE6529A45AC896 *value = static_cast<const TypeOf_Key_76DE6529A45AC896 *>(GetAttributePointer(0x76DE6529A45AC896ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_76DE6529A45AC896 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_76DE6529A45AC896)));
    }

    // key 0x8AA9F40C9CEABCA6
    const TypeOf_Key_8AA9F40C9CEABCA6 &Key_8AA9F40C9CEABCA6() const
    {
        const TypeOf_Key_8AA9F40C9CEABCA6 *value = static_cast<const TypeOf_Key_8AA9F40C9CEABCA6 *>(GetAttributePointer(0x8AA9F40C9CEABCA6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_8AA9F40C9CEABCA6 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_8AA9F40C9CEABCA6)));
    }

    // key 0x9913D205D51E5F24
    const TypeOf_Key_9913D205D51E5F24 &Key_9913D205D51E5F24() const
    {
        const TypeOf_Key_9913D205D51E5F24 *value = static_cast<const TypeOf_Key_9913D205D51E5F24 *>(GetAttributePointer(0x9913D205D51E5F24ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_9913D205D51E5F24 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_9913D205D51E5F24)));
    }

    // key 0xA3A1BB4E3ACD6927
    const TypeOf_Key_A3A1BB4E3ACD6927 &Key_A3A1BB4E3ACD6927() const
    {
        const TypeOf_Key_A3A1BB4E3ACD6927 *value = static_cast<const TypeOf_Key_A3A1BB4E3ACD6927 *>(GetAttributePointer(0xA3A1BB4E3ACD6927ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_A3A1BB4E3ACD6927 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_A3A1BB4E3ACD6927)));
    }

    // key 0xF0F46BA2D527E511
    const TypeOf_Key_F0F46BA2D527E511 &Key_F0F46BA2D527E511() const
    {
        const TypeOf_Key_F0F46BA2D527E511 *value = static_cast<const TypeOf_Key_F0F46BA2D527E511 *>(GetAttributePointer(0xF0F46BA2D527E511ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_F0F46BA2D527E511 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_F0F46BA2D527E511)));
    }

    // key 0xFCBAFB90598F3B83
    const TypeOf_Key_FCBAFB90598F3B83 &Key_FCBAFB90598F3B83() const
    {
        const TypeOf_Key_FCBAFB90598F3B83 *value = static_cast<const TypeOf_Key_FCBAFB90598F3B83 *>(GetAttributePointer(0xFCBAFB90598F3B83ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_FCBAFB90598F3B83 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_FCBAFB90598F3B83)));
    }

};

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_EXT_AUD_CLOTHING_H
