// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Audio core constants: lower limits for decibel and cents values, and the factor that turns the log10 of a
/// pitch ratio into cents (1200 / log10(2)).

#ifndef RW_AUDIO_CORE_UTIL_H
#define RW_AUDIO_CORE_UTIL_H

#if defined _MSC_VER
    #pragma once
#endif

const float DECIBEL_MIN = -1000.0f;
// Linear equivalents of DECIBEL_MIN and CENTS_MIN, for internal use (EAAudioCore util.h; Util::GainLinearToDb and
// Util::PitchLinearToCents return the minimum at or below them, 0x831487D8/0x83148830).
const float LINEARGAIN_MIN = 0.0f;
const float CENTS_MIN = -100000.0f;
const float LINEARPITCH_MIN = 5.717850118232063063255022779258e-26f;
const float PITCHLINEARTOCENTSCONST = 3986.31372f;

#endif // RW_AUDIO_CORE_UTIL_H
