// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CACPartsRecipeLoader: the character recipe loader of a set of create-a-character parts.

#ifndef RECIPES_CACPARTSRECIPELOADER_H
#define RECIPES_CACPARTSRECIPELOADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "characterrecipeloader.h"
#include "be/cac/be_cac_defines.h"

namespace Schema {

/// Loads a recipe made of the chosen create-a-character part of each slot (materials cloned from
/// the CAC master recipe; no morphs).
class CACPartsRecipeLoader : public CharacterRecipeLoader
{
    eastl::fixed_string<char,128,1,eastl::allocator> mRecipeName;
    eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> mParts;

public:
    CACPartsRecipeLoader(const char *name, const eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts);

private:
    virtual void LoadImpl();

    virtual void LoadCompleteImpl()
    {
    }

    virtual void ApplyAttributesImpl(int playerId)
    {
    }
};

} // namespace Schema

#endif // RECIPES_CACPARTSRECIPELOADER_H
