// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AEMS internals: the AEMS global state (sndaems: the running module instances and the added module banks)
/// and the internal functions saems.cpp shares with the other AEMS sources.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name and
/// SNDAEMS come from the Skate 2 PDB and the Skate It DWARF (rwaudiocore 4.04.00, saemsi.h:13 the SNDAEMS
/// constructor); the 3.02.00 layout from the Skate 1 code (24 bytes: sndaems 0x845A4BC4, next symbol at +0x18).

#ifndef SAEMSI_H
#define SAEMSI_H

#if defined _MSC_VER
    #pragma once
#endif

#include "slinklist.h"
#include "sndcmn.h"
#include "../extern/aemsdef.h"

/// The AEMS global state: the timer clients of the running module instances (SNDAEMSI_timerupdate runs them),
/// the added module banks, and the variable timer client that drives AEMS while any bank is added. 4.04.00 has
/// an rw::audio::core::TimerHandle in place of variabletimerclient (name reconstructed).
struct SNDAEMS
{
    CListDStack timerclient;
    CListDStack modulebank;
    Snd9::VariableTimerClient variabletimerclient;

    // 0x8312A1B8
    SNDAEMS()
    {
    }
};

extern SNDAEMS sndaems;

/// The AEMS component update functions by component type (the opcodes of the module bytecode).
extern unsigned int sndaemsfuncs[40];

namespace rw {
namespace audio {
namespace core {

struct Command;

} // namespace core
} // namespace audio
} // namespace rw

namespace Snd9 {

void GetSampleInfoFromBank(void *pSampleBank, int sampleNum, void **ppSampleData);

int RemoveModuleBankHandler(rw::audio::core::Command *pCommand);

int RemoveModuleBankImmediate(int moduleBankHandle);

void InterpretModule(void *pCode, void *pData);

} // namespace Snd9

int SNDAEMSI_playerresetoutputs(AemsDef::PLAYERSTATE *pplayerstate);

int SNDAEMSI_createmodulebankhandle();

void SNDAEMSI_resolvemodulebank(AemsDef::ModuleBank *pModuleBank, AemsDef::FUNCFIXUPHEADER *pfuncfixupheader,
                                char *streamfilename, int streamfileoffset);

int SNDAEMSI_updatedestroy(AemsDef::DESTROYSTATE *pds);

void SNDAEMSI_restore();

void SNDAEMSI_timerupdate(void *);

#endif // SAEMSI_H
