// (c) Electronic Arts. All Rights Reserved.

/// \file
/// gSk8CharactersSedIDArray: the SED ID of each Skate character, used to find the character's main cast speech.

#ifndef AUDIO_SK8_SPCH_DEBUG_HPP
#define AUDIO_SK8_SPCH_DEBUG_HPP

#if defined _MSC_VER
    #pragma once
#endif

// SED ID of each of the 42 characters, indexed by character: the speech system passes it to
// AudioSystem::FindMCSpeechIndex. A const array has internal linkage, so every translation unit that includes this
// header has its own copy (two are in the binary, same values; the 38 at indexes 28 and 30 is in the data as such).
const int gSk8CharactersSedIDArray[42] = {
    0,
    1,
    2,
    3,
    4,
    5,
    6,
    7,
    8,
    9,
    10,
    11,
    12,
    13,
    14,
    15,
    16,
    17,
    18,
    19,
    20,
    30,
    31,
    32,
    33,
    35,
    36,
    37,
    38,
    39,
    38,
    45,
    46,
    47,
    48,
    49,
    75,
    76,
    77,
    82,
    83,
    84
};

#endif // AUDIO_SK8_SPCH_DEBUG_HPP
