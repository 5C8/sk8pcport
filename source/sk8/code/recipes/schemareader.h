// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SchemaReader: the XML reader that builds a CharacterSchema from a recipe schema file.

#ifndef RECIPES_SCHEMAREADER_H
#define RECIPES_SCHEMAREADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "schemamanager.h"

namespace rw {
namespace core {
namespace xml {

struct Attribute;

} // namespace xml
} // namespace core
} // namespace rw

/// XML callback that parses a recipe schema (components, models, lods, materials, user data) into a new
/// Schema::CharacterSchema; SchemaManager runs it over each schema file it loads.
class SchemaReader : public rw::core::xml::ICallback
{
    typedef eastl::map<assman::cAssetID,eastl::map<Util::PooledString,Util::PooledString,eastl::less<Util::PooledString>,eastl::allocator>,eastl::less<assman::cAssetID>,eastl::allocator> MaterialUserDataMap;
    void *mData;
    Schema::CharacterSchema *mSchema;
    Schema::tComponent *mCurComponent;
    Schema::tModel *mCurModel;
    Schema::tLod *mCurLod;
    unsigned char mCurLodLevel;
    Schema::tMaterial *mCurMaterial;
    int mCurMaterialInstance;
    void (*mUserDataCallback)(SchemaManager::tUserData &);
    bool mInUserData;
    Util::PooledString mCurComponentName;
    assman::cAssetID mCurModelAssetId;
    assman::cAssetID mCurMaterialAssetId;
    assman::cAssetID mCurMaterialVariantAssetId;
    eastl::map<Util::PooledString,Util::PooledString,eastl::less<Util::PooledString>,eastl::allocator> mCurModelKeyVals;
    eastl::map<Util::PooledString,Util::PooledString,eastl::less<Util::PooledString>,eastl::allocator> mCurMaterialUserDataKeyVals;
    eastl::map<assman::cAssetID,eastl::map<Util::PooledString,Util::PooledString,eastl::less<Util::PooledString>,eastl::allocator>,eastl::less<assman::cAssetID>,eastl::allocator> mMaterialUserDataKeyValsMap;
    xcore::xmap<assman::cAssetID,Schema::tMaterial,38,0,eastl::less<assman::cAssetID> > mMaterials;
    Util::PooledString mCurModelName;
    Util::PooledString mCurMatVarName;
    Schema::CharacterSchema::tInstanceCloneType mCloneType;

public:
    SchemaReader();

    Schema::CharacterSchema *GetSchema();

    void SetUserDataCallback(void (*callback)(SchemaManager::tUserData &))
    {
        mUserDataCallback = callback;
    }

    void SetTInstanceCloneType(Schema::CharacterSchema::tInstanceCloneType cloneType)
    {
        mCloneType = cloneType;
    }

private:
    virtual void StartDocument();

    virtual void EndDocument();

    virtual void StartElement(const char *tagname, unsigned int tagnamelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

    virtual void EndElement(const char *tagname, unsigned int tagnamelen);

    virtual void Cdata(const char *data, unsigned int datalen);

    virtual unsigned int GetErrorCount() const;

    virtual void Characters(const char *characters, unsigned int charLen);

};

char HexCharToInt(const char chHex);

assman::cAssetID CreateAssetID(const char *result);

#endif // RECIPES_SCHEMAREADER_H
