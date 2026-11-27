// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AttribSysUtils: helpers over the attribute system: list the collections of a class (all or leaf only),
/// test descendant relations between collections, convert keys to and from strings, and convert an
/// Attrib vector to a vpu Vector4.

#ifndef SCAFFOLD_ATTRIB_ATTRIBSYSUTILS_H
#define SCAFFOLD_ATTRIB_ATTRIBSYSUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/allocator.h"
#include "EASTL/vector.h"

namespace Attrib {

class Class;

namespace Types {

struct Vector4;

} // namespace Types
} // namespace Attrib

namespace rw {
namespace math {
namespace vpu {

class Vector4;

} // namespace vpu
} // namespace math
} // namespace rw

namespace AttribSysUtils {

void GetCollections(unsigned __int64 classKey, eastl::vector<unsigned __int64,eastl::allocator> &keyVector);

void GetCollections(unsigned __int64 classKey, unsigned __int64 descendantFilter, eastl::vector<unsigned __int64,eastl::allocator> &keyVector);

void GetLeafCollections(unsigned __int64 classKey, eastl::vector<unsigned __int64,eastl::allocator> &keyVector);

void GetLeafCollections(unsigned __int64 classKey, unsigned __int64 descendantFilter, eastl::vector<unsigned __int64,eastl::allocator> &keyVector);

bool IsDescendantOf(unsigned __int64 classKey, unsigned __int64 testKey, unsigned __int64 ancestorKey);

bool IsDescendantOf(const Attrib::Class &attribClass, unsigned __int64 testKey, unsigned __int64 ancestorKey);

void KeyToString(unsigned __int64 key, char *bufferOut);

void StringToKey(const char *stringKey, unsigned __int64 &keyOut);

rw::math::vpu::Vector4 ConvertAttribVector4(const Attrib::Types::Vector4 &attribVector);

} // namespace AttribSysUtils

#endif // SCAFFOLD_ATTRIB_ATTRIBSYSUTILS_H
