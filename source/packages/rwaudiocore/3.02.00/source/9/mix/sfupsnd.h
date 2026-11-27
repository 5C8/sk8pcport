// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's generic unpack filter setup (sfupsnd.cpp).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfupsnd.h); which declarations it held is UNPROVEN.

#ifndef SFUPSND_H
#define SFUPSND_H

#if defined _MSC_VER
    #pragma once
#endif

/// Creates and initializes the unpack filter for a sample representation (sfupsnd.cpp).
void *SNDI_unpackallinit(void *psample, int samplerep, int sustainstart, int sustainend, int numchan, int totalframes,
                         int voice, int platformver, int (**ppunpackgetframe)(void *));

#endif // SFUPSND_H
