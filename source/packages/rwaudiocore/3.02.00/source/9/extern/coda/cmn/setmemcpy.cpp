// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CODA's memory copy hook setter.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file lists (rwaudiocore 4.04.00
/// source\9\extern\coda\cmn\setmemcpy.cpp), which also fits the bulk unit's ALPHA emission order (between
/// mtdecf.cpp and sig16bigidecs16.cpp). Snd::Coda::gpMemCpy (= memcpy) is not defined here: its .data sits right
/// before eaxadecf.cpp's xafilterf, so a file sorted before eaxadecf.cpp (coda.cpp) defines it.

#include "../include/coda.h"

namespace Snd {
namespace Coda {

/**
  \brief Sets the function the decoders copy memory with.
  \param pMemCpy  The copy function (memcpy's signature).
  \return         RESULT_OK.
*/
// 0x83139588
Result System::SetMemCpy(void *(*pMemCpy)(void *, const void *, unsigned int))
{
    gpMemCpy = pMemCpy;
    return RESULT_OK;
}

} // namespace Coda
} // namespace Snd
