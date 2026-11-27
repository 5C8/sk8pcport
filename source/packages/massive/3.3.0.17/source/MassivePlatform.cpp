// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 platform layer: the allocation hooks and the byte order helpers for floats and 64-bit values.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <stdlib.h>

#include "MassivePlatform.h"

namespace MassiveAdClient3 {

// The hooks every library allocation goes through: the C runtime until CMassiveClientCore::SetCustomMemoryFunctions
// or CMassiveMemoryManager::Initialize replaces them.
void (*InternalFree)(void *pMemory) = free;
void *(*InternalMalloc)(unsigned int size) = malloc;

} // namespace MassiveAdClient3

/**
 \brief Converts a float to network byte order (big-endian, as the Xbox 360: unchanged).
 \param fValue  The value.
 \return        fValue.
*/
// 0x834A9C78
float htonf(float fValue)
{
    return fValue;
}

/**
 \brief Converts a float from network byte order (unchanged on the Xbox 360).
 \param fValue  The value.
 \return        fValue.
*/
// 0x834A9C80
float ntohf(float fValue)
{
    return fValue;
}

/**
 \brief Converts a 64-bit value to network byte order (unchanged on the Xbox 360).
 \param uValue  The value.
 \return        uValue.
*/
// 0x834A9C88
unsigned __int64 htonll(unsigned __int64 uValue)
{
    return uValue;
}

/**
 \brief Converts a 64-bit value from network byte order (unchanged on the Xbox 360).
 \param uValue  The value.
 \return        uValue.
*/
// 0x834A9C90
unsigned __int64 ntohll(unsigned __int64 uValue)
{
    return uValue;
}
