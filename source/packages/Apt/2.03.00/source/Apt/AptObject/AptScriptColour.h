// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptScriptColour: the ActionScript Color class, compiled out of this build of Apt.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (its destructor and
/// CleanNativeFunctions) and the Apt 3.02.02 AptScriptColour.h (the branch without
/// APT_USE_SCRIPTCOLOUR_OBJECT). Location UNPROVEN (Apt 3.02.02's). The binary has no constructor
/// (nothing creates one), so the asserting 3.02.02 constructor is not declared.

#ifndef APTOBJECT_APTSCRIPTCOLOUR_H
#define APTOBJECT_APTSCRIPTCOLOUR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"

/// Color object (32 bytes, AptVFT_ScriptColour): an empty object in this build.
class AptScriptColour : public AptObject
{
public:
    static void CleanNativeFunctions();

protected:
    virtual ~AptScriptColour();
};

#endif // APTOBJECT_APTSCRIPTCOLOUR_H
