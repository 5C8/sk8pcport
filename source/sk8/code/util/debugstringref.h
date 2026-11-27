// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::DebugStringRef: handle to an on-screen debug text line.

#ifndef UTIL_DEBUGSTRINGREF_H
#define UTIL_DEBUGSTRINGREF_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Render {
namespace Debug {

class DebugString;

} // namespace Debug
} // namespace Render

/// Handle to a debug text line owned by the debug manager (Render::Debug::DebugString). The name is the
/// line's label; SetValue rewrites the line as "label value units" and Enabled tells whether the line exists.
class DebugStringRef
{
    Render::Debug::DebugString *mRef;

public:
    DebugStringRef(const char *name);

    ~DebugStringRef();

    void SetValue(int value, const char *units);

    void SetValue(float value, int numDecimalPlaces, const char *units);

    void SetValue(const char *value);

    void Reset(const char *name);

    bool Enabled();
};

} // namespace Sk8

#endif // UTIL_DEBUGSTRINGREF_H
