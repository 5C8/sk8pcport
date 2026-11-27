// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EATest::XMLDebugDevice: writes the unit test report as XML.
///
/// The unit library shipped without debug info, so this file was rebuilt from the binary (names
/// from the Skate 2 PDB; functions on Skate 2's lines, asserts on the binary's).
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "unit/unit.h"
#include "xmldebugdevice.h"

namespace EATest {
// 0x831BA3C0
/// \brief Writes the XML declaration.
void XMLDebugDevice::Initialize()
{
    pOutput->Print("<?xml version=\"1.0\" encoding=\"utf-8\" ?>\n");
}

// 0x831BA3E0
/// \brief Writes text inside the current element (closing its start tag first).
void XMLDebugDevice::Print(const char *message)
{
    if (!mClosed)
    {
        pOutput->Print(">\n");
        mClosed = true;
    }
    pOutput->Print(message);
}

// 0x831BA538
/// \brief Starts an element (its start tag stays open for attributes) and pushes its name.
void XMLDebugDevice::OpenTag(const char *tagname)
{
    if (!mClosed)
    {
        pOutput->Print(">\n");
        mClosed = true;
    }
    sprintf(mStringBuffer, "<%s", tagname);
    pOutput->Print(mStringBuffer);
    mClosed = false;
    char *tag = (char *)Allocator::Allocate(strlen(tagname) + 1);
    strcpy(tag, tagname);
    push(tag);
}

// 0x831BA460
/// \brief Adds an attribute to the open start tag.
void XMLDebugDevice::AddAttribute(const char *attribute, const char *value)
{
    assert(!mClosed);
    sprintf(mStringBuffer, " %s=\"%s\"", attribute, value);
    pOutput->Print(mStringBuffer);
}

// 0x831BA630
void XMLDebugDevice::CloseTag(const char *tagname)
{
    char *tag = pop();  // ends the innermost element; its name must be tagname
    if (!mClosed)
    {
        pOutput->Print("/>\n");
        mClosed = true;
    }
    else
    {
        sprintf(mStringBuffer, "</%s>\n", tag);
        pOutput->Print(mStringBuffer);
    }
    if (strcmp(tag, tagname) != 0)
    {
        Print("Mismatched tag output - internal unit test framework error");
        assert(0);
    }
    Allocator::DeAllocate(tag);
}

/**
  \brief Pops the innermost open tag name.
  \return  The name, or NULL if no tag is open.
*/
// 0x831BA4D8
char *XMLDebugDevice::pop()
{
    if (mTop < 1)
    {
        return NULL;
    }
    return mTagStack[--mTop];
}

/**
  \brief Pushes an open tag name (exits the program when tags nest deeper than 30).
  \param tag  The name (allocated through the framework's allocator).
*/
// 0x831BA508
void XMLDebugDevice::push(char *tag)
{
    if (mTop >= 30)
    {
        exit(-1);
    }
    mTagStack[mTop++] = tag;
}

} // namespace EATest
