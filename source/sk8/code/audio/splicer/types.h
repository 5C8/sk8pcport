// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Types of the sound splicer: the splice categories (SPLICE_TYPE).
///
/// Not written by the generator: the PDB module file lists name this header (always together with
/// splicestructs.h, in every game module, so it was part of the precompiled header). SPLICE_TYPE
/// moved here from audio/music/musictasks.h: spliceobjects.h needs it, and the modules that include
/// spliceobjects.h without musictasks.h (audioobjs_lib, audiostates_lib) show it was declared in
/// one of the splicer headers (which of the two is a reconstruction).

#ifndef AUDIO_SPLICER_TYPES_H
#define AUDIO_SPLICER_TYPES_H

#if defined _MSC_VER
    #pragma once
#endif

/// The splice categories: one bank of splices (short sample sequences put together at run time)
/// per kind of sound, such as pushes per surface, board hits, landings, foot catches and grunts.
enum SPLICE_TYPE
{
    SPLICE_TYPE_UNKNOWN = -1,
    SPLICE_TYPE_PUSHES_ROUGHCNC = 0,
    SPLICE_TYPE_PUSHES_SMTHCNC = 1,
    SPLICE_TYPE_PUSHES_WOOD = 2,
    SPLICE_TYPE_PUSHES_DIRT = 3,
    SPLICE_TYPE_PUSHES_GRASS = 4,
    SPLICE_TYPE_BOARDHITS = 5,
    SPLICE_TYPE_METALRAILHITS = 6,
    SPLICE_TYPE_LANDS_CONCRETE_HARD = 7,
    SPLICE_TYPE_LANDS_WOOD_HARD = 8,
    SPLICE_TYPE_LANDS_CONCRETE_SOFT = 9,
    SPLICE_TYPE_LANDS_WOOD_SOFT = 10,
    SPLICE_TYPE_OLLIES_CONCRETE = 11,
    SPLICE_TYPE_OLLIES_WOOD = 12,
    SPLICE_TYPE_OLLIES_SCRAPES = 13,
    SPLICE_TYPE_BODYFALLS = 14,
    SPLICE_TYPE_FOOT_CATCH = 15,
    SPLICE_TYPE_FOOT_SCRAPES = 16,
    SPLICE_TYPE_CONCRETE = 17,
    SPLICE_TYPE_WOOD = 18,
    SPLICE_TYPE_PLASTIC = 19,
    SPLICE_TYPE_GLASS = 20,
    SPLICE_TYPE_MISC = 21,
    SPLICE_TYPE_FOLIAGE = 22,
    SPLICE_TYPE_GRUNTS = 23,
    SPLICE_TYPE_GRABS = 24,
    SPLICE_TYPE_L4 = 25,
    SPLICE_TYPE_WHOOSHES = 26,
    MAX_NUM_SPLICE_TYPE = 27,
};

#endif // AUDIO_SPLICER_TYPES_H
