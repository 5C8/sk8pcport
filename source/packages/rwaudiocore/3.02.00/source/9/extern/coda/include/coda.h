// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Public interface of CODA, the SND9 decoder library (namespace Snd): the memory hooks every decoder allocates
/// through and the copy hook.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\extern\coda\include\coda.h); the declarations from the binary's
/// mangled names (map: BB_runtime.rwaudiocore.obj), Result and System from the Skate 2 PDB types. Only what other
/// files use so far is declared.

#ifndef CODA_H
#define CODA_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Snd {

/// Allocation hook of the decoders (MIX_create sets SNDI_New).
extern void *(*CODANew)(unsigned int);

/// Free hook of the decoders (MIX_create sets SNDI_Delete).
extern void (*CODADelete)(void *);

void CODASetNew(void *(*pNew)(unsigned int));

void CODASetDelete(void (*pDelete)(void *));

namespace Coda {

/// Result codes of the CODA system calls (the Skate 2 PDB lists only RESULT_OK).
enum Result
{
    RESULT_OK = 0
};

/// CODA's global settings.
class System
{
public:
    static Result SetMemCpy(void *(*pMemCpy)(void *, const void *, unsigned int));
};

/// Memory copy hook of the decoders (MIX_create sets Snd9::Util::MemCpy).
extern void *(*gpMemCpy)(void *, const void *, unsigned int);

} // namespace Coda

} // namespace Snd

#endif // CODA_H
