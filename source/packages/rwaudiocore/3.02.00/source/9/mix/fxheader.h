// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 software effects (sfxrevc.cpp): the effect buses' input, the effect description a bus is set up from
/// (a header, filter records and connections, big-endian) and the per-bus effect instance.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\fxheader.h); which declarations it held is UNPROVEN. The
/// layouts are the Skate 2 PDB's, checked against the 3.02.00 code, except MIXFXFILTERMOD (see there).

#ifndef FXHEADER_H
#define FXHEADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "../cmn/slinklist.h"
#include "sfiltmisc.h"

/// Input of the effect buses: one input buffer per bus, which the voices mix into, and the slices since a voice last
/// fed them (MIX_audioslice clears it; SNDMIXI_modlapifxadd stops processing after kFxTimeout). Layout of the
/// Skate 2 PDB (8 bytes). Moved here from smixer.h (strip92).
struct SNDMIXFXSTATE
{
    float **inbuf;
    int timeout;
};

/// The effect buses' input. Its symbol is the plain C name (Skate 1 map: `sndfx`).
extern "C" SNDMIXFXSTATE sndfx;

/// Header of an effect description: id, version, total size, then per output configuration (1 to 6 channels) the
/// number of filter records and of connections (4-byte big-endian counts). Skate 2 PDB layout (56 bytes).
struct MIXFXFILTHEADER
{
    char id[2];
    unsigned char ver;
    char pad1;
    char totalfilesize[4];
    char numfiltersstruct[6][4];
    char numconnectsstruct[6][4];
};

/// A connection of an effect description: output node1output of filter node1ID feeds input node2input of filter
/// node2ID (SFILTER_connect). Skate 2 PDB layout (12 bytes).
struct MIXFXCONNECTION
{
    char node1ID[4];
    char node2ID[4];
    unsigned char node1output;
    unsigned char node2input;
    char pad[2];
};

/// A filter record of an effect description: the filter type (kFxFilter*), the output it drives (1-based; a
/// splitter's two outputs in the low and high nibble, 0 for none) and up to three 16-bit big-endian parameters.
/// Records are 4 or 8 bytes long by type (filtermodsizetable). The layout is the 3.02.00 code's: the Skate 2 PDB's
/// MIXFXFILTERMOD (20 bytes, four 4-byte parameters after two pad bytes) is a later format.
struct MIXFXFILTERMOD
{
    unsigned char type;
    unsigned char head;
    char params[3][2];
};

/// The effect instance of a bus (MIX_initreverb's handle; a node of the bus's fxBusesLinkList entry): the effect
/// description's header, the filters and the filter driving each output, the output configuration in use, the
/// source filter's index, and the output levels (current and target; outputLevelChanged makes the next slice ramp).
/// Skate 2 PDB layout (132 bytes).
struct BUSNODE_INSTANCE
{
    CListNode ln;
    MIXFXFILTHEADER headerInfo;
    SFILTERNODE **pfilterlist;
    void **phead;
    int lastoutputchannels;
    int validstructoutputs;
    int indexToSrcModule;
    float outputLevelcur[6];
    float outputLevelnew[6];
    int outputLevelChanged;
};

/// Allocate and free the effect buses (sfxrevc.cpp).
void MIX_createFxglobals();
void MIX_destroyFxglobals();

#endif // FXHEADER_H
