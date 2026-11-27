// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AEMS stream file verification: checks that a module bank's stream file is the one the bank was built with.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name is UNPROVEN for 3.02.00: the Skate 2 PDB lists source\9\cmn\saemsverify.cpp in rwaudiocore
/// 4.04.00's AEMS module (no function of it survived there), and the function sits between saemsamb.cpp's and
/// satospkr.cpp's in the bulk unit's alphabetical emission run. The names of locals are reconstructions.

#include "eathread/eathread.h"
#include "rw/core/filesys/async.h"
#include "rw/audio/core/system.h"
#include "../extern/aemsdef.h"
#include "saemsi.h"

/**
  \brief Checks a module bank's stream file: reads the 8-byte header at streamFileOffset and compares its
         second word with the bank's (the field 4.04.00 calls midibanksizepadded; 3.02.00 keeps the stream file's
         identification there).
  \param moduleBankHandle  The bank's handle; the bank must be added (the search does not stop otherwise).
  \param streamFileName    The stream file; NULL fails.
  \param streamFileOffset  Offset of the bank's data in the stream file.
  \return                  Nonzero when the stream file matches.
*/
// 0x83178820
int SNDAEMS_verifystreamfile(int moduleBankHandle, char *streamFileName, int streamFileOffset)
{
    if (!streamFileName)
        return 0;

    rw::audio::core::System::GetInstance()->Lock();

    AemsDef::ModuleBank *pModuleBank = reinterpret_cast<AemsDef::ModuleBank *>(
        reinterpret_cast<char *>(sndaems.modulebank.GetHead()) - offsetof(AemsDef::ModuleBank, ln));
    while (moduleBankHandle != pModuleBank->modulebankhandle)
    {
        pModuleBank = reinterpret_cast<AemsDef::ModuleBank *>(
            reinterpret_cast<char *>(pModuleBank->ln.GetNext()) - offsetof(AemsDef::ModuleBank, ln));
    }

    rw::audio::core::System::GetInstance()->Unlock();

    int streamFileHeader[2];
    rw::core::filesys::AsyncOp asyncOp;
    asyncOp.Open(streamFileName, 0, 0, 0, 0);
    rw::core::filesys::Handle *pHandle = asyncOp.GetResultHandle();
    asyncOp.Read(pHandle, streamFileHeader, streamFileOffset, sizeof(streamFileHeader), 0, 0, 0);
    asyncOp.Close(pHandle, 0, 0, 0);
    asyncOp.GetStatus(EA::Thread::kTimeoutNone);

    return pModuleBank->midibanksizepadded == streamFileHeader[1];
}
