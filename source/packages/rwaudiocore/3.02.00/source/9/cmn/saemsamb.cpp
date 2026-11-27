// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AEMS module bank adding: the AEMS global state and SNDAEMS_addmodulebank, which makes a module bank resident
/// and readies it.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file holds sndaems as in rwaudiocore 4.04.00 (Skate 2 PDB: its dynamic initializer is at saemsamb.cpp:9),
/// and the names of locals are reconstructions.

#include "eabase/eabase.h"   // EA_SYSTEM_LITTLE_ENDIAN: the PC check of the converter's marker below
#include <string.h>
#include "snd/sndo.h"
#include "../extern/aemsdef.h"
#include "saemsi.h"
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
#include "sk8pc/log.h"
#endif

#if !defined(EA_SYSTEM_LITTLE_ENDIAN) && !defined(EA_SYSTEM_BIG_ENDIAN)
#error "saemsamb.cpp: EABase gives no byte order"
#endif

SNDAEMS sndaems;

/**
  \brief Adds an AEMS module bank: gives it a handle, has mallocCb provide the resident copy (the bank's resident
         part followed by its sample bank; returning pBank itself keeps the bank where it is), and readies it
         (SNDAEMSI_resolvemodulebank, which reads the fixup tables from pBank).
  \param pBank                 The module bank image.
  \param streamFileName        Stream file of the bank's streamed samples, or NULL.
  \param streamFileNameOffset  Offset of the bank's data in that stream file.
  \param mallocCb              Allocation callback: (pBank, bytes needed, the bank's total size).
  \return                      The module bank handle, kSndErrorMemory when mallocCb fails.
*/
// 0x83178728
int SNDAEMS_addmodulebank(void *pBank, char *streamFileName, int streamFileNameOffset, void *(*mallocCb)(void *, int, int))
{
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
    // PC: the converter writes the bank little-endian and marks ModuleBank::platform 0x48
    // (port/converter/src/fmt_aud_aems.cpp); a bank as shipped (big-endian, platform 5) is stale data.
    if (static_cast<AemsDef::ModuleBank *>(pBank)->platform != 0x48)
    {
        sk8pc::Logf("SNDAEMS_addmodulebank: module bank %s is not little-endian (platform %d): re-convert the data\n",
                    streamFileName ? streamFileName : "(no stream file)", static_cast<AemsDef::ModuleBank *>(pBank)->platform);
        return kSndErrorDataFormat;
    }
#endif
    AemsDef::ModuleBank *pSourceBank = static_cast<AemsDef::ModuleBank *>(pBank);
    AemsDef::Snd10SampleBankHeader *pSampleBank = 0;
    AemsDef::ModuleBank *pModuleBank = pSourceBank;

    pSourceBank->modulebankhandle = SNDAEMSI_createmodulebankhandle();
    if (pSourceBank->sfxbankoffset)
    {
        pSampleBank = reinterpret_cast<AemsDef::Snd10SampleBankHeader *>(reinterpret_cast<char *>(pSourceBank) + pSourceBank->sfxbankoffset);
        pSourceBank->pSnd10SampleBankHeader = pSampleBank;
    }

    AemsDef::ModuleBank *pResidentBank = static_cast<AemsDef::ModuleBank *>(
        mallocCb(pBank, pSourceBank->sfxbanksizepadded + pSourceBank->residentsize, pSourceBank->totalsize));
    if (!pResidentBank)
        return kSndErrorMemory;

    if (pResidentBank != pSourceBank)
    {
        // Copy the resident part, then the sample bank right behind it.
        memcpy(pResidentBank, pSourceBank, pSourceBank->residentsize);
        pModuleBank = pResidentBank;
        if (pResidentBank->sfxbankoffset)
        {
            memcpy(reinterpret_cast<char *>(pResidentBank) + pResidentBank->residentsize, pSampleBank, pResidentBank->sfxbanksizepadded);
            pResidentBank->pSnd10SampleBankHeader = reinterpret_cast<AemsDef::Snd10SampleBankHeader *>(
                reinterpret_cast<char *>(pResidentBank) + pResidentBank->sfxbankoffset);
        }
    }

    SNDAEMSI_resolvemodulebank(pModuleBank,
                               reinterpret_cast<AemsDef::FUNCFIXUPHEADER *>(static_cast<char *>(pBank) + pModuleBank->funcfixupoffset),
                               streamFileName, streamFileNameOffset);
    return pModuleBank->modulebankhandle;
}
