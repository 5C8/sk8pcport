// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare object type identifiers.

// Not emitted by the generator (no functions in the binary, so no home header): recreated from
// rwcore 1.04.02's rw/core/objecttypes.h with the enumerators and values the PDB lists. An object
// type is RWMAKEOBJECTTYPE(component, object) = (component << 16) | object; the core types here are
// component 1 (rwCOMPONENTID_CORE), written as values since componentids.h is not in this tree.

#ifndef RW_OBJECTTYPES_H
#define RW_OBJECTTYPES_H

#include "rw/core/base/ostypes.h"

/// The type ids of the RenderWare core objects arenas hold (an arena object's type id, as the
/// arena type registry knows it).
enum RwObjectType
{
    RWOBJECTTYPE_NULL                   = 0x00000,
    RWOBJECTTYPE_NA                     = 0x10000,
    RWOBJECTTYPE_ARENA                  = 0x10001,

    // Binary data in target specific form
    RWOBJECTTYPE_RAW                    = 0x10002,

    // Support for arena subreferences
    RWOBJECTTYPE_SUBREFERENCE           = 0x10003,

    // Built-in section types
    RWOBJECTTYPE_SECTIONMANIFEST          = 0x10004,
    RWOBJECTTYPE_SECTIONTYPES             = 0x10005,
    RWOBJECTTYPE_SECTIONEXTERNALARENAS    = 0x10006,
    RWOBJECTTYPE_SECTIONSUBREFERENCES     = 0x10007,
    RWOBJECTTYPE_SECTIONATOMS             = 0x10008,
    RWOBJECTTYPE_DEFARENAIMPORTS          = 0x10009,
    RWOBJECTTYPE_DEFARENAEXPORTS          = 0x1000a,
    RWOBJECTTYPE_DEFARENATYPES            = 0x1000b,
    RWOBJECTTYPE_DEFARENADEFINEDARENAID   = 0x1000c,
    RWOBJECTTYPE_ATTRIBUTEPACKET          = 0x1000d,
    RWOBJECTTYPE_ATTRIBUTEPACKET_DELEGATE = 0x1000e,

    // rw::BitTable object
    RWOBJECTTYPE_BITTABLE                 = 0x1000f,

    // rw:core::atom::StaticAtomTable
    RWOBJECTTYPE_ARENALOCALATOMTABLE      = 0x10010,

    // Base resource types for all platforms
    RWOBJECTTYPE_BASERESOURCE_START       = 0x10030,
    RWOBJECTTYPE_BASERESOURCE_RESERVEDTO  = 0x1003f,

    RWOBJECTTYPE_FORCEENUMSIZEINT   = RWFORCEENUMSIZEINT
};

typedef enum RwObjectType   RwObjectType;

#endif /* RW_OBJECTTYPES_H */
