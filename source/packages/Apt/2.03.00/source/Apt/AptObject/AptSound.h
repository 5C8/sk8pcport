// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptSound: the ActionScript Sound class, compiled out of this build of Apt (only the empty
/// CleanNativeFunctions remains).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary and the Apt 3.02.02
/// AptObject/AptSound.h (the branch without APT_USE_SOUND_OBJECT). Location UNPROVEN (Apt
/// 3.02.02's). Nothing creates one, so the asserting 3.02.02 constructor is not declared.

#ifndef APTOBJECT_APTSOUND_H
#define APTOBJECT_APTSOUND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"

/// Sound object (AptVFT_Sound): an empty object in this build.
class AptSound : public AptObject
{
public:
    static void CleanNativeFunctions();

protected:
    // not in the binary
    virtual ~AptSound()
    {
    }
};

#endif // APTOBJECT_APTSOUND_H
