// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Constants for the game's Juice extension (see juicecore/juiceextension.h).

#ifndef JUICEEXTENSION_H
#define JUICEEXTENSION_H

#if defined _MSC_VER
    #pragma once
#endif

/// The largest value of an analog button on the Juice pad (the game's extension returns it from
/// GetButtonValueRange and scales the game's analog values to it). Each file that includes this
/// header has its own copy.
const float JUICE_MAX_ANALOG = 255.0f;

#endif // JUICEEXTENSION_H
