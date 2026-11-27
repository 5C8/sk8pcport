// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionGeomParser: reads the geometry descriptors of a Lion effect's text into a cLionGeomEffect.
/// The Lion library shipped without debug information and the Skate 1 PDB has no Geom type: the class
/// and member function names come from the mangled names, the layout from the code (AppInit; 4 bytes to
/// cLionGeomPluginManager's singleton in the map); the header and data member names are reconstructions
/// (UNPROVEN).

#ifndef LIONGEOMPARSER_H
#define LIONGEOMPARSER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/coreallocator/itaggedallocator.h"  // ITaggedAllocator

class cLionGeomEffect;
class cLionTokenTable;

/// Singleton that builds a cLionGeomEffect from the LION_GEOM_DESCRIPTOR chunks of an effect's text
/// (each with its LION_GEOM_BEHAVIOUR and LION_GEOM_MATERIAL chunks).
class cLionGeomParser
{
    static cLionGeomParser mSingleton;

public:
    EA::Allocator::ITaggedAllocator *mpAllocator;   ///< Allocates the materials' strings.

    void AppInit(EA::Allocator::ITaggedAllocator *);

    void AppDeInit();

    cLionGeomEffect *TextLoad(const char *, const unsigned int, unsigned int &, const char *);

    cLionTokenTable *GetpDescriptorTokenTable();

    // 0x831CA550 (emitted in LionChunkManager.obj)
    static cLionGeomParser *GetMe()
    {
        return &mSingleton;
    }
};

#endif // LIONGEOMPARSER_H
