// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attribute system internals the generated attribute classes build on: arrays, classes and their
/// collection tables, attribute hash tables and nodes, database load records, export policies and
/// the type handlers of the structured attribute types.

#ifndef GENERATED_ATTRIBSYS_CODEGEN_H
#define GENERATED_ATTRIBSYS_CODEGEN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "attribsys/runtime/vechashmap.h"
// AttribSys internals the generator had put here (Array, Node, HashMap, ClassPrivate, the load
// records ...): moved to their AttribSys headers.
#include "attribsys/runtime/common/attribhashmap.h"
#include "attribsys/runtime/common/attribprivate.h"
// EDecodeResult (generator: here) is AttribSys live link's.
#include "attribsys/runtime/attriblivelink.h"

namespace Attrib {

class ClassPrivate;
class Collection;
class Definition;
class HashMapTablePolicy;
class IExportPolicy;
class Node;
class TypeDesc;
class Vault;

/// Type handler (retain, clone, clean and release of a value) of Attrib::RefSpec attributes.
class Attrib_RefSpec_TypeHandler : public ITypeHandler
{
public:
    static unsigned __int64 TypeID();

    virtual void *Retain(void *obj);

    virtual void *Clone(void *obj);

    virtual void Clean(void *obj);

    virtual void Release(void *obj);
};

/// Static data of a class built into the executable (key, data, size), found by GetStatic.
struct ClassStaticDesc
{
    unsigned __int64 mKey;
    void *mStruct;
    unsigned int mSize;

    static const ClassStaticDesc *GetTable(unsigned int &count);

    static const ClassStaticDesc *GetStatic(unsigned __int64 classKey);
};

/// Type handler of Sk8::Audio::ANSpeechRefSpec attributes.
class Sk8_Audio_ANSpeechRefSpec_TypeHandler : public ITypeHandler
{
public:
    static unsigned __int64 TypeID();

    virtual void *Retain(void *obj);

    virtual void *Clone(void *obj);

    virtual void Clean(void *obj);

    virtual void Release(void *obj);
};

/// Type handler of Sk8::Audio::CMSpeechRefSpec attributes.
class Sk8_Audio_CMSpeechRefSpec_TypeHandler : public ITypeHandler
{
public:
    static unsigned __int64 TypeID();

    virtual void *Retain(void *obj);

    virtual void *Clone(void *obj);

    virtual void Clean(void *obj);

    virtual void Release(void *obj);
};

/// Type handler of Sk8::Audio::LWSpeechRefSpec attributes.
class Sk8_Audio_LWSpeechRefSpec_TypeHandler : public ITypeHandler
{
public:
    static unsigned __int64 TypeID();

    virtual void *Retain(void *obj);

    virtual void *Clone(void *obj);

    virtual void Clean(void *obj);

    virtual void Release(void *obj);
};

/// Type handler of Sk8::Audio::MCSpeechRefSpec attributes.
class Sk8_Audio_MCSpeechRefSpec_TypeHandler : public ITypeHandler
{
public:
    static unsigned __int64 TypeID();

    virtual void *Retain(void *obj);

    virtual void *Clone(void *obj);

    virtual void Clean(void *obj);

    virtual void Release(void *obj);
};

/// Type handler of Sk8::Audio::tMaterialInfo attributes.
class Sk8_Audio_tMaterialInfo_TypeHandler : public ITypeHandler
{
public:
    static unsigned __int64 TypeID();

    virtual void *Retain(void *obj);

    virtual void *Clone(void *obj);

    virtual void Clean(void *obj);

    virtual void Release(void *obj);
};

/// Type handler of Sk8::Challenge::tGlobalSpawnCharacterInfo attributes.
class Sk8_Challenge_tGlobalSpawnCharacterInfo_TypeHandler : public ITypeHandler
{
public:
    static unsigned __int64 TypeID();

    virtual void *Retain(void *obj);

    virtual void *Clone(void *obj);

    virtual void Clean(void *obj);

    virtual void Release(void *obj);
};

/// Type handler of Sk8::Challenge::tSpawnLivingWorldOnWaypointInfo attributes.
class Sk8_Challenge_tSpawnLivingWorldOnWaypointInfo_TypeHandler : public ITypeHandler
{
public:
    static unsigned __int64 TypeID();

    virtual void *Retain(void *obj);

    virtual void *Clone(void *obj);

    virtual void Clean(void *obj);

    virtual void Release(void *obj);
};

/// Type handler of Sk8::Challenge::tSpectatorSpawnInfo attributes.
class Sk8_Challenge_tSpectatorSpawnInfo_TypeHandler : public ITypeHandler
{
public:
    static unsigned __int64 TypeID();

    virtual void *Retain(void *obj);

    virtual void *Clone(void *obj);

    virtual void Clean(void *obj);

    virtual void Release(void *obj);
};

/// Type handler of Sk8::LivingWorld::tLWCensusEntry attributes.
class Sk8_LivingWorld_tLWCensusEntry_TypeHandler : public ITypeHandler
{
public:
    static unsigned __int64 TypeID();

    virtual void *Retain(void *obj);

    virtual void *Clone(void *obj);

    virtual void Clean(void *obj);

    virtual void Release(void *obj);
};

/// Type handler of Sk8::LivingWorld::tLWGroupEntry attributes.
class Sk8_LivingWorld_tLWGroupEntry_TypeHandler : public ITypeHandler
{
public:
    static unsigned __int64 TypeID();

    virtual void *Retain(void *obj);

    virtual void *Clone(void *obj);

    virtual void Clean(void *obj);

    virtual void Release(void *obj);
};

/// Type handler of Sk8::Render::tTechniqueData attributes.
class Sk8_Render_tTechniqueData_TypeHandler : public ITypeHandler
{
public:
    static unsigned __int64 TypeID();

    virtual void *Retain(void *obj);

    virtual void *Clone(void *obj);

    virtual void Clean(void *obj);

    virtual void Release(void *obj);
};

} // namespace Attrib

// rwaudiocore's private/collection.h holds Attrib::Collection and includes this header back: it comes last, once
// the types Collection holds (HashMap, Class, Vault, ...) are defined.
#include "rw/audio/core/private/collection.h"

#endif // GENERATED_ATTRIBSYS_CODEGEN_H
