// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EATest::XMLDebugDevice: the unit test framework's debug device that writes the report as XML.
///
/// The unit library shipped without debug info, so this header was rebuilt from the binary (class from
/// the Skate 2 PDB, 648 bytes; its destructor is compiler-generated).

#ifndef UNIT_XMLDEBUGDEVICE_H
#define UNIT_XMLDEBUGDEVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "unit/unit.h"

namespace EATest {

/// Writes the report's tags as XML elements and attributes, keeping a stack of the open tags
/// (mClosed: the current start tag's '>' has been written).
class XMLDebugDevice : public EATest::IDebugDevice
{
    char *mTagStack[30];
    int mTop;
    bool mClosed;
    char mStringBuffer[512];
    EATest::IOutputDevice *pOutput;

public:
    // 0x831B8998
    XMLDebugDevice()
    : mTop(0)
    , mClosed(true)
    {
    }

    virtual void Initialize();

    virtual void Print(const char *);

    virtual void OpenTag(const char *);

    virtual void CloseTag(const char *);

    virtual void AddAttribute(const char *, const char *);

    // 0x831B89B8
    virtual void SetOutputDevice(EATest::IOutputDevice *od)
    {
        pOutput = od;
    }

private:
    char *pop();

    void push(char *);
};

} // namespace EATest

#endif // UNIT_XMLDEBUGDEVICE_H
