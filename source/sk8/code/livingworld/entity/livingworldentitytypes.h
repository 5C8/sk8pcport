// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::tEntityLivingWorldID: the id of a living world entity.

#ifndef LIVINGWORLD_ENTITY_LIVINGWORLDENTITYTYPES_H
#define LIVINGWORLD_ENTITY_LIVINGWORLDENTITYTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworld/datatypes.h"

namespace Sk8 {
namespace LivingWorld {

/// The id of a living world entity packed into 32 bits: the entity type in the top 8 bits and a 24-bit serial number,
/// so it converts to and from an unsigned int.
struct tEntityLivingWorldID
{
    static const int kEntityLivingWorldIDPrecision = 24;
    eBaseEntityType Type : 8;
    unsigned int ID : 24;

    tEntityLivingWorldID(unsigned int value)
    {
        Type = (eBaseEntityType)(value >> kEntityLivingWorldIDPrecision);
        ID = value;
    }

    tEntityLivingWorldID(eBaseEntityType type, unsigned int id);

    tEntityLivingWorldID()
    : Type(eBaseEntityType_Invalid),
      ID(0)
    {
    }

    // The packed value is the whole word (Type in the top byte), read in one load.
    operator unsigned int() const
    {
#if defined(SK8_PC)
        // x86 allocates bit fields from the low bit: Type is the low byte of the word there, so the
        // raw load gave (ID << 8) | Type and every id round-tripped through unsigned int came back
        // with a wrong type (presentation entities never destroyed, the vehicle pool ran out).
        return ((unsigned int)(unsigned char)Type << kEntityLivingWorldIDPrecision) | ID;
#else
        return *reinterpret_cast<const unsigned int *>(this);
#endif
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_ENTITY_LIVINGWORLDENTITYTYPES_H
