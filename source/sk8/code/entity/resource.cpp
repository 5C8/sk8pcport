// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Resource: the UCOM object every simulation entity is.

#include "resource.h"

namespace Sk8 {

// 0x82A41068
Resource::Resource()
    : UCOM::Object(0)
{
}

// 0x82A410C0
// UCOM::Object's destructor asserts that every interface was destroyed before.
Resource::~Resource()
{
}

} // namespace Sk8
