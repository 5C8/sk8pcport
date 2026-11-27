// (c) Electronic Arts. All Rights Reserved.
/// \file
/// CACCharacterRecipeLoader: builds a create-a-character skater recipe from part selections and morphs it.
#include "caccharacterrecipeloader.h"

#include "be/cac/be_cac.h"
#include "be/cac/cacmorphparams.h"
#include "be/cac/cacpartdb.h"
#include "presentation/presentation.h"
#include "generated/eventsys/messages/cmsgmorphasset.h"

#include <math.h>
#include <string.h>

namespace Schema {

typedef SingletonHolder<Sk8::BE::CACPartDB, DynamicMemorySingletonTypeTraits<Sk8::BE::CACPartDB> > CACPartDBSingleton;

/**
  \brief Looks up the parts of the selection and takes the default value of every morph zone.
  \param name       Name of the recipe to create.
  \param cloneFlag  How the recipe clones the master recipe's instances.
  \param parts      The part chosen for each slot (kInvalidPartID: none).
*/
// 0x82ED2590
#line 22
CACCharacterRecipeLoader::CACCharacterRecipeLoader(const char *name, CharacterSchema::tInstanceCloneType cloneFlag, const eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts)
    : CharacterRecipeLoader(), mRecipeName(name), mCloneType(cloneFlag), mParts()
{
    eastl::map<Sk8::BE::PARTSLOT, Sk8::BE::_CACPartID>::const_iterator it = parts.begin();
    const eastl::map<Sk8::BE::PARTSLOT, Sk8::BE::_CACPartID>::const_iterator itEnd = parts.end();
    const Sk8::BE::CACPartDB &partDB = CACPartDBSingleton::Get();

    Sk8::BE::CACPart part;
    mParts.reserve(parts.size());
    for (; it != itEnd; ++it)
    {
        if (it->second != Sk8::BE::kInvalidPartID)
        {
            partDB.GetPart(part, it->second);
            mParts.push_back(part);
        }
    }


    Sk8::BE::CACMorphParams morphParams;
    morphParams.Init();
    for (int zone = Sk8::BE::MZONE_NONE; zone < Sk8::BE::TOTAL_MORPH_ZONES; ++zone)
    {
        if (!morphParams.GetMorphDefault(mMorphValues[zone], (Sk8::BE::MORPH_ZONES)zone))
        {
            mMorphValues[zone] = 0.0f;
        }
    }
}

/**
  \brief Creates the recipe from the CAC master recipe: one model and material variant per part's
         component.
*/
// 0x82ED79D8
#line 54
void CACCharacterRecipeLoader::LoadImpl()
{

    CharacterSchema *masterRecipe = Sk8::BE::CACBackEnd::GetCACMasterRecipe();
    XCORE_ASSERT_MSG(masterRecipe != NULL, "CAC Master schema not loaded but CAC character load requested.");

    xcore::xmap<Util::PooledString, eastl::pair<assman::cAssetID, assman::cAssetID>, 38, 0, eastl::less<Util::PooledString> > playerAssets;

    const Sk8::BE::CACPartDB &partDB = CACPartDBSingleton::Get();
    for (eastl::vector<Sk8::BE::CACPart>::const_iterator it = mParts.begin(), itEnd = mParts.end();
         it != itEnd; ++it)
    {
        const eastl::pair<assman::cAssetID, assman::cAssetID> model_modvariant = eastl::make_pair(it->GetModelID(), it->GetMaterialVariantID());
        playerAssets.insert(eastl::make_pair(partDB.ConvertToComponentString(it->GetSlot()), model_modvariant));
    }

    CreateRecipeByComponentModelAndMaterialVariant(masterRecipe, mRecipeName.c_str(), playerAssets, mCloneType);
}

/**
  \brief Sets one morph zone's value (sent to the presentation by UpdateMorphs).
  \param zone        The morph zone.
  \param morphValue  The slider value.
*/
// 0x82EB7E58
#line 75
void CACCharacterRecipeLoader::SetMorphValue(Sk8::BE::MORPH_ZONES zone, float morphValue)
{
    XCORE_ASSERT(zone < Sk8::BE::TOTAL_MORPH_ZONES);

    if (zone < Sk8::BE::TOTAL_MORPH_ZONES)
    {
        mMorphValues[zone] = morphValue;
    }
}

/// Sends the body and the head morph values to the presentation.
// 0x82EC36A0
void CACCharacterRecipeLoader::UpdateMorphs()
{
    UpdateBodyMorphs();
    UpdateHeadMorphs();
}

/// Sends the body morphs (muscle, fatness) of the outer torso to the presentation; each slider value
/// becomes a negative and a positive morph weight.
// 0x82EC0FA8
#line 95
void CACCharacterRecipeLoader::UpdateBodyMorphs() const
{
    Sk8::tMorphInfo morphdata;



    morphdata.eCACMorphSlot = Sk8::BE::OUTER_TORSO;

    // A negative slider value weights the first morph target of the zone, a positive one the second.
    float *morphVals = morphdata.vMorphVals;
    for (int zone = Sk8::BE::MZONE_BODYMUSCLE; zone <= Sk8::BE::MZONE_BODYFATNESS; morphVals += 2, ++zone)
    {






        const float value = mMorphValues[zone];
        morphVals[0] = 0.0f;
        morphVals[1] = 0.0f;
        if (value < 0.0f)
        {
            morphVals[0] = fabsf(value);
        }
        else
        {
            morphVals[1] = value;
        }
    }

    cMsgMorphAsset morphmsg(GetAssetID(), morphdata);
    Sk8::Presentation::Get()->GetBroadcaster().SendMsg(morphmsg);
}

/// Sends the head morphs (head shape to temple) of the head to the presentation; each slider value is
/// sent twice.
// 0x82EC1118
#line 132
void CACCharacterRecipeLoader::UpdateHeadMorphs() const
{
    Sk8::tMorphInfo morphdata;
    morphdata.eCACMorphSlot = Sk8::BE::ROSTRAL;

    // The binary unrolls this loop by 4 (2 passes); our /Ox compile unrolls it
    // fully (probably the LTCG build; same loads and stores).
    float *morphVals = morphdata.vMorphVals;
    for (int zone = Sk8::BE::MZONE_HEADSHAPE; zone < Sk8::BE::TOTAL_MORPH_ZONES; morphVals += 2, ++zone)
    {



        const float value = mMorphValues[zone];
        morphVals[0] = value;
        morphVals[1] = value;
    }

    cMsgMorphAsset morphmsg(GetAssetID(), morphdata);
    Sk8::Presentation::Get()->GetBroadcaster().SendMsg(morphmsg);
}

/**
  \brief Sends the morphs of the part a zone belongs to (body or head) to the presentation.
  \param zone  The morph zone that changed.
*/
// 0x82EC1290
#line 156
void CACCharacterRecipeLoader::UpdateMorphs(Sk8::BE::MORPH_ZONES zone)
{
    XCORE_ASSERT_MSG(GetRecipe() != NULL, "Morph requested when recipe is not loaded yet.");


    if (zone == Sk8::BE::MZONE_BODYFATNESS || zone == Sk8::BE::MZONE_BODYMUSCLE)
    {
        UpdateBodyMorphs();
    }
    else
    {
        UpdateHeadMorphs();
    }
}

} // namespace Schema
