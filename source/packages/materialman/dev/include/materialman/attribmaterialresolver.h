// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAttribMaterialKey, a material key that names an attribute collection, and cAttribMaterialResolver,
/// which points a scope's parameters at that collection's attribute data.

#ifndef MATERIALMAN_ATTRIBMATERIALRESOLVER_H
#define MATERIALMAN_ATTRIBMATERIALRESOLVER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "materialkey.h"

namespace Attrib {
class Instance;
} // namespace Attrib

/// Material key naming an attribute collection: mKeys[0] is the attribute class key, mKeys[1] the
/// collection key. The shader is the collection's "shader" attribute.
class cAttribMaterialKey : public cMaterialKey
{
public:
    // 0x82EDDED0
    cAttribMaterialKey()
    {
    }

    // 0x82EDDE98
    cAttribMaterialKey(const unsigned __int64 &ClassKey, const unsigned __int64 &CollectionKey)
    {
        mKeys[0] = ClassKey;
        mKeys[1] = CollectionKey;
    }

    virtual const char *GetShader();
};

/// Material resolver for attribute materials (a singleton, Get): for a scope and a cAttribMaterialKey,
/// points every parameter of the scope that the key's collection has an attribute for at the
/// attribute's data.
class cAttribMaterialResolver : public IMaterialResolver
{
public:
    virtual void Resolve(Scope::cScope *scope, cMaterialKey &MKey);

    static cAttribMaterialResolver &Get();

private:
    void ResolveAttribData(Scope::cScope *scope, Attrib::Instance &instance);

    // 0x8392E9C8
    cAttribMaterialResolver()
    {
    }
};

#endif // MATERIALMAN_ATTRIBMATERIALRESOLVER_H
