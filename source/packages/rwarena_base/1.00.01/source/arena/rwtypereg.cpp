// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The arena type registry: the registrations of the object types arenas can hold (their unfix,
/// refix, fixup and destruct callbacks), and the names of the known type ids for messages.

#include "rw/core/arena/typereg.h"

#include "rw/core/arena/arena.h"
#include "rw/core/arena/typereg.h"
#include "rw/core/debug/debug.h"

// The asserts pass __LINE__: every function's opening brace and every assert sit on the line of
// the original file (#line).

namespace {

/// A type id with its name (the name of its enumerator).
struct rw_NamedObjectType
{
    char *name;
    unsigned int type;
};

/// The names of the type ids of the RenderWare packages, for rw_AssertObjectTypeIdNotFound.
rw_NamedObjectType rw_NamedObjectTypes[87] = {
    { "RWOBJECTTYPE_NULL", 0 },
    { "RWOBJECTTYPE_NA", 0x10000u },
    { "RWOBJECTTYPE_ARENA", 0x10001u },
    { "RWOBJECTTYPE_RAW", 0x10002u },
    { "RWOBJECTTYPE_SUBREFERENCE", 0x10003u },
    { "RWOBJECTTYPE_SECTIONMANIFEST", 0x10004u },
    { "RWOBJECTTYPE_SECTIONTYPES", 0x10005u },
    { "RWOBJECTTYPE_SECTIONEXTERNALARENAS", 0x10006u },
    { "RWOBJECTTYPE_SECTIONSUBREFERENCES", 0x10007u },
    { "RWOBJECTTYPE_SECTIONATOMS", 0x10008u },
    { "RWOBJECTTYPE_DEFARENAIMPORTS", 0x10009u },
    { "RWOBJECTTYPE_DEFARENAEXPORTS", 0x1000au },
    { "RWOBJECTTYPE_DEFARENATYPES", 0x1000bu },
    { "RWOBJECTTYPE_DEFARENADEFINEDARENAID", 0x1000cu },
    { "RWOBJECTTYPE_ATTRIBUTEPACKET", 0x1000du },
    { "RWOBJECTTYPE_ATTRIBUTEPACKET_DELEGATE", 0x1000eu },
    { "RWOBJECTTYPE_BITTABLE", 0x1000fu },
    { "RWOBJECTTYPE_ARENALOCALATOMTABLE", 0x10010u },
    { "RWOBJECTTYPE_BASERESOURCE_START", 0x10030u },
    { "RWOBJECTTYPE_BASERESOURCE_RESERVEDTO", 0x1003fu },
    { "OBJECTTYPE_NA", 0x70000u },
    { "OBJECTTYPE_KEYFRAMEANIM", 0x70001u },
    { "OBJECTTYPE_SKELETON", 0x70002u },
    { "OBJECTTYPE_ANIMATIONSKIN", 0x70003u },
    { "OBJECTTYPE_INTERPOLATOR", 0x70004u },
    { "OBJECTTYPE_FEATHERINTERPOLATOR", 0x70005u },
    { "OBJECTTYPE_ONEBONEIK", 0x70006u },
    { "OBJECTTYPE_TWOBONEIK", 0x70007u },
    { "OBJECTTYPE_BLENDER", 0x70008u },
    { "OBJECTTYPE_WEIGHTEDBLENDER", 0x70009u },
    { "OBJECTTYPE_REMAPPER", 0x7000au },
    { "OBJECTTYPE_SKELETONSINK", 0x7000bu },
    { "OBJECTTYPE_SKINSINK", 0x7000cu },
    { "OBJECTTYPE_LIGHTSINK", 0x7000du },
    { "OBJECTTYPE_CAMERASINK", 0x7000eu },
    { "OBJECTTYPE_SKINMATRIXBUFFER", 0x7000fu },
    { "OBJECTTYPE_TWEAKCONTROLLER", 0x70010u },
    { "OBJECTTYPE_SHADERSINK", 0x70011u },
    { "RWCOBJECTTYPE_NA", 0x80000u },
    { "RWCOBJECTTYPE_VOLUME", 0x80001u },
    { "RWCOBJECTTYPE_SIMPLEMAPPEDARRAY", 0x80002u },
    { "RWCOBJECTTYPE_TRIANGLEKDTREEPROCEDURAL", 0x80003u },
    { "RWCOBJECTTYPE_KDTREEMAPPEDARRAY", 0x80004u },
    { "RWCOBJECTTYPE_BBOX", 0x80005u },
    { "RWCOBJECTTYPE_CLUSTEREDMESH", 0x80006u },
    { "RWGOBJECTTYPE_NA", 0x20000u },
    { "RWGOBJECTTYPE_CAMERA", 0x20001u },
    { "RWGOBJECTTYPE_PALETTE", 0x20002u },
    { "RWGOBJECTTYPE_RASTER", 0x20003u },
    { "RWGOBJECTTYPE_VDES", 0x20004u },
    { "RWGOBJECTTYPE_VBUF", 0x20005u },
    { "RWGOBJECTTYPE_IDES", 0x20006u },
    { "RWGOBJECTTYPE_IBUF", 0x20007u },
    { "RWGOBJECTTYPE_LIGHT", 0x20008u },
    { "RWGOBJECTTYPE_MESH", 0x20009u },
    { "RWGOBJECTTYPE_SHADER", 0x2000au },
    { "RWGOBJECTTYPE_COMPILEDSTATE", 0x2000bu },
    { "RWGOBJECTTYPE_RENDEROBJECT", 0x2000cu },
    { "RWGOBJECTTYPE_GSDATA", 0x2000du },
    { "RWGOBJECTTYPE_UPDATELOCATOR", 0x2007fu },
    { "RWGOBJECTTYPE_VERTEXSHADER", 0x2000eu },
    { "RWGOBJECTTYPE_VERTEXDATA", 0x2000fu },
    { "RWGOBJECTTYPE_INDEXDATA", 0x20010u },
    { "RWGOBJECTTYPE_RASTERDATA", 0x20011u },
    { "RWGOBJECTTYPE_BUILDSTATE", 0x20012u },
    { "RWGOBJECTTYPE_PIXELSHADER", 0x20013u },
    { "RWGOBJECTTYPE_PROFILEMESH", 0x20015u },
    { "RWGOBJECTTYPE_DESIGNVIEWOBJECT", 0x20016u },
    { "RWGOBJECTTYPE_PROFILERENDEROBJECT", 0x20017u },
    { "RWGOBJECTTYPE_IMAGE", 0x20018u },
    { "RWGOBJECTTYPE_RENDEROBJECTCONTAINER", 0x20019u },
    { "RWGOBJECTTYPE_MESHCOMPILEDSTATELINK", 0x2001au },
    { "RWGOBJECTTYPE_SHADERCODE", 0x2001bu },
    { "RWGOBJECTTYPE_FONT", 0x20020u },
    { "RWGOBJECTTYPE_GLYPHTABLE", 0x20021u },
    { "RWGOBJECTTYPE_KERNTABLE", 0x20022u },
    { "RWGOBJECTTYPE_PAGETABLE", 0x20023u },
    { "RWGOBJECTTYPE_RASTERTEXTURE", 0x20024u },
    { "RWGOBJECTTYPE_FACENAME", 0x20025u },
    { "OBJECTTYPE_NA", 0x40000u },
    { "OBJECTTYPE_PART", 0x40001u },
    { "OBJECTTYPE_PARTDEFINITION", 0x40002u },
    { "OBJECTTYPE_JOINTEDPAIR", 0x40003u },
    { "OBJECTTYPE_JOINTLIMIT", 0x40004u },
    { "OBJECTTYPE_JOINTSKELETON", 0x40005u },
    { "OBJECTTYPE_ASSEMBLY", 0x40006u },
    { "OBJECTTYPE_ASSEMBLYDEFINITION", 0x40007u }
};

/// The number of entries of rw_NamedObjectTypes.
const int kNumNamedObjectTypes = sizeof(rw_NamedObjectTypes) / sizeof(rw_NamedObjectTypes[0]);

} // namespace

namespace rw {
namespace core {
namespace arena {

/**
  \brief Makes the metadata of a named type.
  \param name  The type's name.
*/
// 0x833E0F78
#line 194
TypeStaticMetadata::TypeStaticMetadata(const char *name)
    : m_name(name)
{
}

/**
  \brief Makes an iterator pointing at a type name.
  \param ptr  The name, NULL for the end.
*/
// 0x833E0F80
#line 204
TypeStaticMetadata::ConstIterator::ConstIterator(const char *ptr)
    : m_data(ptr)
{
}

/**
  \brief Finds the name of a type id in the table of named object types.
  \param typeId  The type id.
  \return        An iterator to the name, or End() when the table does not have the type.
*/
// 0x833E33E8
#line 217
TypeStaticMetadata::ConstIterator TypeStaticMetadata::Find(unsigned int typeId)
{
    for (int i = 0; i < kNumNamedObjectTypes; ++i)
    {
        if (rw_NamedObjectTypes[i].type == typeId)
        {
            return ConstIterator(rw_NamedObjectTypes[i].name);
        }
    }

    return End();
}

/**
  \brief Gets the end of the table of named object types.
  \return  An iterator with a NULL name.
*/
// 0x833E0F88
#line 238
TypeStaticMetadata::ConstIterator TypeStaticMetadata::End()
{
    return ConstIterator(NULL);
}

/**
  \brief Gets the type's name.
  \return  The name.
*/
// 0x833E0F98
#line 249
const char *TypeStaticMetadata::GetName() const
{
    return m_name;
}

/**
  \brief Opens a type registry in a buffer: the registry is aligned to 4 bytes and gets as many
         type registrations as fit, none of them used.
  \param buffer   The buffer.
  \param bufSize  Its size in bytes.
  \return         The registry.
*/
// 0x833E3430
#line 263
rw_ArenaTypeRegistry *rw_ArenaTypeRegistry::Open(void *buffer, unsigned int bufSize)
{
    rw_ArenaTypeRegistry *typeRegistry = rw::MemAlign(static_cast<rw_ArenaTypeRegistry *>(buffer), rwTARGET_POINTERALIGNMENT);
    const unsigned int alignedSize = bufSize - rw::MemCalculateOffset(typeRegistry, buffer);

#line 273
    rwASSERTM(alignedSize >= sizeof(rw_ArenaTypeRegHeader) + sizeof(ArenaTypeReg), ("Type registry too small to register any types"));

    typeRegistry->header.numUsed = 0;
    typeRegistry->header.numEntries = (alignedSize - sizeof(rw_ArenaTypeRegHeader)) / sizeof(ArenaTypeReg);
    return typeRegistry;
}

/**
  \brief Adds a type registration with the default callbacks (which assert) and no destruct
         callback.
  \param id  The type id.
  \return    The registration.
*/
// 0x833E34E8
#line 285
ArenaTypeReg *rw_ArenaTypeRegistry::Add(unsigned int id)
{
#line 291
    rwASSERTM(Size() != Capacity(), ("Ran out of type registry space; provide more to rwArenaOpen"));

    ArenaTypeReg *typeReg = &record[header.numUsed++];
    *typeReg = ArenaTypeReg(id);
    return typeReg;
}

/**
  \brief Finds the registration of a type.
  \param id  The type id.
  \return    The registration, or NULL when the type is not registered.
*/
// 0x833E0FA0
#line 306
ArenaTypeReg *rw_ArenaTypeRegistry::Find(unsigned int id)
{
    ArenaTypeReg *const end = record + header.numUsed;
    for (ArenaTypeReg *typeReg = record; typeReg != end; ++typeReg)
    {
        if (typeReg->id == id)
        {
            return typeReg;
        }
    }

    return NULL;
}

/**
  \brief Copies the ids of the registered types.
  \param dest  Receives the ids (Size() of them).
*/
// 0x833E0FF0
#line 329
void rw_ArenaTypeRegistry::CopyTypeIds(unsigned int *dest)
{
    ArenaTypeReg *const end = record + header.numUsed;
    for (ArenaTypeReg *typeReg = record; typeReg != end; ++typeReg)
    {
        *dest++ = typeReg->id;
    }
}

/**
  \brief Unfix callback of types that did not register one: asserts.
  \param offset  The unfix context.
  \return        The unfix context.
*/
// 0x833E1030
#line 350
SizeAndAlignment *rw_DefaultUnfixCB(void *, SizeAndAlignment *offset)
{
#line 354
    rwASSERTM(0, ("Unregistered unfix callback"));
    return offset;
}

/**
  \brief Refix callback of types that did not register one: asserts.
*/
// 0x833E10A8
#line 363
void rw_DefaultRefixCB(void *, void *, ArenaIterator *)
{
#line 367
    rwASSERTM(0, ("Unregistered refix callback"));
}

/**
  \brief Fixup callback of types that did not register one: asserts.
  \return  TRUE.
*/
// 0x833E1110
#line 376
unsigned int rw_DefaultFixupCB(void *, ArenaIterator *)
{
#line 380
    rwASSERTM(0, ("Unregistered fixup callback"));
    return TRUE;
}

/**
  \brief Makes a type registration with the default callbacks and no destruct callback.
  \param id_  The type id.
*/
// 0x833E1178
#line 384
ArenaTypeReg::ArenaTypeReg(unsigned int id_)
    : id(id_),
      unfixCB(rw_DefaultUnfixCB),
      refixCB(rw_DefaultRefixCB),
      fixupCB(rw_DefaultFixupCB),
      destructCB(NULL)
{
}

/**
  \brief Write callback that writes nothing.
  \return  TRUE.
*/
// 0x833E11B0
#line 400
unsigned int rw_PassthroughWriteCB(void *, unsigned int, unsigned int)
{
    return TRUE;
}

/**
  \brief Unfix callback of types whose objects hold no pointers: nothing to unfix.
  \param offset  The unfix context.
  \return        The unfix context.
*/
// 0x833E11B8
#line 410
SizeAndAlignment *rw_PassthroughUnfixCB(void *, SizeAndAlignment *offset)
{
    return offset;
}

/**
  \brief Refix callback of types whose objects hold no pointers: nothing to refix.
*/
// 0x833E11C0
#line 420
void rw_PassthroughRefixCB(void *, void *, ArenaIterator *)
{
}

/**
  \brief Fixup callback of types whose objects hold no pointers: nothing to fix up.
  \return  TRUE.
*/
// 0x833E11C8
#line 430
unsigned int rw_PassthroughFixupCB(void *, ArenaIterator *)
{
    return TRUE;
}

/**
  \brief Asserts that a type id was not found, with the type's name when the table of named
         object types has it.
  \param typeId    The type id.
  \param location  Where it was not found (appended to the message).
*/
// 0x833E35F0
#line 441
void rw_AssertObjectTypeIdNotFound(unsigned int typeId, char *location)
{
    TypeStaticMetadata::ConstIterator it = TypeStaticMetadata::Find(typeId);
    if (it != TypeStaticMetadata::End())
    {
#line 448
        rwASSERTM(0, ("Type %s not found %s", it->GetName(), location));
    }
    else
    {
#line 454
        rwASSERTM(0, ("Type with id=0x%x not found %s\nThe name is not displayed because somebody at Criterion forgot to add it to our structure (open rwtypereg.cpp and add your name/value pair)", typeId, location));
    }
}

} // namespace arena
} // namespace core
} // namespace rw
