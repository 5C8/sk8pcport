// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EATest::PrintfOutputDevice: the default output device of the unit test framework (printf).
///
/// The unit library shipped without debug info, so this header was rebuilt from the binary (class from
/// the Skate 2 PDB; its constructor and destructor are compiler-generated).

#ifndef UNIT_PRINTFOUTPUTDEVICE_H
#define UNIT_PRINTFOUTPUTDEVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdio.h>
#include "unit/unit.h"

namespace EATest {

/// Writes the debug device's text with printf (no opening or closing needed).
class PrintfOutputDevice : public EATest::IOutputDevice
{
public:
    // 0x831B89E0
    virtual void Open()
    {
    }

    // 0x831B89E8
    virtual void Print(const char *string)
    {
        printf(string);
    }

    // 0x831B89F0
    virtual void Close()
    {
    }
};

} // namespace EATest

#endif // UNIT_PRINTFOUTPUTDEVICE_H
