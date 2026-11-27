// (c) Electronic Arts. All Rights Reserved.
/// \file
/// SchemaReader: parses a recipe schema XML file into a new Schema::CharacterSchema.
#include "schemareader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xcore/containers/xfixed_hash_map.h"


#line 6
static const unsigned int kCompositeAssetHash = stringhash32("compositeasset");
static const unsigned int kComponentHash = stringhash32("comp");
static const unsigned int kModelHash = stringhash32("mod");
static const unsigned int kLODHash = stringhash32("lod");
static const unsigned int kMaterialHash = stringhash32("mat");
static const unsigned int kMaterialInstanceHash = stringhash32("matinst");
static const unsigned int kMaterialVariantHash = stringhash32("matvar");
static const unsigned int kShaderParamsHash = stringhash32("sp");
static const unsigned int kUserDataHash = stringhash32("ud");

typedef xcore::xmap<assman::cAssetID, Schema::tModel, 38, 0, eastl::less<assman::cAssetID> > ModelMap;
typedef xcore::xmap<unsigned char, Schema::tLod, 38, 0, eastl::less<unsigned char> > LodMap;
typedef xcore::xmap<assman::cAssetID, Schema::tMaterial, 38, 0, eastl::less<assman::cAssetID> > MaterialMap;
typedef xcore::xfixed_hash_map<Util::PooledString, Schema::tShaderParam, 38, 0, 4, 2, 1, xcore::hash<Util::PooledString>, eastl::equal_to<Util::PooledString>, 0> ShaderParamMap;

/// Starts with no schema, no current element and no clone type (set it before parsing).
// 0x82ED2F90
#line 35
SchemaReader::SchemaReader()
    : mSchema(NULL), mCurComponent(NULL), mCurModel(NULL), mCurLod(NULL), mCurLodLevel(0), mCurMaterial(NULL), mCurMaterialInstance(-1), mUserDataCallback(NULL), mInUserData(false), mCurComponentName(""), mCurModelAssetId(assman::kNullAssetID), mCurMaterialAssetId(assman::kNullAssetID), mCurMaterialVariantAssetId(assman::kNullAssetID), mCurModelKeyVals(), mCurMaterialUserDataKeyVals(), mMaterialUserDataKeyValsMap(), mMaterials(), mCurModelName(""), mCurMatVarName(""), mCloneType(Schema::CharacterSchema::CloneType_Undefined)
{}

/// The schema the last parse built (locked until the document ends).
// 0x82EB6900
#line 39
Schema::CharacterSchema *SchemaReader::GetSchema()
{
    return mSchema;
}

/// Creates the schema the document fills, with the reader's clone type, and locks it.
// 0x82ECF190
#line 44
void SchemaReader::StartDocument()
{
    XCORE_ASSERT(mCloneType != Schema::CharacterSchema::CloneType_Undefined);
    mSchema = new (kMemCategory_Recipe, "CharacterSchema", EA::Allocator::MEM_PERM) Schema::CharacterSchema(mCloneType);
    mSchema->Lock(__FILE__, __LINE__);




}

/// Marks the schema loaded and unlocks it.
// 0x82EBA948
#line 55
void SchemaReader::EndDocument()
{
    mSchema->SetState(Schema::CharacterSchema::schemaLoaded);
    mSchema->Unlock();
}

/**
  \brief Adds an element to the schema: the composite asset (schema name, version), a component, a model,
         a lod, a material, a material instance, a material variant, a shader parameter or user data.
         Errors in the recipe are reported and the element is ignored.
  \param tagname         The element's name.
  \param tagnamelen      Its length.
  \param attributes      Its attributes, in the order the schema writes them.
  \param attributeCount  The number of attributes.
*/
// 0x82ED7E98
#line 61
void SchemaReader::StartElement(const char *tagname, unsigned int tagnamelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{




    const unsigned int tagHash = stringhash32(tagname, tagnamelen);

    if (tagHash == kCompositeAssetHash)
    {
        Util::PooledString schemaName(attributes[0].value, attributes[0].valueLen);
        mSchema->SetSchemaName(schemaName.c_str());
        Util::PooledString versionString(attributes[4].value, attributes[4].valueLen);
        float version;
        sscanf(versionString.c_str(), "%f", &version);
        mSchema->SetVersion(version);
        XCORE_ASSERT(mSchema->GetVersion()>=5.0f);
        XCORE_ASSERT(mSchema->GetVersion()<6.0f);
    }
    else if (tagHash == kComponentHash)
    {
        Util::PooledString componentName(attributes[0].value, attributes[0].valueLen);
        mCurComponentName = componentName;
        mCurComponent = new (kMemCategory_Recipe, "tComponent", EA::Allocator::MEM_PERM) Schema::tComponent;

        mSchema->AddComponent(componentName.c_str(), mCurComponent);
    }
    else if (tagHash == kModelHash)
    {
        mCurModelKeyVals.clear();

        // Attributes: asset id, name.


        if (attributeCount == 0 || attributeCount <= 1)
        {
            XCORE_SPAM("-- RECIPE ERROR -- model without asset id or name: recipe (%s::%s)\n", mSchema->GetSchemaName(), mSchema->GetInstanceName());
            return;
        }

        Util::PooledString assetIdString(attributes[0].value, attributes[0].valueLen);
        const assman::cAssetID modelID = CreateAssetID(assetIdString.c_str());

        mCurModelName = Util::PooledString(attributes[1].value, attributes[1].valueLen);

        XCORE_ASSERT(mCurComponent);
        if (mCurComponent->models.find(modelID)
            == mCurComponent->models.end())
        {
            Schema::tModel model;
            mCurComponent->models[modelID] = model;
            mCurModel = &mCurComponent->models[modelID];
            mCurModelAssetId = modelID;
        }
        else
        {
            XCORE_SPAM("-- RECIPE ERROR -- trying to add another model with the same asset id (%s): recipe (%s::%s)\n", assetIdString.c_str(), mSchema->GetSchemaName(), mSchema->GetInstanceName());
        }
    }
    else if (tagHash == kLODHash)
    {
        if (mCurModel == NULL)
        {
            XCORE_SPAM("-- RECIPE ERROR -- lod outside of model, possible cause is previous errors (such as duplicate models): recipe (%s::%s)\n", mSchema->GetSchemaName(), mSchema->GetInstanceName());
            return;
        }

        // Attributes: lod index, asset id, arena asset id.



        Util::PooledString lodIndexString(attributes[0].value, attributes[0].valueLen);
        const int lodindex_int = atoi(lodIndexString.c_str());
        XCORE_ASSERT(lodindex_int >= 0 && lodindex_int < 256);
        const unsigned char lodidx = static_cast<unsigned char>(lodindex_int);

        Util::PooledString assetIdString(attributes[1].value, attributes[1].valueLen);
        const assman::cAssetID lodAssetID = CreateAssetID(assetIdString.c_str());

        Util::PooledString arenaIdString(attributes[2].value, attributes[2].valueLen);
        const assman::cAssetID arenaAssetID = CreateAssetID(arenaIdString.c_str());

        if (mCurModel->lods.find(lodidx)
            == mCurModel->lods.end())
        {
            Schema::tLod lod;
            lod.assetid = lodAssetID;
            lod.arenaassetid = arenaAssetID;
            lod.loadedassetid = assman::kNullAssetID;
            lod.p_instance = NULL;
            lod.p_instanceCloneResources = NULL;
            mCurModel->lods[lodidx] = lod;
            mCurLod = &mCurModel->lods[lodidx];
            mCurLodLevel = lodidx;
        }
        else
        {
            XCORE_SPAM("-- RECIPE ERROR -- trying to add another lod with the same index (%u): recipe (%s::%s)\n", lodidx, mSchema->GetSchemaName(), mSchema->GetInstanceName());
        }
    }
    else if (tagHash == kMaterialHash)
    {
        mCurMaterialUserDataKeyVals.clear();
        // The asset id is read before the attribute count is checked (shipped as is).
        Util::PooledString assetIdString(attributes[0].value, attributes[0].valueLen);
        const assman::cAssetID materialID = CreateAssetID(assetIdString.c_str());
        if (attributeCount < 1)
        {
            XCORE_SPAM("-- RECIPE ERROR -- trying to add a material with no asset id: recipe (%s::%s)\n", mSchema->GetSchemaName(), mSchema->GetInstanceName());
            return;
        }
        Schema::tMaterial mat;
        if (mMaterials.find(materialID)

            != mMaterials.end())
        {
            XCORE_SPAM("-- RECIPE ERROR -- trying to add another material with the same assetid (%s): recipe (%s::%s)\n", assetIdString.c_str(), mSchema->GetSchemaName(), mSchema->GetInstanceName());
            return;
        }

        mMaterials[materialID] = mat;

        mCurMaterial = &mMaterials[materialID];
        mCurMaterialAssetId = materialID;

    }
    else if (tagHash == kMaterialInstanceHash)
    {
        if (mCurLod == NULL)
        {
            XCORE_SPAM("-- RECIPE ERROR -- materialinstance outside of lod, possible cause is previous errors (such as duplicate lod): recipe (%s::%s)\n", mSchema->GetSchemaName(), mSchema->GetInstanceName());
            return;
        }

        // A new, empty material instance of the current lod; its variants follow.
        Schema::tMaterialInstance mi;
        mCurLod->materialinstances.push_back(mi);

        mCurMaterialInstance = mCurLod->materialinstances.size() - 1;
    }
    else if (tagHash == kMaterialVariantHash)
    {
        if (mCurLod == NULL)
        {
            XCORE_SPAM("-- RECIPE ERROR -- materialvariant outside of lod, possible cause is previous errors (such as duplicate lod): recipe (%s::%s)\n", mSchema->GetSchemaName(), mSchema->GetInstanceName());
            return;
        }

        // Attributes: asset id of the material, variant name.
        mCurMatVarName = Util::PooledString(attributes[1].value, attributes[1].valueLen);

        MaterialMap::iterator materialIt, variantIt;
        Util::PooledString assetIdString(attributes[0].value, attributes[0].valueLen);
        const assman::cAssetID variantID = CreateAssetID(assetIdString.c_str());
        materialIt = mMaterials.find(variantID);

        if (materialIt == mMaterials.end())
        {
            XCORE_SPAM("-- RECIPE ERROR -- trying to add a material variant of an unknown material (%s): recipe (%s::%s)\n", assetIdString.c_str(), mSchema->GetSchemaName(), mSchema->GetInstanceName());
            return;
        }
        // A duplicate is reported, then overwritten.
        variantIt = mCurLod->materialinstances[mCurMaterialInstance].materialVariants.find(variantID);

        if (variantIt != mCurLod->materialinstances[mCurMaterialInstance].materialVariants.end())
        {
            XCORE_SPAM("-- RECIPE ERROR -- adding a duplicate material variant (%s) to the same material instance: recipe (%s::%s)\n", assetIdString.c_str(), mSchema->GetSchemaName(), mSchema->GetInstanceName());
        }


        mCurLod->materialinstances[mCurMaterialInstance].materialVariants[variantID] = materialIt->second;
        mCurMaterialVariantAssetId = variantID;
    }
    else if (tagHash == kShaderParamsHash)
    {
        if (mCurMaterial == NULL)
        {
            XCORE_SPAM("-- RECIPE ERROR -- shader param outside of material, possible cause is previous errors (such as duplicate material): recipe (%s::%s)\n", mSchema->GetSchemaName(), mSchema->GetInstanceName());
            return;
        }

        // Attributes: asset id, parameter name.


        Util::PooledString assetIdString(attributes[0].value, attributes[0].valueLen);
        const assman::cAssetID paramAssetID = CreateAssetID(assetIdString.c_str());
        Util::PooledString paramName(attributes[1].value, attributes[1].valueLen);

        ShaderParamMap::const_iterator paramIt = mCurMaterial->shaderparams.find(paramName);
        if (paramIt == mCurMaterial->shaderparams.end())
        {
            Schema::tShaderParam param;
            param.assetid = paramAssetID;
            param.loadedassetid = assman::kNullAssetID;
            mCurMaterial->shaderparams[paramName] = param;
        }
        else
        {
            XCORE_SPAM("-- RECIPE ERROR -- trying to add another shaderparam with the same name (%s): recipe (%s::%s)\n", paramName.c_str(), mSchema->GetSchemaName(), mSchema->GetInstanceName());
        }
    }
    else if (tagHash == kUserDataHash)
    {
        mInUserData = true;
        if (mUserDataCallback != NULL)
        {
            if (mCurModelKeyVals.size() > 0)
            {
                XCORE_SPAM("-- RECIPE ERROR -- two userdata tags in a row? recipe (%s::%s)\n", mSchema->GetSchemaName(), mSchema->GetInstanceName());
            }
        }
    }
    // Inside userdata every element is a key (its name) and value (its first attribute) of the current
    // material or model.
    else if (mInUserData)
    {
        if (mUserDataCallback == NULL)
        {
            return;
        }
        if (mCurMaterial != NULL)
        {
            Util::PooledString key(tagname, tagnamelen);
            if (mCurMaterialUserDataKeyVals.find(key)
                == mCurMaterialUserDataKeyVals.end())
            {
                Util::PooledString value(attributes[0].value, attributes[0].valueLen);
                mCurMaterialUserDataKeyVals[key] = value;
            }
            else
            {
                XCORE_SPAM("-- RECIPE ERROR -- trying to add duplicate userdata (%s): recipe (%s::%s)\n", key.c_str(), mSchema->GetSchemaName(), mSchema->GetInstanceName());
            }
        }
        else if (mCurModel != NULL)
        {
            Util::PooledString key(tagname, tagnamelen);
            if (mCurModelKeyVals.find(key)
                == mCurModelKeyVals.end())
            {
                Util::PooledString value(attributes[0].value, attributes[0].valueLen);
                mCurModelKeyVals[key] = value;
            }
            else
            {
                XCORE_SPAM("-- RECIPE ERROR -- trying to add duplicate userdata (%s): recipe (%s::%s)\n", key.c_str(), mSchema->GetSchemaName(), mSchema->GetInstanceName());
            }
        }
        else
        {
            XCORE_SPAM("-- RECIPE ERROR -- userdata tag outside of a model or material variant, ignoring: recipe (%s::%s)\n", mSchema->GetSchemaName(), mSchema->GetInstanceName());
        }
    }
    else
    {
        Util::PooledString tag(tagname, tagnamelen);
        XCORE_SPAM("-- RECIPE ERROR -- unknown recipe tag (%s), ignoring: recipe (%s::%s)\n", tag.c_str(), mSchema->GetSchemaName(), mSchema->GetInstanceName());
    }

}

/**
  \brief Closes an element: clears the current component, model, lod, material or material instance, and
         hands the user data gathered for a model or for a lod 0 material variant to the user data callback.
  \param tagname     The element's name.
  \param tagnamelen  Its length.
*/
// 0x82ED1F20
#line 321
void SchemaReader::EndElement(const char *tagname, unsigned int tagnamelen)
{




    const unsigned int tagHash = stringhash32(tagname, tagnamelen);

    if (tagHash == kUserDataHash)
    {
        // A model's user data ends with its userdata element; a material's is kept until the material
        // ends (see below).
        mInUserData = false;



        if (mUserDataCallback != NULL && mCurModel != NULL)
        {
            XCORE_ASSERT(mCurModelAssetId != assman::kNullAssetID);
            SchemaManager::tUserData userdata;
            userdata.mSlot = mCurComponentName;
            userdata.mModel = mCurModelAssetId;
            userdata.mMaterialVariant = assman::kNullAssetID;
            userdata.mKeyVals = mCurModelKeyVals;
            mUserDataCallback(userdata);
        }
    }
    else if (tagHash == kComponentHash)
    {
        mCurComponent = NULL;
    }
    else if (tagHash == kModelHash)
    {
        mCurModel = NULL;
        mCurModelAssetId = assman::kNullAssetID;
    }
    else if (tagHash == kLODHash)
    {
        mCurLod = NULL;
        mCurLodLevel = 0;
    }
    else if (tagHash == kMaterialHash)
    {
        mCurMaterial = NULL;

        if (mUserDataCallback != NULL)
        {
            if (mCurMaterialUserDataKeyVals.size() > 0)
            {
                // Kept by material asset id for the material variants that use the material.
                XCORE_ASSERT(mCurMaterialAssetId != assman::kNullAssetID);
                XCORE_ASSERT(mMaterialUserDataKeyValsMap.find(mCurMaterialAssetId) == mMaterialUserDataKeyValsMap.end());
                mMaterialUserDataKeyValsMap[mCurMaterialAssetId] = mCurMaterialUserDataKeyVals;
            }
        }
    }
    else if (tagHash == kMaterialVariantHash)
    {
        if (mCurLod == NULL)
        {
            XCORE_SPAM("-- RECIPE ERROR -- materialvariant outside of lod, check for previous errors (such as duplicate lods) or your recipe structure (%s::%s)\n", mSchema->GetSchemaName(), mSchema->GetInstanceName());
            return;
        }
        if (mUserDataCallback != NULL)
        {
            XCORE_ASSERT(mCurMaterialVariantAssetId != assman::kNullAssetID);

            if (mCurLodLevel == 0)
            {
                MaterialUserDataMap::iterator it;
                it = mMaterialUserDataKeyValsMap.find(mCurMaterialVariantAssetId);

                if (it != mMaterialUserDataKeyValsMap.end())
                {
                    XCORE_ASSERT(mCurModel);
                    XCORE_ASSERT(mCurModelAssetId != assman::kNullAssetID);
                    SchemaManager::tUserData userdata;
                    userdata.mSlot = mCurComponentName;
                    userdata.mModel = mCurModelAssetId;
                    userdata.mMaterialVariant = mCurMaterialVariantAssetId;
                    userdata.mKeyVals = it->second;
                    userdata.mKeyVals["model"] = mCurModelName;
                    userdata.mKeyVals["materialvariant"] = mCurMatVarName;
                    mUserDataCallback(userdata);
                }
            }
        }

        mCurMaterialVariantAssetId = assman::kNullAssetID;
    }
    else if (tagHash == kMaterialInstanceHash)
    {
        mCurMaterialInstance = -1;

    }
}

// 0x82EB6930
#line 416
void SchemaReader::Cdata(const char *data, unsigned int datalen)
{
}

// 0x82EB6938
#line 419
unsigned int SchemaReader::GetErrorCount() const
{
    return 0;
}

// 0x82EB6948
#line 423
void SchemaReader::Characters(const char *characters, unsigned int charLen)
{
}

/**
  \brief Converts a hexadecimal digit to its value.
  \param chHex  The digit (0-9, a-f, A-F).
  \return       Its value; asserts and returns 0 for any other character.
*/
// 0x82EB6950
#line 429
char HexCharToInt(const char chHex)
{
    if (chHex >= '0' && chHex <= '9')
        return chHex - '0';
    if (chHex >= 'a' && chHex <= 'f')
        return chHex - 'a' + 10;
    if (chHex >= 'A' && chHex <= 'F')
        return chHex - 'A' + 10;
    XCORE_ASSERT(false);
    return 0;
}

/**
  \brief Makes an asset id from its text in a schema: "0x" and 16 hexadecimal digits, most significant
         first.
  \param pszGuid  The text.
  \return         The asset id; for any other text, the id of the empty name.
*/
// 0x82EB6A38
#line 445
assman::cAssetID CreateAssetID(const char *pszGuid)
{
    if (pszGuid == NULL || strlen(pszGuid) != 18 || pszGuid[0] != '0' || pszGuid[1] != 'x')
        return assman::cAssetID("");













    unsigned __int64 assetID = assman::kInvalidAssetID;
    unsigned char *idBytes = reinterpret_cast<unsigned char *>(&assetID);
    idBytes[0] = 16 * HexCharToInt(pszGuid[2]) | HexCharToInt(pszGuid[3]);
    idBytes[1] = 16 * HexCharToInt(pszGuid[4]) | HexCharToInt(pszGuid[5]);
    idBytes[2] = 16 * HexCharToInt(pszGuid[6]) | HexCharToInt(pszGuid[7]);
    idBytes[3] = 16 * HexCharToInt(pszGuid[8]) | HexCharToInt(pszGuid[9]);
    idBytes[4] = 16 * HexCharToInt(pszGuid[10]) | HexCharToInt(pszGuid[11]);
    idBytes[5] = 16 * HexCharToInt(pszGuid[12]) | HexCharToInt(pszGuid[13]);
    idBytes[6] = 16 * HexCharToInt(pszGuid[14]) | HexCharToInt(pszGuid[15]);
    idBytes[7] = 16 * HexCharToInt(pszGuid[16]) | HexCharToInt(pszGuid[17]);


    return assman::cAssetID(assetID);
}
