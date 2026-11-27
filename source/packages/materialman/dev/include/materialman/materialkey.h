// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMaterialKey, the key that identifies a material class, and IMaterialResolver, which fills it in.

#ifndef MATERIALMAN_MATERIALKEY_H
#define MATERIALMAN_MATERIALKEY_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h> // NULL

namespace Scope {
class cScope;
} // namespace Scope

/// Key of a material class: kNumKeys 64-bit words, all zero for no class (mNullKey). The material
/// manager keeps one material scope per effect and key (cMaterialScopeHash).
class cMaterialKey
{
public:
    static const int kNumKeys = 2;
protected:
    __int64 mKeys[2];
    static cMaterialKey mNullKey;

public:
    /**
      \brief Compares the key words.
      \param rhs  The other key.
      \return     True when all kNumKeys words are equal.
    */
    // 0x8392DAD8
    bool operator==(const cMaterialKey &rhs) const
    {
        for (int i = 0; i < kNumKeys; ++i)
        {
            if (mKeys[i] != rhs.mKeys[i])
                return false;
        }

        return true;
    }

    // 0x82EDDDE8
    cMaterialKey()
    {
        for (int i = 0; i < kNumKeys; ++i)
            mKeys[i] = 0;
    }

    // 0x82EDDE10
    virtual ~cMaterialKey()
    {
    }

    // 0x8392DB18
    __int64 &operator[](int nSubscript)
    {
        return mKeys[nSubscript];
    }

    // 0x8392E980
    bool IsNULL()
    {
        return *this == mNullKey;
    }

    // 0x82EDDE28
    virtual const char *GetShader()
    {
        return NULL;
    }
};

/// Interface that computes the material key of a scope (cMaterialManager::SetMaterialClassResolver;
/// cAttribMaterialResolver implements it).
class IMaterialResolver
{
public:
    // 0x8392DB28
    virtual ~IMaterialResolver()
    {
    }

    virtual void Resolve(Scope::cScope *, cMaterialKey &) = 0;
};

#endif // MATERIALMAN_MATERIALKEY_H
