// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 filter definitions: a user filter added to a voice or stream (SNDSTRM_filteradd, MIX_filteradd).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, include\snd\sfilter.h), the layout from its types; that SNDFILTERDEF is
/// declared here is UNPROVEN (the only SND9 type a public filter header needs).

#ifndef SND_SFILTER_H
#define SND_SFILTER_H

#if defined _MSC_VER
    #pragma once
#endif

/// A filter: its id and priority, the size of its per-voice state, and the functions that initialize the state,
/// filter a block of samples and restore the state. Layout of the Skate 2 PDB (24 bytes); SNDSTREAMCHANNEL holds
/// one (filter[1]).
struct SNDFILTERDEF
{
    int id;
    int statesize;
    int priority;
    void (*filterinit)(void *, int, int);
    int (*filter)(void *, int, void *, void *, int);
    void (*filterrestore)(void *);
};

#endif // SND_SFILTER_H
