// (c) Electronic Arts. All Rights Reserved.
/// \file
/// CACPartsRecipeLoader: builds a recipe from create-a-character part selections (no morphs).
#include "cacpartsrecipeloader.h"

#include "be/cac/cacpartdb.h"
#include "scaffold/util/singletonholder.h"

namespace Schema {

typedef SingletonHolder<Sk8::BE::CACPartDB, DynamicMemorySingletonTypeTraits<Sk8::BE::CACPartDB> > CACPartDBSingleton;

/**
  \brief Copies the part selection.
  \param name   Name of the recipe to create.
  \param parts  The part chosen for each slot.
*/
// 0x82ECD568
CACPartsRecipeLoader::CACPartsRecipeLoader(const char *name, const eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts)
    : CharacterRecipeLoader()
    , mRecipeName(name)
    , mParts()
{

    for (eastl::map<Sk8::BE::PARTSLOT, Sk8::BE::_CACPartID>::const_iterator it = parts.begin(); it != parts.end(); ++it)
    {
        mParts.insert(eastl::make_pair(it->first, it->second));
    }
}

/**
  \brief Creates the recipe from the CAC master recipe (materials cloned): one model and material
         variant per part's component.
*/
// 0x82ED7C30
#line 33
void CACPartsRecipeLoader::LoadImpl()
{

    xcore::xmap<Util::PooledString, eastl::pair<assman::cAssetID, assman::cAssetID>, 38, 0, eastl::less<Util::PooledString> > playerAssets;

    Sk8::BE::CACPartDB &partDB = CACPartDBSingleton::Get();
    CharacterSchema *masterRecipe = partDB.GetMasterRecipe();

    XCORE_ASSERT_MSG(masterRecipe != NULL, "CAC Master schema not loaded but CAC parts load was requested.");

    for (eastl::map<Sk8::BE::PARTSLOT, Sk8::BE::_CACPartID>::const_iterator it = mParts.begin();
         it != mParts.end(); ++it)
    {
        const eastl::pair<assman::cAssetID, assman::cAssetID> model_modvariant = eastl::make_pair(it->second.model(), it->second.material());
        playerAssets.insert(eastl::make_pair(partDB.ConvertToComponentString(it->first), model_modvariant));
    }

    CreateRecipeByComponentModelAndMaterialVariant(masterRecipe, mRecipeName.c_str(), playerAssets, CharacterSchema::CloneType_MaterialClone);
}

} // namespace Schema
