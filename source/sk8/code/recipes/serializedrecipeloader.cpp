// (c) Electronic Arts. All Rights Reserved.
/// \file
/// SerializedRecipeLoader: loads a packed create-a-skater recipe, sends it to the presentation and applies its player attributes.
#include "serializedrecipeloader.h"

#include "be/be_players.h"
#include "generated/eventsys/messages/cmsgmorphasset.h"
#include "generated/eventsys/messages/cmsgrenderandmorphcharacter.h"
#include "generated/eventsys/messages/cmsgusecacasskater.h"
#include "presentation/presentation.h"
#include "Util/ByteStream.h"

#include <math.h>
#include <string.h>

namespace Schema {

/**
  \brief Loads the packed recipe of a create-a-skater record.
  \param schemaName  Name of the recipe to create.
  \param recordData  The record: packed recipe, morph and physics tuning values, attributes.
  \param makeSkater  Make the recipe the local skater once it has loaded.
*/
// 0x82ECD348
#line 19
SerializedRecipeLoader::SerializedRecipeLoader(const char *schemaName, const Sk8::BE::CACRecordData &recordData, bool makeSkater)
    : CharacterRecipeLoader(), mCACData(recordData), mRecipeName(schemaName), mSetAsSkater(makeSkater)
{}

/**
  \brief Loads a packed recipe alone (no morph, tuning or attribute values).
  \param schemaName  Name of the recipe to create.
  \param data        The packed recipe.
  \param dataSize    Its size in bytes.
*/
// 0x82ECD4D0
#line 27
SerializedRecipeLoader::SerializedRecipeLoader(const char *schemaName, const void *data, unsigned int dataSize)
    : CharacterRecipeLoader(), mCACData(), mRecipeName(schemaName), mSetAsSkater(false) {
    mCACData.Reset();
    mCACData.recipeDatasize = dataSize;
    rw::core::stdc::MemCopy(mCACData.recipeData, data, dataSize);
}

/// Creates the recipe from the packed schema in the record.
// 0x82EDA968
#line 36
void SerializedRecipeLoader::LoadImpl()
{
    XCORE_ASSERT_MSG(mCACData.recipeDatasize != 0, "Loading Zero Sized Recipe!\n");

    Sk8::ByteStream bs;
    bs.Attach(mCACData.recipeData, mCACData.recipeDatasize);
    LoadSchemaFromByteStream(mRecipeName.c_str(), bs, kMemCategory_CharCAC);
}

/**
  \brief Fills the body morphs for the presentation: a pair of weights per body zone, the first for
         negative morph values (their magnitude), the second for positive ones.
  \param morphdata  Receives the morphs (slot OUTER_TORSO).
*/
// 0x82EB7EC8
#line 45
void SerializedRecipeLoader::GetBodyMorphsForPres(Sk8::tMorphInfo &morphdata) const
{
    int start = Sk8::BE::MZONE_BODYMUSCLE;
    int end = Sk8::BE::MZONE_BODYFATNESS;

    morphdata.eCACMorphSlot = Sk8::BE::OUTER_TORSO;

    int valueIndex = 0;
    int antiValueIndex = 0;
    float morphValue;


    for (int i = start; i <= end; ++i)
    {
        valueIndex = (i - start) * 2;
        antiValueIndex = valueIndex + 1;


        morphdata.vMorphVals[valueIndex] = 0.0f;
        morphdata.vMorphVals[antiValueIndex] = 0.0f;
        morphValue = GetMorphValue((Sk8::BE::MORPH_ZONES)i);
        if (morphValue < 0.0f)
        {
            morphdata.vMorphVals[valueIndex] = fabsf(morphValue);
        }
        else
        {
            morphdata.vMorphVals[antiValueIndex] = morphValue;
        }
    }
}

/**
  \brief Fills the head morphs for the presentation: each head zone's value, twice.
  \param morphdata  Receives the morphs (slot ROSTRAL).
*/
// 0x82EB7F90
#line 77
void SerializedRecipeLoader::GetHeadMorphsForPres(Sk8::tMorphInfo &morphdata) const
{
    morphdata.eCACMorphSlot = Sk8::BE::ROSTRAL;
    int start = Sk8::BE::MZONE_HEADSHAPE;
    int end = Sk8::BE::MZONE_TEMPLE;
    int valueIndex = 0;
    int antiValueIndex = 0;
    float morphValue;
    for (int i = start; i <= end; ++i)
    {
        valueIndex = (i - start) * 2;
        antiValueIndex = valueIndex + 1;
        morphValue = GetMorphValue((Sk8::BE::MORPH_ZONES)i);
        morphdata.vMorphVals[valueIndex] = morphValue;
        morphdata.vMorphVals[antiValueIndex] = morphValue;
    }
}

/// Once loaded, sends a create-a-character recipe with its morphs to the presentation and makes it a
/// skater there; applies the player attributes when the recipe is to be the local skater.
// 0x82EC1320
#line 98
void SerializedRecipeLoader::LoadCompleteImpl()
{
    if (GetRecipe()->GetCategory() == CharacterSchema::Category_CreateACharacter)
    {
        rw::math::vpu::Matrix44 transform;
        transform.SetIdentity();

        // Shipped as is: the recipe was already dereferenced by the category test above.
        XCORE_ASSERT_MSG(GetRecipe() != NULL, "ERROR: Serialized Recipe '%s': LoadComplete invoked but recipe is not registered in the asset manager!!!\n", mRecipeName.c_str());

        Sk8::tMorphInfo bodyMorphs;
        Sk8::tMorphInfo headMorphs;
        GetBodyMorphsForPres(bodyMorphs);
        GetHeadMorphsForPres(headMorphs);






        cMsgRenderAndMorphCharacter smsg(GetAssetID(), headMorphs, bodyMorphs, transform, Sk8::updateRecipe | Sk8::updateWithoutRender | Sk8::updateMorphs);
        Sk8::Presentation::Get()->GetBroadcaster().SendMsg(smsg);

        // Registers the recipe for the skater of this loader's peer.
        cMsgUseCaCAsSkater smsgUseasSkater(GetAssetID(), GetPeerID());
        Sk8::Presentation::Get()->GetBroadcaster().SendMsg(smsgUseasSkater);
    }


    if (mSetAsSkater)
    {
        ApplyAttributesImpl(0);
    }
}

/**
  \brief Sets the record's physics tuning values, hat, stance, style and gestures on a player
         (with no marquee character).
  \param playerId  The player.
*/
// 0x82EB8028
#line 135
void SerializedRecipeLoader::ApplyAttributesImpl(int playerId)
{
    Sk8::BE::PlayersBackEnd *players = static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    for (int setting = Sk8::BE::ePhysicsSetting_TruckTightness; setting < Sk8::BE::ePhysicsSetting_MAX; ++setting)
    {

        players->SetPhysicsSetting(playerId, (Sk8::BE::ePhysicsSettings)setting, GetPhysicsValue((Sk8::BE::ePhysicsSettings)setting));
    }

    players->SetHatType(playerId, mCACData.hatType);
    players->SetPlayerCharacter(playerId, eMarqueeRecipe_None);
    players->SetPlayerStance(playerId, mCACData.stance == Sk8::BE::eCACCharacterStance_Regular);
    players->SetPlayerStyle(playerId, mCACData.style);
    players->SetPlayerGestures(playerId, mCACData.gestures);
}

/// Sends the record's body and head morphs to the presentation (the recipe must be loaded).
// 0x82EC1570
#line 153
void SerializedRecipeLoader::UpdateMorphs()
{
    XCORE_ASSERT_MSG(GetAssetID() != assman::kNullAssetID, "Morph requested on character '%s' when its recipe is not loaded yet.", mRecipeName.c_str());

    Sk8::tMorphInfo morphdata;
    int start = Sk8::BE::MZONE_BODYMUSCLE;
    int end = Sk8::BE::MZONE_BODYFATNESS;


    morphdata.eCACMorphSlot = Sk8::BE::OUTER_TORSO;

    int valueIndex = 0;
    int antiValueIndex = 0;
    float morphValue;

    for (int i = start; i <= end; ++i)
    {
        valueIndex = (i - start) * 2;
        antiValueIndex = valueIndex + 1;


        morphdata.vMorphVals[valueIndex] = 0.0f;
        morphdata.vMorphVals[antiValueIndex] = 0.0f;
        morphValue = GetMorphValue((Sk8::BE::MORPH_ZONES)i);

        if (morphValue < 0.0f)
        {
            morphdata.vMorphVals[valueIndex] = fabsf(morphValue);
        }
        else
        {
            morphdata.vMorphVals[antiValueIndex] = morphValue;
        }
    }


    cMsgMorphAsset bodyMsg(GetAssetID(), morphdata);
    Sk8::Presentation::Get()->GetBroadcaster().SendMsg(bodyMsg);


    morphdata.eCACMorphSlot = Sk8::BE::ROSTRAL;
    start = Sk8::BE::MZONE_HEADSHAPE;
    end = Sk8::BE::MZONE_TEMPLE;
    for (int i = start; i <= end; ++i)
    {
        valueIndex = (i - start) * 2;
        antiValueIndex = valueIndex + 1;

        morphValue = GetMorphValue((Sk8::BE::MORPH_ZONES)i);
        morphdata.vMorphVals[valueIndex] = morphValue;
        morphdata.vMorphVals[antiValueIndex] = morphValue;
    }

    cMsgMorphAsset headMsg(GetAssetID(), morphdata);
    Sk8::Presentation::Get()->GetBroadcaster().SendMsg(headMsg);
}

} // namespace Schema
