// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Hashes of the receffects render state definitions (the key the state factories share equal states by).

#include "receffects/statedefinitions.h"
#include "rw/core/hash/hash.h"

// kStateHashSeed, the seed of the state definition hashes, is in receffects/statedefinitions.h (stateman.cpp
// hashes with it too, in the same receffects_lib translation unit).

/**
  \brief Hashes the whole definition (every byte of it).
  \return  The hash.
*/
// 0x83958B08
unsigned int cDepthStateDefinition::CreateHash() const
{
    return rw::RwHash32Buffer((const unsigned char *)this, sizeof(cDepthStateDefinition), kStateHashSeed);
}

/**
  \brief Hashes the whole definition (every byte of it).
  \return  The hash.
*/
// 0x83958B18
unsigned int cBlendStateDefinition::CreateHash() const
{
    return rw::RwHash32Buffer((const unsigned char *)this, sizeof(cBlendStateDefinition), kStateHashSeed);
}

/**
  \brief Hashes the whole definition (every byte of it).
  \return  The hash.
*/
// 0x83958B28
unsigned int cRasterizerStateDefinition::CreateHash() const
{
    return rw::RwHash32Buffer((const unsigned char *)this, sizeof(cRasterizerStateDefinition), kStateHashSeed);
}

/**
  \brief Hashes the whole definition (every byte of it).
  \return  The hash.
*/
// 0x83958B38
unsigned int cSamplerStateDefinition::CreateHash() const
{
    return rw::RwHash32Buffer((const unsigned char *)this, sizeof(cSamplerStateDefinition), kStateHashSeed);
}
