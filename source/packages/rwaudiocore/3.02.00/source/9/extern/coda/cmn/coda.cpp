// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CODA's global hooks: the allocation and free functions every decoder uses (set by MIX_create) and the memory
/// copy function.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00 source\9\extern\coda\cmn\coda.cpp)
/// and fits the bulk unit's ALPHA emission order (its two functions precede lbmpeg.cpp's). The globals' home is
/// UNPROVEN: CODANew/CODADelete are zero-initialized (.data 0x845A46F8), gpMemCpy starts as memcpy (.data
/// 0x84475998, right before eaxadecf.cpp's xafilterf); no other file of the library defines them.

#include <string.h>
#include "../include/coda.h"

namespace Snd {

void *(*CODANew)(unsigned int);

void (*CODADelete)(void *);

namespace Coda {

void *(*gpMemCpy)(void *, const void *, unsigned int) = memcpy;

} // namespace Coda

/**
  \brief Sets the function the decoders allocate memory with.
  \param pNew  The allocator.
*/
// 0x8312E8A8
void CODASetNew(void *(*pNew)(unsigned int))
{
    CODANew = pNew;
}

/**
  \brief Sets the function the decoders free memory with.
  \param pDelete  The free function.
*/
// 0x8312E8B8
void CODASetDelete(void (*pDelete)(void *))
{
    CODADelete = pDelete;
}

} // namespace Snd
