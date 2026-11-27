"""Lane F: C++ accessor headers for the vault classes / fields vault_offboard.py adds to Skate 1.

python tools/data/vault_headers.py [OUT]     (also run by `vault_offboard.py headers|all`)

Writes under OUT/sk8generated/dev/generated/attribsys/classes/ (OUT = data/out/vault):
  <class>.h                    every NEW_CLASSES class, in the style of Skate 1's generated headers
                               (packages/sk8generated/.../classes/physics_jump.h, aud_clothing.h):
                               TypeOf_ typedefs, _LayoutStruct (layout fields at their vault offsets,
                               explicit padding, offset static_asserts), ClassKey, operator new/delete,
                               ctor with SetDefaultLayout, layout accessors through GetLayoutPointer,
                               the others through GetAttributePointer(key, index) + DefaultDataArea,
                               arrays with Num_<name>.
  offboard_additions/<class>.inl  accessors to paste into Skate 1's existing class (ADD_FIELDS):
                               non-layout, GetAttributePointer style.
  offboard_vault_types.h       the sk83 attribute types Skate 1 has no C++ type for.
Field names: SkateToolkit attrib_names.txt; unresolved keys become Key_<16 hex digits>.
"""

import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import vault_offboard as O  # noqa: E402

S = O.S

CPP = {
    "EA::Reflection::Float": "float", "EA::Reflection::Int32": "int", "EA::Reflection::UInt32": "unsigned int",
    "EA::Reflection::Bool": "bool", "EA::Reflection::Int8": "signed char", "EA::Reflection::UInt8": "unsigned char",
    "EA::Reflection::Int16": "short", "EA::Reflection::UInt16": "unsigned short", "EA::Reflection::Text": "const char *",
    "rw::math::Vector3": "rw::math::vpu::Vector3", "rw::math::Vector4": "rw::math::vpu::Vector4",
    "Sk8::AudioSurfaceMap_sk83": "Sk8::Audio::sk83::AudioSurfaceMap",
}
# 4-byte enums of sk83 data with no Skate 1 declaration (declared in offboard_vault_types.h)
SK83_ENUMS = ["Iris::AnchorID", "Iris::BlendTypeID", "Iris::CollisionHint", "Iris::CompassNorthID", "Iris::ShotTypeID",
              "Iris::TransitionTimeType", "Sk8::Audio::eEQChain", "Sk8::Audio::eMaterialNicotineType"]
SK83_CONTENT_ENUMS = ["CellPhone_Rings", "DLC_Cartoon_Collisions", "HOM_Set_1", "Skate_Collisions", "Skate_Metal",
                      "sk82_cloth_foley"]


def cpp(t):
    t = O.tname(t)
    return CPP.get(t, t)


def ident(f):
    return f.name if f.name != "%016x" % f.key else "Key_%016X" % f.key


def accessor_keyed(f, t, lines, ind="    "):
    name = ident(f)
    arr = f.max > 1 or (f.flags & 1)
    idx = "unsigned int index" if arr else ""
    lines += [
        "%s// key 0x%016X%s" % (ind, f.key, ", array (max %d)" % f.max if arr else ""),
        "%sconst %s &%s(%s) const" % (ind, t, name, idx),  # t = the TypeOf_ typedef
        "%s{" % ind,
        "%s    const %s *value = static_cast<const %s *>(GetAttributePointer(0x%016Xull, %s));" % (ind, t, t, f.key, "index" if arr else "0"),
        "%s    if (value != NULL)" % ind,
        "%s        return *value;" % ind,
        "%s    return *static_cast<const %s *>(Attrib::DefaultDataArea(sizeof(%s)));" % (ind, t, t),
        "%s}" % ind,
        "",
    ]
    if arr:
        lines += ["%sunsigned int Num_%s() const" % (ind, name), "%s{" % ind,
                  "%s    return Get(0x%016Xull).GetLength();" % (ind, f.key), "%s}" % ind, ""]


def class_header(db, c, rows_note):
    cid = O.H(c)
    v, coff = db.classes[cid]
    hdr = struct.unpack_from(">QIIIIIIHH", v.vlt, coff)
    lsize = hdr[6]
    fields = sorted(db.fields(cid), key=ident)
    lay = sorted([f for f in fields if f.flags & 2], key=lambda f: f.offset)
    guard = "GENERATED_ATTRIBSYS_CLASSES_%s_H" % c.upper()
    L = ["// (c) Electronic Arts. All Rights Reserved.", "",
         "/// \\file",
         "/// Attrib::Gen::%s: generated accessors for the \"%s\" attribute class." % (c, c),
         "///",
         "/// Skate 3 OffBoard port (skate3-offboard-decomp lane F, tools/data/vault_headers.py): the class",
         "/// comes from sk83_na_m's vault (db.big skaterschema.vlt, Dec 2009) and is added to Skate 1's",
         "/// data/db/skater.vlt by tools/data/vault_offboard.py with the sk83 definitions unchanged (layout",
         "/// offsets, sizes, key shift); %s." % rows_note,
         "/// Class key 0x%016X = Attrib::StringHash64(\"%s\"); layout %d bytes, %d fields." % (cid, c, lsize, len(fields)),
         "", "#ifndef " + guard, "#define " + guard, "", "#if defined _MSC_VER", "    #pragma once", "#endif", "",
         '#include <stddef.h>', '#include "attribsys/runtime/attribsys.h"', '#include "rw/math/vpu/vector3.h"', '#include "util/PointGraph.h"', '#include "physics/physdata.h"',
         '#include "generated/attribsys/classes/offboard_vault_types.h"', "",
         "namespace Attrib {", "namespace Gen {", "",
         "class %s : private Attrib::Instance" % c, "{"]
    for f in fields:
        L.append("    typedef %s TypeOf_%s;" % (cpp(f.type), ident(f)))
    L += ["", "public:"]
    if lay:
        L += ["    /// The class's layout attributes at their offsets in each collection's layout data.",
              "    struct _LayoutStruct", "    {"]
        o = 0
        for f in lay:
            if f.offset > o:
                L.append("        unsigned char _pad%03X[0x%X];" % (o, f.offset - o))
            L.append("        TypeOf_%s %s;%s// +0x%03X" % (ident(f), ident(f), " " * max(1, 40 - len(ident(f)) * 2), f.offset))
            o = f.offset + f.size
        if lsize > o:
            L.append("        unsigned char _pad%03X[0x%X];" % (o, lsize - o))
        L += ["    };", ""]
    L += ["    static unsigned __int64 ClassKey()", "    {", "        return 0x%016Xull;" % cid, "    }", "",
          "    static void *operator new(unsigned int bytes)", "    {",
          "        return Attrib::Alloc(bytes, \"Attrib::Gen::%s\");" % c, "    }", "",
          "    static void operator delete(void *ptr, unsigned int bytes)", "    {",
          "        Attrib::Free(ptr, bytes, \"Attrib::Gen::%s\");" % c, "    }", "",
          "    %s(unsigned __int64 collectionKey, unsigned int msgPort)" % c,
          "        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)", "    {"]
    if lay:
        L.append("        SetDefaultLayout(sizeof(_LayoutStruct));")
    L += ["    }", "",
          "    %s(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)" % c,
          "        : Attrib::Instance(collection, msgPort)", "    {"]
    if lay:
        L.append("        SetDefaultLayout(sizeof(_LayoutStruct));")
    L += ["    }", "",
          "    ~%s()" % c, "    {", "    }", "",
          "    const Attrib::Instance &GetBase() const { return *this; }", "",
          "    using Attrib::Instance::GetCollection;", "    using Attrib::Instance::IsValid;",
          "    using Attrib::Instance::Get;", "    using Attrib::Instance::Change;", ""]
    for f in fields:
        t = "TypeOf_%s" % ident(f)
        if f.flags & 2 and not (f.flags & 1):
            L += ["    // key 0x%016X, layout +0x%03X" % (f.key, f.offset),
                  "    const TypeOf_%s &%s() const" % (ident(f), ident(f)), "    {",
                  "        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->%s;" % ident(f), "    }", ""]
        else:
            accessor_keyed(f, t, L)
    L += ["};", ""]
    if lay:
        L += ["// layout offsets = the vault class definitions (a mismatch here breaks the layout accessors)"]
        for f in lay:
            L.append("static_assert(offsetof(%s::_LayoutStruct, %s) == 0x%X, \"%s.%s\");" % (c, ident(f), f.offset, c, ident(f)))
        L.append("static_assert(sizeof(%s::_LayoutStruct) == %d, \"%s layout size\");" % (c, lsize, c))
        L.append("")
    L += ["} // namespace Gen", "} // namespace Attrib", "", "#endif // " + guard, ""]
    return "\n".join(L)


def additions(db, c, names):
    cid = O.H(c)
    L = ["// Skate 3 OffBoard port (lane F): accessors of the fields tools/data/vault_offboard.py adds to",
         "// Skate 1's \"%s\" class (sk83 fields Skate 1 lacks). Paste inside class Attrib::Gen::%s" % (c, c),
         "// (packages/sk8generated/dev/generated/attribsys/classes/%s.h), public section. The fields are" % c,
         "// NOT layout fields in Skate 1 (the layout is unchanged), so every access is a keyed lookup, values",
         "// on the class's root row(s) (the sk83 values; see data/out/vault/manifest.tsv).", ""]
    for nm in names:
        f = O.field_by_name(db, cid, nm)
        L.append("    typedef %s TypeOf_%s;" % (cpp(f.type), ident(f)))
    L.append("")
    for nm in names:
        f = O.field_by_name(db, cid, nm)
        if f.flags & 2:
            L.append("    // sk83: layout field +0x%03X (sk83 code reads the layout directly; the port reads it by key)" % f.offset)
        accessor_keyed(f, "TypeOf_%s" % ident(f), L)
    return "\n".join(L)


TYPES_H = r"""// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Skate 3 attribute types that the OffBoard classes added to Skate 1's vault use and Skate 1 does not
/// declare (skate3-offboard-decomp lane F, tools/data/vault_headers.py). Sizes = the sk83 vault type
/// table (also written into Skate 1's vault type table by vault_offboard.py).

#ifndef GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_VAULT_TYPES_H
#define GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_VAULT_TYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

// sk83 audio content enumerations (generated from the sk83 audio project: bank / splice indices; the
// values only mean something with the sk83 audio banks). 4 bytes each.
typedef int CellPhone_Rings;
typedef int DLC_Cartoon_Collisions;
typedef int HOM_Set_1;
typedef int Skate_Collisions;
typedef int Skate_Metal;
typedef int sk82_cloth_foley;

namespace Iris {
// sk83 camera (camera_shots) enums, 4 bytes; values as stored in the vault.
typedef int AnchorID;
typedef int BlendTypeID;
typedef int CollisionHint;
typedef int CompassNorthID;
typedef int ShotTypeID;
typedef int TransitionTimeType;
} // namespace Iris

namespace Sk8 {
namespace Audio {
typedef int eEQChain;               // 4 bytes
typedef int eMaterialNicotineType;  // 4 bytes

/// aud_general hom_*_priority_tuning (8 bytes; two 32-bit words, meaning not decoded).
struct tHOMPriority
{
    int mValue[2];
};

namespace Splices {
/// aud_general Grass_Splice_Tuning[] element (0x20): splice index + the aud_cluster row that tunes
/// its filters (sk83 GetSpliceTuningKey reads +0x00 and the collection key at +0x10).
struct tCollisionSpliceAttribute
{
    int mSpliceIndex;               // +0x00
    unsigned int mPad;              // +0x04
    Attrib::RefSpec mTuning;        // +0x08 class aud_cluster, collection, run-time pointer
};
/// aud_general Metal_Splice_Tuning[] element: same layout.
struct tMetalSpliceAttribute
{
    int mSpliceIndex;
    unsigned int mPad;
    Attrib::RefSpec mTuning;
};
} // namespace Splices

namespace sk83 {
/// sk83 Sk8::AudioSurfaceMap (72 bytes; Skate 1's type of that name is 40). Vault type name
/// "Sk8::AudioSurfaceMap_sk83". Layout not decoded (no row the port carries sets it).
struct AudioSurfaceMap
{
    unsigned int mWords[18];
};
} // namespace sk83
} // namespace Audio
} // namespace Sk8

#endif // GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_VAULT_TYPES_H
"""


def main(out=O.OUT):
    db = O.load_sk1(os.path.join(out, "skater.vlt"), os.path.join(out, "skater.bin"))
    base = os.path.join(out, "sk8generated", "dev", "generated", "attribsys", "classes")
    os.makedirs(os.path.join(base, "offboard_additions"), exist_ok=True)
    n = 0
    for c, rows in S.NEW_CLASSES.items():
        note = "rows: all of sk83's" if rows is None else "rows: %s (+ their ancestors)" % ", ".join(rows)
        open(os.path.join(base, c + ".h"), "w", encoding="utf-8", newline="\n").write(class_header(db, c, note))
        n += 1
    for c, names in S.ADD_FIELDS.items():
        open(os.path.join(base, "offboard_additions", c + ".inl"), "w", encoding="utf-8", newline="\n").write(
            additions(db, c, names))
        n += 1
    open(os.path.join(base, "offboard_vault_types.h"), "w", encoding="utf-8", newline="\n").write(TYPES_H)
    print("wrote %d headers under %s" % (n + 1, base))


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else O.OUT)
