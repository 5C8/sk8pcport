// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::CACPartDB: the create-a-character parts database (the parts of every part slot, their
/// string table and the master character recipe), with part lookups by ID, slot, brand and attribute.

#ifndef BE_CAC_CACPARTDB_H
#define BE_CAC_CACPARTDB_H

#if defined _MSC_VER
    #pragma once
#endif

#include "cacpart.h"
#include "assman/assetloader.h"
#include "EASTL/fixed_map.h"
#include "xcore/containers/xfixed_string.h"

namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {
namespace BE {

/// The asset request callback of the master character recipe: CACPartDB sets mLoading before it
/// asks the SchemaManager to load (true) or unload (false) the recipe, and OnComplete passes the
/// result on to CACPartDB::CharacterRecipeLoaded or CharacterRecipeUnloaded accordingly.
class CACPartDBSchemaLoadedCallback : public assman::cAssetRequestCallback
{
public:
    volatile bool mLoading;

    // 0x838E8070
    CACPartDBSchemaLoadedCallback()
    {
    }

    virtual void OnComplete(assman::cAssetID assetID);
};

/// The parts database: the parts file (a PartsFileHeader with each slot's part count and first part,
/// then the CACPart records), the string table their attributes refer to by hash, and the master
/// character recipe (Schema::CharacterSchema). Loaded and unloaded in steps (eDBStatus).
class CACPartDB
{
public:
    /// The start of the parts file: the number of parts, and per part slot its count and the index
    /// of its first part.
    struct PartsFileHeader
    {
        unsigned int totalParts;
        unsigned int count[14];
        unsigned int offsets[14];
    };

    /// One entry of the string table: a string and its hash.
    struct StringInfo
    {
        unsigned int hash;
        const char *str;
    };

    /// Where the database is in loading or unloading.
    enum eDBStatus
    {
        eDBStatus_Unloaded = 0,
        eDBStatus_Loading = 1,
        eDBStatus_Loaded = 2,
        eDBStatus_Unloading = 3,
    };

    static const unsigned int kInvalidAttribKey = 0xFFFFFFFF;
    static const char *mPartAttribKeys[24];
    static const char *mPartSlotNames[14];
    static const int mPartSlotCounts[14];
private:
    static const int kCACFnameLen = 64;
    assman::cAssetID mSchemaAssetID;
    Schema::CharacterSchema *mSchema;
    CACPartDBSchemaLoadedCallback *mSchemaLoader;
    CACPartDB::eDBStatus mDBStatus;
    unsigned int mPartAttribHashes[24];
    eastl::fixed_map<unsigned int,enum eCACPartAttribute,24,0,eastl::less<unsigned int>,eastl::allocator> mReverseHashKeyMap;
    unsigned int mNumPartsForSale;
    eastl::fixed_map<unsigned int,enum PARTSLOT,14,0,eastl::less<unsigned int>,eastl::allocator> mReversePartSlotMapping;
    void *mPartData;
    CACPartDB::PartsFileHeader *mPartHeader;
    CACPart *mParts;
    void *mStringData;
    CACPartDB::StringInfo *mStrings;
    unsigned int mStringCount;
    static const char *mCorrectedLockgroup;

public:
    CACPartDB();

    ~CACPartDB();

    _CACPartID GetPartID(CACPart &part);

    const CACPart *GetPart(const _CACPartID &partid, PARTSLOT slot) const;

    const CACPart *GetPart(const _CACPartID &partid) const;

    bool GetPart(CACPart &part, const _CACPartID &id) const;

    int GetParts(xcore::xvector<CACPart const *,9,0> &partrefs, PARTSLOT slot, bool isMale, bool includeLocked) const;

    int GetParts(xcore::xvector<CACPart const *,9,0> &partrefs, PARTSLOT slot, unsigned int manufacturerID) const;

    int GetParts(eastl::vector<_CACPartID,eastl::allocator> &partids, PARTSLOT slot, bool isMale, bool includeLocked) const;

    int GetParts(eastl::vector<_CACPartID,eastl::allocator> &partids, PARTSLOT slot, unsigned int manufacturerID) const;

    void GetAvailableBrands(eastl::vector<unsigned int,eastl::allocator> &halids, PARTSLOT slot) const;

    void GetAvailableBrands(eastl::vector<unsigned int,eastl::allocator> &halids, const xcore::xvector<CACPart const *,9,0> &partrefs) const;

    void GetAvailableBrands(eastl::vector<unsigned int,eastl::allocator> &halids, const eastl::vector<_CACPartID,eastl::allocator> &partids) const;

    void GetAssociatedSkinPart(_CACPartID &skinpartid, const _CACPartID &partid, int colourIndex) const;

    void FilterPartsForDisplay(eastl::vector<_CACPartID,eastl::allocator> &partids, PARTSLOT slot, eCACSkateShopTypes skateshop) const;

    void FilterPartsForDisplay(xcore::xvector<CACPart const *,9,0> &prefs, eCACSkateShopTypes skateshop) const;

    void GetInGamePart(_CACPartID &inGamePartID, const _CACPartID &partid) const;

    Schema::CharacterSchema *GetMasterRecipe();

    void GetSchemaAssetID(assman::cAssetID &assetid) const;

    const char *ConvertToComponentString(PARTSLOT slot) const;

    const PARTSLOT ConvertToPartslot(const char *slotname) const;

    // 0x82A94668
    bool IsLoaded() const { return mDBStatus == eDBStatus_Loaded; }
    // 0x82C1CF38
    bool IsUnloaded() const { return mDBStatus == eDBStatus_Unloaded; }

    unsigned int GetStringHash(const char *keystring) const;

    void ConvertToAttributeKeyname(xcore::xfixed_string<char,32,9,0,0> &name, eCACPartAttribute key) const;

    eCACPartAttribute ConvertToAttribute(const char *keyname) const;

    unsigned int GetPartAttribKeyHash(eCACPartAttribute);

    bool GetKnownKeyName(eastl::basic_string<char,eastl::allocator> &keyname, unsigned int key);

    void ConvertToPartRefList(xcore::xvector<CACPart const *,9,0> &partrefs, eastl::vector<_CACPartID,eastl::allocator> &partids) const;

    _CACPartID GetDefaultPartID(PARTSLOT slot, bool genderMale) const;

    void GetHairModelForHat(_CACPartID &hairToUseID, const _CACPartID &hatID, const _CACPartID &currentHair) const;

    void GetInGameSkateboard(_CACPartID &inGameSkateID, const _CACPartID &skateID) const;

    const CACPart *GetDisplayOnlySkateboard(const CACPart *deck) const;

    void GetDisplayOnlySkateboard(_CACPartID &dispSkateID, const _CACPartID &skateID) const;

    void GetAlternateHairColourPartID(_CACPartID &altHairID, const _CACPartID &hairID, const int colourIndex) const;

    void GetAlternateSkinColourPartID(_CACPartID &altSkinID, const _CACPartID &skinID, const int colourIndex) const;

    void GetAlternateRostralByBeard(_CACPartID &altRostralID, const _CACPartID &rostralID, const eCACBeard beardStyle, const int beardColour) const;

    void GetAlternateRostralByHairColour(_CACPartID &altRostralID, const _CACPartID &rostralID, const int hairColour) const;

    unsigned int GetNumberOfPurchaseableItems() const;

    void GetHairModelByStyleAndColour(_CACPartID &hairID, const eCACHeadHair hairstyle, const int haircolour) const;

    bool DoesPantPartSupportBelt(const _CACPartID &pantsID) const;

    bool IsPartSponsoredBy(const char *currentSponsor, const CACPart *partref) const;

    bool IsPartInSkateshopsInventory(const CACPart *partref, eCACSkateShopTypes skateshop) const;

    const CACPart *GetDisplayOnlyPart(const CACPart *pref) const;

    /*
      String attributes of a part: each looks the attribute's hash up in the string table (NULL for
      a NULL part); the _CACPartID forms look the part up first (GetPart).
    */

    // 0x838E8478
    const char *GetLockGroup(const _CACPartID &partid) const { return GetLockGroup(GetPart(partid)); }
    // 0x838E84B8
    const char *GetLockGroup(const CACPart *partref) const { return partref != NULL ? GetString(partref->GetLockGroup()) : NULL; }

    const char *GetStyleGroup(const _CACPartID &partid) const;
    // 0x838E8748
    const char *GetStyleGroup(const CACPart *partref) const { return partref != NULL ? GetString(partref->GetStyleGroup()) : NULL; }

    const char *GetDefaultGroup(const _CACPartID &partid) const;
    // 0x838E87B0
    const char *GetDefaultGroup(const CACPart *partref) const { return partref != NULL ? GetString(partref->GetDefaultGroup()) : NULL; }

    const char *GetInnerModel(const _CACPartID &partid) const;
    // 0x838E8818
    const char *GetInnerModel(const CACPart *partref) const { return partref != NULL ? GetString(partref->GetInnerModel()) : NULL; }

    const char *GetSkinModel(const _CACPartID &partid) const;
    // 0x838E8870
    const char *GetSkinModel(const CACPart *partref) const { return partref != NULL ? GetString(partref->GetSkinModel()) : NULL; }

    const char *GetModelName(const _CACPartID &partid) const;
    // 0x838E88C8
    const char *GetModelName(const CACPart *partref) const { return partref != NULL ? GetString(partref->GetModelName()) : NULL; }

    const char *GetMaterialVariantName(const _CACPartID &partid) const;
    // 0x838E8920
    const char *GetMaterialVariantName(const CACPart *partref) const { return partref != NULL ? GetString(partref->GetMaterialVariantName()) : NULL; }

    // 0x83837FC0
    const char *GetSponsorID(const _CACPartID &partid) const { return GetSponsorID(GetPart(partid)); }
    // 0x83838000
    const char *GetSponsorID(const CACPart *partref) const { return partref != NULL ? GetString(partref->GetSponsorID()) : NULL; }

    const char *GetInGameMaterialVariantName(const _CACPartID &partid) const;
    // 0x838E8978
    const char *GetInGameMaterialVariantName(const CACPart *partref) const { return partref != NULL ? GetString(partref->GetInGameMaterialVariantName()) : NULL; }

    /// The part's brand (0 for a NULL part).
    // 0x838E85A8
    unsigned int GetManufacturerHALID(const _CACPartID &partid) const { return GetManufacturerHALID(GetPart(partid)); }
    // 0x838E85E8
    unsigned int GetManufacturerHALID(const CACPart *partref) const { return partref != NULL ? partref->GetManufacturerHALID() : 0; }

    void GetStringAttrib(xcore::xfixed_string<char,128,9,0,0> &val, eCACPartAttribute key, const CACPart *partp) const;

    void GetStringAttrib(xcore::xfixed_string<char,128,9,0,0> &val, eCACPartAttribute key, const _CACPartID &partid) const;

    const char *GetString(unsigned int hashId) const;

    void PrintOutPartDB();

    void CharacterRecipeLoaded(assman::cAssetID recipeID);

    void CharacterRecipeUnloaded(assman::cAssetID recipeID);

    void LoadDatabase();

    void UnloadDatabase();

private:
    int GetPartsByModelID(eastl::vector<_CACPartID,eastl::allocator> &partids, assman::cAssetID modelID, PARTSLOT slot) const;

    void GetPartIDByMaterialVariantName(_CACPartID &partid, unsigned int matvarhash, PARTSLOT slot) const;

    void GetPartIDByModelName(_CACPartID &partid, unsigned int modelnamehash, PARTSLOT slot) const;

    void LoadRecipe();

    void UnloadRecipe();

    void GetRegularHairModel(_CACPartID &regHairID, const _CACPartID &hairID) const;

    void GetHatHairModel(_CACPartID &hatHairID, const _CACPartID &hairID) const;

    bool DoesHatSupportHair(Schema::eHatType hattype) const;

    bool IsHatHair(const CACPart *pref) const;

    bool IsHatHair(const _CACPartID &hairID) const;

    void GetHairIDByStyleAndColour(_CACPartID &newhairid, const eCACHeadHair style, const int haircolourindex, const bool regularHair) const;

    bool IsPartForDisplay(const CACPart *pref) const;

    bool IsPartForDisplay(const _CACPartID &partid, PARTSLOT slot) const;

    void GetRostralID(_CACPartID &rostralID, const int skintone, const int haircolour, const int beardstyle, const int beardcolour) const;

    void ClearStats();

    void DoStatsTracking();

    void LoadParts();

    void LoadStrings();

    /*
      The parts of one slot: [PartBegin(slot), PartEnd(slot)). The Mod forms give writable parts
      (FixData and CorrectIncorrectlyTaggedData patch the loaded records). Each sits on its
      original line, so the asserts report lines 266 and 271 as in the binary.
    */
#line 266
    const CACPart *PartBegin(PARTSLOT slot) const { XCORE_ASSERT(mPartHeader); XCORE_ASSERT(slot<MAX_PARTSLOT); return &mParts[mPartHeader->offsets[slot]]; }     // 0x838E82B8
    const CACPart *PartEnd(PARTSLOT slot) const { return PartBegin(slot) + mPartHeader->count[slot]; }                                                          // 0x838E8358

    // The same, writable.

    CACPart *ModPartBegin(PARTSLOT slot) const { XCORE_ASSERT(mPartHeader); XCORE_ASSERT(slot<MAX_PARTSLOT); return &mParts[mPartHeader->offsets[slot]]; }         // 0x838E8A80
    CACPart *ModPartEnd(PARTSLOT slot) const { return ModPartBegin(slot) + mPartHeader->count[slot]; }                                                          // 0x838E8B20

    void FixData();

    void CorrectIncorrectlyTaggedData();
};

} // namespace BE
} // namespace Sk8

#endif // BE_CAC_CACPARTDB_H
