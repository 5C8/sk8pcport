// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptLoadVars: the ActionScript LoadVars class, compiled out of this build of Apt (only the
/// destructor and the empty CleanNativeFunctions remain, in AptMiscObjects.cpp).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary and the Apt 3.02.02
/// AptObject/AptLoadVars.h (the branch without APT_USE_LOADVARS_OBJECT). Location UNPROVEN (Apt
/// 3.02.02's). Nothing creates one (no vtable in the binary), so the asserting 3.02.02
/// constructor is not declared.

#ifndef APTOBJECT_APTLOADVARS_H
#define APTOBJECT_APTLOADVARS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"

/// LoadVars object (AptVFT_LoadVars): an empty object in this build.
class AptLoadVars : public AptObject
{
public:
    static void CleanNativeFunctions();

protected:
    virtual ~AptLoadVars();
};

#endif // APTOBJECT_APTLOADVARS_H
