// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SerializedRecipeLoader: the character recipe loader of a packed recipe (online and saved create-a-skater data).

#ifndef RECIPES_SERIALIZEDRECIPELOADER_H
#define RECIPES_SERIALIZEDRECIPELOADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "characterrecipeloader.h"
#include "be/cac/be_cac_defines.h"
#include "main/simpres/presthreadmsgs.h"

namespace Schema {

/// Loads a recipe from a packed schema (a Sk8::BE::CACRecordData: the packed recipe, its morph and physics
/// tuning values), as SaveRecipes/LoadRecipes and online players use; can make the recipe the local skater.
class SerializedRecipeLoader : public CharacterRecipeLoader
{
    Sk8::BE::CACRecordData mCACData;
    eastl::fixed_string<char,128,1,eastl::allocator> mRecipeName;
    bool mSetAsSkater;

public:
    SerializedRecipeLoader(const char *schemaName, const void *data, unsigned int dataSize);

    SerializedRecipeLoader(const char *schemaName, const Sk8::BE::CACRecordData &recordData, bool makeSkater);

    // 0x82EB71D8
#line 43
    float GetMorphValue(Sk8::BE::MORPH_ZONES morphZone) const
    {
        XCORE_ASSERT(morphZone < Sk8::BE::TOTAL_MORPH_ZONES);
        return mCACData.morphes[morphZone];
    }

    // 0x82EB7258
#line 51
    float GetPhysicsValue(Sk8::BE::ePhysicsSettings physicsSetting) const
    {
        XCORE_ASSERT(physicsSetting < Sk8::BE::ePhysicsSetting_MAX);
        return mCACData.tuningValues[physicsSetting];
    }

private:
    virtual void LoadImpl();

    virtual void LoadCompleteImpl();

    virtual void ApplyAttributesImpl(int playerId);

    void LoadRecipe();

    void UpdateMorphs();

    void GetBodyMorphsForPres(Sk8::tMorphInfo &morphdata) const;

    void GetHeadMorphsForPres(Sk8::tMorphInfo &morphdata) const;

};

} // namespace Schema

#endif // RECIPES_SERIALIZEDRECIPELOADER_H
