// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The header of a loaded movie's constant file (.const): the main character and the constants
/// the action streams use.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (AptLoader::CompleteLoad
/// reads pMainCharacter at +0x14), the Skate 2 PDB (AptConstFile 32 bytes) and the Apt 3.02.02
/// _AptFile.h. Its location in this version is UNPROVEN.

#ifndef APT__APTFILE_H
#define APT__APTFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/AptValue.h"  // AptVirtualFunctionTable_Indices

/// One constant of the action streams: its type and value.
struct AptConstantTable
{
    AptVirtualFunctionTable_Indices eType;
    union
    {
        char *szString;
        float fFloat;
        int nInteger;
        int nRegister;
        int bBoolean;
        unsigned int nLookup;
    };
};

struct AptCharacter;

/// The constant file, a direct memory image written by swfc (exporter and importer must agree):
/// the magic, the main character (an offset into the .apt data until resolved) and the constants.
struct AptConstFile
{
    char aMagic[20];
    // relative to base of .apt file
    AptCharacter *pMainCharacter;
    // constants used in the streams
    int nConstants;
    AptConstantTable *aConstants;
};

#endif // APT__APTFILE_H
