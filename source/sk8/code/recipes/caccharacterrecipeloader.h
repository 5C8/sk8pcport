// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CACCharacterRecipeLoader: the character recipe loader of a create-a-character skater.

#ifndef RECIPES_CACCHARACTERRECIPELOADER_H
#define RECIPES_CACCHARACTERRECIPELOADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "characterrecipeloader.h"
#include "be/cac/cacpart.h"

namespace Schema {

/// Loads a create-a-character skater: builds its recipe from the CAC master recipe and the chosen
/// part of each slot, and keeps the morph slider values it sends to the presentation.
class CACCharacterRecipeLoader : public CharacterRecipeLoader
{
    eastl::fixed_string<char,128,1,eastl::allocator> mRecipeName;
    CharacterSchema::tInstanceCloneType mCloneType;
    eastl::vector<Sk8::BE::CACPart,eastl::allocator> mParts;
    float mMorphValues[11];

public:
    CACCharacterRecipeLoader(const char *name, CharacterSchema::tInstanceCloneType cloneFlag, const eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts);

    void SetMorphValue(Sk8::BE::MORPH_ZONES zone, float morphValue);

    float GetMorphValue(Sk8::BE::MORPH_ZONES zone) const
    {
        return mMorphValues[zone];
    }

    void UpdateMorphs();

    void UpdateMorphs(Sk8::BE::MORPH_ZONES zone);

private:
    virtual void LoadImpl();

    virtual void LoadCompleteImpl()
    {
    }

    virtual void ApplyAttributesImpl(int playerId)
    {
    }

    void UpdateBodyMorphs() const;

    void UpdateHeadMorphs() const;
};

} // namespace Schema

#endif // RECIPES_CACCHARACTERRECIPELOADER_H
