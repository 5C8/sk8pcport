// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_material: generated accessors for the "aud_material" attribute class.
///
/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's
/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,
/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); rows: all of sk83's.
/// Class key 0xD40CB4C0FFE45676 = Attrib::StringHash64("aud_material"); layout 128 bytes, 39 fields.

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_AUD_MATERIAL_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_AUD_MATERIAL_H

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

class aud_material : private Attrib::Instance
{
    typedef bool TypeOf_Add_In_Walk;
    typedef bool TypeOf_Add_To_Land;
    typedef int TypeOf_DMOPitch;
    typedef Attrib::RefSpec TypeOf_DMO_Intensity_Mapping;
    typedef Attrib::RefSpec TypeOf_DMO_Volume_Mapping;
    typedef Skate_Collisions TypeOf_Grab_Off;
    typedef int TypeOf_Grab_Volume;
    typedef HOM_Set_1 TypeOf_HOM_Hard_L1;
    typedef HOM_Set_1 TypeOf_HOM_Hard_L3;
    typedef HOM_Set_1 TypeOf_HOM_L4;
    typedef HOM_Set_1 TypeOf_HOM_Medium_L1;
    typedef HOM_Set_1 TypeOf_HOM_Medium_L3;
    typedef HOM_Set_1 TypeOf_HOM_Soft_L1;
    typedef HOM_Set_1 TypeOf_HOM_Soft_L3;
    typedef Skate_Collisions TypeOf_Hard_L1;
    typedef Skate_Collisions TypeOf_Hard_L3;
    typedef Attrib::RefSpec TypeOf_Intensity_Mapping;
    typedef DLC_Cartoon_Collisions TypeOf_Key_B15007D53511CC46;
    typedef Skate_Collisions TypeOf_L4;
    typedef Skate_Collisions TypeOf_Medium_L1;
    typedef Skate_Collisions TypeOf_Medium_L3;
    typedef Skate_Metal TypeOf_Metal_Grab_Off;
    typedef Skate_Metal TypeOf_Metal_Hard_L1;
    typedef Skate_Metal TypeOf_Metal_Hard_L3;
    typedef Skate_Metal TypeOf_Metal_L4;
    typedef Skate_Metal TypeOf_Metal_Medium_L1;
    typedef Skate_Metal TypeOf_Metal_Medium_L3;
    typedef Skate_Metal TypeOf_Metal_Soft_L1;
    typedef Skate_Metal TypeOf_Metal_Soft_L3;
    typedef Sk8::Audio::eMaterialNicotineType TypeOf_Nicotine_Type;
    typedef int TypeOf_Off_Volume;
    typedef int TypeOf_Pitch;
    typedef Skate_Collisions TypeOf_Soft_L1;
    typedef Skate_Collisions TypeOf_Soft_L3;
    typedef bool TypeOf_UseDMOMappings;
    typedef bool TypeOf_UseDMOPitch;
    typedef int TypeOf_Volume;
    typedef Attrib::RefSpec TypeOf_Volume_Mapping;
    typedef int TypeOf_Walk_Volume;

public:
    /// The class's layout attributes at their offsets in each collection's layout data.
    struct _LayoutStruct
    {
        TypeOf_Volume_Mapping Volume_Mapping;            // +0x000
        TypeOf_Intensity_Mapping Intensity_Mapping;      // +0x018
        TypeOf_Walk_Volume Walk_Volume;                  // +0x030
        TypeOf_Volume Volume;                            // +0x034
        TypeOf_UseDMOPitch UseDMOPitch;                  // +0x038
        TypeOf_UseDMOMappings UseDMOMappings;            // +0x039
        unsigned char _pad03A[0x2];
        TypeOf_Soft_L3 Soft_L3;                          // +0x03C
        TypeOf_Soft_L1 Soft_L1;                          // +0x040
        TypeOf_Pitch Pitch;                              // +0x044
        TypeOf_Nicotine_Type Nicotine_Type;              // +0x048
        TypeOf_Metal_Soft_L3 Metal_Soft_L3;              // +0x04C
        TypeOf_Metal_Soft_L1 Metal_Soft_L1;              // +0x050
        TypeOf_Metal_Medium_L3 Metal_Medium_L3;          // +0x054
        TypeOf_Metal_Medium_L1 Metal_Medium_L1;          // +0x058
        TypeOf_Metal_L4 Metal_L4;                        // +0x05C
        TypeOf_Metal_Hard_L3 Metal_Hard_L3;              // +0x060
        TypeOf_Metal_Hard_L1 Metal_Hard_L1;              // +0x064
        TypeOf_Medium_L3 Medium_L3;                      // +0x068
        TypeOf_Medium_L1 Medium_L1;                      // +0x06C
        TypeOf_L4 L4;                                    // +0x070
        TypeOf_Hard_L3 Hard_L3;                          // +0x074
        TypeOf_Hard_L1 Hard_L1;                          // +0x078
        TypeOf_Add_To_Land Add_To_Land;                  // +0x07C
        TypeOf_Add_In_Walk Add_In_Walk;                  // +0x07D
        unsigned char _pad07E[0x2];
    };

    static unsigned __int64 ClassKey()
    {
        return 0xD40CB4C0FFE45676ull;
    }

    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_material");
    }

    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_material");
    }

    aud_material(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    aud_material(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    ~aud_material()
    {
    }

    const Attrib::Instance &GetBase() const { return *this; }

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::Get;
    using Attrib::Instance::Change;

    // key 0xB1CF62EA632CF13F, layout +0x07D
    const TypeOf_Add_In_Walk &Add_In_Walk() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Add_In_Walk;
    }

    // key 0x1EBF9D2EB0DD56BA, layout +0x07C
    const TypeOf_Add_To_Land &Add_To_Land() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Add_To_Land;
    }

    // key 0x3A3DD47E8DAFE796
    const TypeOf_DMOPitch &DMOPitch() const
    {
        const TypeOf_DMOPitch *value = static_cast<const TypeOf_DMOPitch *>(GetAttributePointer(0x3A3DD47E8DAFE796ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DMOPitch *>(Attrib::DefaultDataArea(sizeof(TypeOf_DMOPitch)));
    }

    // key 0xF64F891C312EFD5E
    const TypeOf_DMO_Intensity_Mapping &DMO_Intensity_Mapping() const
    {
        const TypeOf_DMO_Intensity_Mapping *value = static_cast<const TypeOf_DMO_Intensity_Mapping *>(GetAttributePointer(0xF64F891C312EFD5Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DMO_Intensity_Mapping *>(Attrib::DefaultDataArea(sizeof(TypeOf_DMO_Intensity_Mapping)));
    }

    // key 0xE007F3FC90E887D0
    const TypeOf_DMO_Volume_Mapping &DMO_Volume_Mapping() const
    {
        const TypeOf_DMO_Volume_Mapping *value = static_cast<const TypeOf_DMO_Volume_Mapping *>(GetAttributePointer(0xE007F3FC90E887D0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DMO_Volume_Mapping *>(Attrib::DefaultDataArea(sizeof(TypeOf_DMO_Volume_Mapping)));
    }

    // key 0x897F422F517DB598
    const TypeOf_Grab_Off &Grab_Off() const
    {
        const TypeOf_Grab_Off *value = static_cast<const TypeOf_Grab_Off *>(GetAttributePointer(0x897F422F517DB598ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Grab_Off *>(Attrib::DefaultDataArea(sizeof(TypeOf_Grab_Off)));
    }

    // key 0x9149686ADC031389
    const TypeOf_Grab_Volume &Grab_Volume() const
    {
        const TypeOf_Grab_Volume *value = static_cast<const TypeOf_Grab_Volume *>(GetAttributePointer(0x9149686ADC031389ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Grab_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Grab_Volume)));
    }

    // key 0x79BDE00B04DF51B9
    const TypeOf_HOM_Hard_L1 &HOM_Hard_L1() const
    {
        const TypeOf_HOM_Hard_L1 *value = static_cast<const TypeOf_HOM_Hard_L1 *>(GetAttributePointer(0x79BDE00B04DF51B9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HOM_Hard_L1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_HOM_Hard_L1)));
    }

    // key 0x53311C6761F135A1
    const TypeOf_HOM_Hard_L3 &HOM_Hard_L3() const
    {
        const TypeOf_HOM_Hard_L3 *value = static_cast<const TypeOf_HOM_Hard_L3 *>(GetAttributePointer(0x53311C6761F135A1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HOM_Hard_L3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_HOM_Hard_L3)));
    }

    // key 0x3EA2579C2F3BB23B
    const TypeOf_HOM_L4 &HOM_L4() const
    {
        const TypeOf_HOM_L4 *value = static_cast<const TypeOf_HOM_L4 *>(GetAttributePointer(0x3EA2579C2F3BB23Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HOM_L4 *>(Attrib::DefaultDataArea(sizeof(TypeOf_HOM_L4)));
    }

    // key 0x2A2830137430BB02
    const TypeOf_HOM_Medium_L1 &HOM_Medium_L1() const
    {
        const TypeOf_HOM_Medium_L1 *value = static_cast<const TypeOf_HOM_Medium_L1 *>(GetAttributePointer(0x2A2830137430BB02ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HOM_Medium_L1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_HOM_Medium_L1)));
    }

    // key 0x3FCBE0407F833721
    const TypeOf_HOM_Medium_L3 &HOM_Medium_L3() const
    {
        const TypeOf_HOM_Medium_L3 *value = static_cast<const TypeOf_HOM_Medium_L3 *>(GetAttributePointer(0x3FCBE0407F833721ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HOM_Medium_L3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_HOM_Medium_L3)));
    }

    // key 0x137C683BFB506ECA
    const TypeOf_HOM_Soft_L1 &HOM_Soft_L1() const
    {
        const TypeOf_HOM_Soft_L1 *value = static_cast<const TypeOf_HOM_Soft_L1 *>(GetAttributePointer(0x137C683BFB506ECAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HOM_Soft_L1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_HOM_Soft_L1)));
    }

    // key 0x5432B35224E4B1C1
    const TypeOf_HOM_Soft_L3 &HOM_Soft_L3() const
    {
        const TypeOf_HOM_Soft_L3 *value = static_cast<const TypeOf_HOM_Soft_L3 *>(GetAttributePointer(0x5432B35224E4B1C1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HOM_Soft_L3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_HOM_Soft_L3)));
    }

    // key 0xBCD5E888294F7B15, layout +0x078
    const TypeOf_Hard_L1 &Hard_L1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Hard_L1;
    }

    // key 0xC676C87F862C0490, layout +0x074
    const TypeOf_Hard_L3 &Hard_L3() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Hard_L3;
    }

    // key 0xE228508FE0F53970, layout +0x018
    const TypeOf_Intensity_Mapping &Intensity_Mapping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Intensity_Mapping;
    }

    // key 0xB15007D53511CC46
    const TypeOf_Key_B15007D53511CC46 &Key_B15007D53511CC46() const
    {
        const TypeOf_Key_B15007D53511CC46 *value = static_cast<const TypeOf_Key_B15007D53511CC46 *>(GetAttributePointer(0xB15007D53511CC46ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Key_B15007D53511CC46 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Key_B15007D53511CC46)));
    }

    // key 0x9203DF6FD029B377, layout +0x070
    const TypeOf_L4 &L4() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->L4;
    }

    // key 0x9ABFC64574AB2F9F, layout +0x06C
    const TypeOf_Medium_L1 &Medium_L1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Medium_L1;
    }

    // key 0xA3ADCA7B19287B5D, layout +0x068
    const TypeOf_Medium_L3 &Medium_L3() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Medium_L3;
    }

    // key 0xCD4584FACA7BD43C
    const TypeOf_Metal_Grab_Off &Metal_Grab_Off() const
    {
        const TypeOf_Metal_Grab_Off *value = static_cast<const TypeOf_Metal_Grab_Off *>(GetAttributePointer(0xCD4584FACA7BD43Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Metal_Grab_Off *>(Attrib::DefaultDataArea(sizeof(TypeOf_Metal_Grab_Off)));
    }

    // key 0x79DD0E6659793D0E, layout +0x064
    const TypeOf_Metal_Hard_L1 &Metal_Hard_L1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Metal_Hard_L1;
    }

    // key 0x50796F92F3DE449B, layout +0x060
    const TypeOf_Metal_Hard_L3 &Metal_Hard_L3() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Metal_Hard_L3;
    }

    // key 0xF54277A83E0170FD, layout +0x05C
    const TypeOf_Metal_L4 &Metal_L4() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Metal_L4;
    }

    // key 0x595537EBA0196BE7, layout +0x058
    const TypeOf_Metal_Medium_L1 &Metal_Medium_L1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Metal_Medium_L1;
    }

    // key 0x1411108A7E9CC74A, layout +0x054
    const TypeOf_Metal_Medium_L3 &Metal_Medium_L3() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Metal_Medium_L3;
    }

    // key 0x66A95889604DED36, layout +0x050
    const TypeOf_Metal_Soft_L1 &Metal_Soft_L1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Metal_Soft_L1;
    }

    // key 0xB722B88FE44B046E, layout +0x04C
    const TypeOf_Metal_Soft_L3 &Metal_Soft_L3() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Metal_Soft_L3;
    }

    // key 0xD5EF686287A57AFE, layout +0x048
    const TypeOf_Nicotine_Type &Nicotine_Type() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Nicotine_Type;
    }

    // key 0x397202D0AA482601
    const TypeOf_Off_Volume &Off_Volume() const
    {
        const TypeOf_Off_Volume *value = static_cast<const TypeOf_Off_Volume *>(GetAttributePointer(0x397202D0AA482601ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Off_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Off_Volume)));
    }

    // key 0xC090F2C1F048F17B, layout +0x044
    const TypeOf_Pitch &Pitch() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Pitch;
    }

    // key 0xBFABF634D2B1E45A, layout +0x040
    const TypeOf_Soft_L1 &Soft_L1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Soft_L1;
    }

    // key 0xEF9BD81F9CFF725F, layout +0x03C
    const TypeOf_Soft_L3 &Soft_L3() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Soft_L3;
    }

    // key 0xAA24BEE814DA6B9A, layout +0x039
    const TypeOf_UseDMOMappings &UseDMOMappings() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->UseDMOMappings;
    }

    // key 0x57E3031C18C769A1, layout +0x038
    const TypeOf_UseDMOPitch &UseDMOPitch() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->UseDMOPitch;
    }

    // key 0x875BA75341DC8391, layout +0x034
    const TypeOf_Volume &Volume() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Volume;
    }

    // key 0x82B1451A90152514, layout +0x000
    const TypeOf_Volume_Mapping &Volume_Mapping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Volume_Mapping;
    }

    // key 0x37320DF00471F91A, layout +0x030
    const TypeOf_Walk_Volume &Walk_Volume() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Walk_Volume;
    }

};

// layout offsets = the vault class definitions (a mismatch here breaks the layout accessors)
static_assert(offsetof(aud_material::_LayoutStruct, Volume_Mapping) == 0x0, "aud_material.Volume_Mapping");
static_assert(offsetof(aud_material::_LayoutStruct, Intensity_Mapping) == 0x18, "aud_material.Intensity_Mapping");
static_assert(offsetof(aud_material::_LayoutStruct, Walk_Volume) == 0x30, "aud_material.Walk_Volume");
static_assert(offsetof(aud_material::_LayoutStruct, Volume) == 0x34, "aud_material.Volume");
static_assert(offsetof(aud_material::_LayoutStruct, UseDMOPitch) == 0x38, "aud_material.UseDMOPitch");
static_assert(offsetof(aud_material::_LayoutStruct, UseDMOMappings) == 0x39, "aud_material.UseDMOMappings");
static_assert(offsetof(aud_material::_LayoutStruct, Soft_L3) == 0x3C, "aud_material.Soft_L3");
static_assert(offsetof(aud_material::_LayoutStruct, Soft_L1) == 0x40, "aud_material.Soft_L1");
static_assert(offsetof(aud_material::_LayoutStruct, Pitch) == 0x44, "aud_material.Pitch");
static_assert(offsetof(aud_material::_LayoutStruct, Nicotine_Type) == 0x48, "aud_material.Nicotine_Type");
static_assert(offsetof(aud_material::_LayoutStruct, Metal_Soft_L3) == 0x4C, "aud_material.Metal_Soft_L3");
static_assert(offsetof(aud_material::_LayoutStruct, Metal_Soft_L1) == 0x50, "aud_material.Metal_Soft_L1");
static_assert(offsetof(aud_material::_LayoutStruct, Metal_Medium_L3) == 0x54, "aud_material.Metal_Medium_L3");
static_assert(offsetof(aud_material::_LayoutStruct, Metal_Medium_L1) == 0x58, "aud_material.Metal_Medium_L1");
static_assert(offsetof(aud_material::_LayoutStruct, Metal_L4) == 0x5C, "aud_material.Metal_L4");
static_assert(offsetof(aud_material::_LayoutStruct, Metal_Hard_L3) == 0x60, "aud_material.Metal_Hard_L3");
static_assert(offsetof(aud_material::_LayoutStruct, Metal_Hard_L1) == 0x64, "aud_material.Metal_Hard_L1");
static_assert(offsetof(aud_material::_LayoutStruct, Medium_L3) == 0x68, "aud_material.Medium_L3");
static_assert(offsetof(aud_material::_LayoutStruct, Medium_L1) == 0x6C, "aud_material.Medium_L1");
static_assert(offsetof(aud_material::_LayoutStruct, L4) == 0x70, "aud_material.L4");
static_assert(offsetof(aud_material::_LayoutStruct, Hard_L3) == 0x74, "aud_material.Hard_L3");
static_assert(offsetof(aud_material::_LayoutStruct, Hard_L1) == 0x78, "aud_material.Hard_L1");
static_assert(offsetof(aud_material::_LayoutStruct, Add_To_Land) == 0x7C, "aud_material.Add_To_Land");
static_assert(offsetof(aud_material::_LayoutStruct, Add_In_Walk) == 0x7D, "aud_material.Add_In_Walk");
static_assert(sizeof(aud_material::_LayoutStruct) == 128, "aud_material layout size");

} // namespace Gen
} // namespace Attrib

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_AUD_MATERIAL_H
