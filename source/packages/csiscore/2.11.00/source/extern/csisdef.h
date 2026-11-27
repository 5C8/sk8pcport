// (c) Electronic Arts. All Rights Reserved.

/// \file
/// csiscore's interface-definition format: the layout of the binary interface files (SystemDesc and
/// its function, class and global-variable descriptors) that AEMS sound projects export and that
/// System::Subscribe resolves in place.
/// csiscore.lib shipped without debug info, so this file was rebuilt from the binary: the file name
/// comes from the Skate 2 PDB module file list of csis.cpp (csiscore 2.11.00, as here), the types,
/// member names and layouts from its type records; the Skate 1 code (System::Subscribe, SetHandle)
/// uses the same offsets.

#ifndef CSIS_EXTERN_CSISDEF_H
#define CSIS_EXTERN_CSISDEF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "slinklist.h"

namespace CsisDef {

/// Platform an interface file was exported for (SystemDesc::platform).
enum Platform
{
    PLATFORM_WIN = 0,
    PLATFORM_MAC = 1,
    PLATFORM_PS2 = 2,
    PLATFORM_XBOX = 3,
    PLATFORM_GC = 4,
    PLATFORM_XENON = 5,
    PLATFORM_PSP = 6,
    Platform_PS3 = 7,
    PLATFORM_MAX = 8
};

/// A parameter or global-variable value as stored in an interface file.
union Parameter
{
    int intVal;
    float floatVal;
};

/// An interface's signature CRC and the key Csis gives it when the file is subscribed.
struct CrcAndKey
{
    short crc;
    short key;
};

/// Descriptor of a Csis function or class: its subscribers, its name (an offset into the file
/// until System::Subscribe relocates it) and its CRC and key; the 32-bit key word is what a handle
/// stores to detect that the descriptor went away.
struct FunctionDesc
{
    CListDStack clients;
    const char *pStringId;
    union
    {
        CrcAndKey crcAndKey;
        int key;
    } u;
};

/// Descriptor of a Csis global variable: like FunctionDesc, plus the current value.
struct GlobalVariableDesc
{
    CListDStack clients;
    Parameter curVal;
    const char *pStringId;
    union
    {
        CrcAndKey crcAndKey;
        int key;
    } u;
};

/// Header of an interface file ("MOIR"): version, platform, descriptor counts and (filled in by
/// System::Subscribe) the descriptor tables that follow the header, and the link into the list of
/// subscribed systems.
struct SystemDesc
{
    char id[4];
    unsigned char ver;
    unsigned char verCsisxMajor;
    unsigned char verCsisxMinor;
    unsigned char verCsisxPatch;
    unsigned char platform;
    unsigned char resolved;
    unsigned short numFunctions;
    unsigned short numClasses;
    unsigned short numGlobalVariables;
    short crc;
    char pad[2];
    FunctionDesc *pFunctionDesc;
    FunctionDesc *pClassDesc;
    GlobalVariableDesc *pGlobalVariableDesc;
    CListDNode linkNode;
};

} // namespace CsisDef

#endif // CSIS_EXTERN_CSISDEF_H
