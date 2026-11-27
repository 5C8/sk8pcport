// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::DebugStringRef: handle to an on-screen debug text line owned by the debug manager.

#include "debugstringref.h"

#include "debug/manager.h"
#include "render/debugobjects.h"
#include "scaffold/util/singletonholder.h"

namespace Sk8 {

typedef SingletonHolder<Debug::Manager, DynamicMemorySingletonTypeTraits<Debug::Manager> > DebugManagerSingleton;

/// Size of the buffers the values are formatted in.
enum { kValueBufferSize = 64 };

/**
  \brief Acquires the debug text line labelled name (none when name is NULL or empty).
*/
// 0x830BEB40
DebugStringRef::DebugStringRef(const char *name)
: mRef(NULL)
{
    Reset(name);
}

/**
  \brief Releases the debug text line.
*/
// 0x830BEB88
DebugStringRef::~DebugStringRef()
{
    Reset(NULL);
}

/**
  \brief Shows a float value with the given number of decimal places and units.
*/
// 0x830BAFC0
void DebugStringRef::SetValue(float value, int numDecimalPlaces, const char *units)
{
    // The format ("%.<n>f <units>") is built first, then the value formatted with it.
    char format[kValueBufferSize];
    rw::core::stdc::Snprintf(format, kValueBufferSize, "%%.%df %s", numDecimalPlaces, units);
    char text[kValueBufferSize];
    rw::core::stdc::Snprintf(text, kValueBufferSize, format, value);
    if (mRef != NULL)
        mRef->SetValue(text);
}

/**
  \brief Shows an integer value with units.
*/
// 0x830BB0A8
void DebugStringRef::SetValue(int value, const char *units)
{
    char text[kValueBufferSize];
    rw::core::stdc::Snprintf(text, kValueBufferSize, "%d %s", value, units);
    if (mRef != NULL)
        mRef->SetValue(text);
}

/**
  \brief Shows a text value.
*/
// 0x830B2AA8
void DebugStringRef::SetValue(const char *value)
{
    if (mRef != NULL)
    {
        mRef->SetValue(value);
    }
}

/**
  \brief Releases the current debug text line and acquires the one labelled name (none when name is NULL or empty).
*/
// 0x830BB158
void DebugStringRef::Reset(const char *name)
{
    if (mRef != NULL)
    {
        DebugManagerSingleton::Get().ReleaseTextString(mRef);
        mRef = NULL;
    }

    if (name != NULL && name[0] != 0)
    {
        mRef = DebugManagerSingleton::Get().AquireTextString(name);
    }
}

/**
  \brief Whether a debug text line is held.
*/
// 0x830A2B58
bool DebugStringRef::Enabled()
{
    return mRef != 0;
}

} // namespace Sk8
