// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Scope type traits: size, alignment and ParamType of each C++ type a scope parameter can hold, and
/// the table of the sizes and alignments by ParamType.

#ifndef SCOPE_SCOPETYPETRAITS_H
#define SCOPE_SCOPETYPETRAITS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scope.h"

namespace rw {
namespace math {
namespace vpu {

class Vector4;
class Matrix44;

} // namespace vpu
} // namespace math
} // namespace rw

namespace renderengine {

class Texture;
class SamplerState;

} // namespace renderengine

namespace Scope {

/// Size and alignment of one element of a parameter of type T in a scope, and its ParamType; only
/// the specializations below exist (their constants are COMDATs at 0x8203452C..0x8203457C).
template <typename T>
struct cScopeTypeTraits;

template <>
struct cScopeTypeTraits<bool>
{
    static const unsigned int mSize = 4;
    static const unsigned int mAlignment = 4;
    static const ParamType mTypeID = eBOOL;
};

template <>
struct cScopeTypeTraits<int>
{
    static const unsigned int mSize = 4;
    static const unsigned int mAlignment = 4;
    static const ParamType mTypeID = eINT;
};

template <>
struct cScopeTypeTraits<float>
{
    static const unsigned int mSize = 4;
    static const unsigned int mAlignment = 4;
    static const ParamType mTypeID = eFLOAT;
};

template <>
struct cScopeTypeTraits<rw::math::vpu::Vector4>
{
    static const unsigned int mSize = 16;
    static const unsigned int mAlignment = 16;
    static const ParamType mTypeID = eVECTOR4;
};

template <>
struct cScopeTypeTraits<rw::math::vpu::Matrix44>
{
    static const unsigned int mSize = 64;
    static const unsigned int mAlignment = 16;
    static const ParamType mTypeID = eMATRIX44;
};

template <>
struct cScopeTypeTraits<renderengine::Texture *>
{
    static const unsigned int mSize = 4;
    static const unsigned int mAlignment = 4;
    static const ParamType mTypeID = eTEXTURE;
};

template <>
struct cScopeTypeTraits<renderengine::SamplerState *>
{
    static const unsigned int mSize = 4;
    static const unsigned int mAlignment = 4;
    static const ParamType mTypeID = eSAMPLER;
};

/// Singleton table of the element size and alignment of each ParamType, filled from the
/// cScopeTypeTraits specializations (the types without one stay zero).
class cTypeInfoTable
{
public:
    /// Element size and alignment of one ParamType.
    struct tTypeInfo
    {
        unsigned int mSize;
        unsigned int mAlignment;
    };

private:
    cTypeInfoTable::tTypeInfo TypeInfo[32];

public:
    static cTypeInfoTable &Get();

    // 0x837754C8
    unsigned int GetTypeSize(ParamType type)
    {
        return TypeInfo[type].mSize;
    }

    unsigned int GetTypeAlignment(ParamType);

private:
    // 0x837754D8
    cTypeInfoTable()
    {
        TypeInfo[cScopeTypeTraits<bool>::mTypeID].mAlignment = cScopeTypeTraits<bool>::mAlignment;
        TypeInfo[cScopeTypeTraits<bool>::mTypeID].mSize = cScopeTypeTraits<bool>::mSize;
        TypeInfo[cScopeTypeTraits<int>::mTypeID].mAlignment = cScopeTypeTraits<int>::mAlignment;
        TypeInfo[cScopeTypeTraits<int>::mTypeID].mSize = cScopeTypeTraits<int>::mSize;
        TypeInfo[cScopeTypeTraits<float>::mTypeID].mAlignment = cScopeTypeTraits<float>::mAlignment;
        TypeInfo[cScopeTypeTraits<float>::mTypeID].mSize = cScopeTypeTraits<float>::mSize;
        TypeInfo[cScopeTypeTraits<rw::math::vpu::Vector4>::mTypeID].mAlignment = cScopeTypeTraits<rw::math::vpu::Vector4>::mAlignment;
        TypeInfo[cScopeTypeTraits<rw::math::vpu::Vector4>::mTypeID].mSize = cScopeTypeTraits<rw::math::vpu::Vector4>::mSize;
        TypeInfo[cScopeTypeTraits<rw::math::vpu::Matrix44>::mTypeID].mAlignment = cScopeTypeTraits<rw::math::vpu::Matrix44>::mAlignment;
        TypeInfo[cScopeTypeTraits<rw::math::vpu::Matrix44>::mTypeID].mSize = cScopeTypeTraits<rw::math::vpu::Matrix44>::mSize;
        TypeInfo[cScopeTypeTraits<renderengine::Texture *>::mTypeID].mAlignment = cScopeTypeTraits<renderengine::Texture *>::mAlignment;
        TypeInfo[cScopeTypeTraits<renderengine::Texture *>::mTypeID].mSize = cScopeTypeTraits<renderengine::Texture *>::mSize;
        TypeInfo[cScopeTypeTraits<renderengine::SamplerState *>::mTypeID].mAlignment = cScopeTypeTraits<renderengine::SamplerState *>::mAlignment;
        TypeInfo[cScopeTypeTraits<renderengine::SamplerState *>::mTypeID].mSize = cScopeTypeTraits<renderengine::SamplerState *>::mSize;
    }
};

} // namespace Scope

#endif // SCOPE_SCOPETYPETRAITS_H
