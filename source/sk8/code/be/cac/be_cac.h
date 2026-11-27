// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Create-A-Character back end: CACBackEnd, the per-player CACRecord and PartRecord.

#ifndef BE_CAC_BE_CAC_H
#define BE_CAC_BE_CAC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "cacpart.h"
#include "be/beMemoryCard/dev/include/imemcardsavable.hpp"
#include "render/jpeg.h"
#include "EASTL/array.h"
#include "EASTL/stack.h"
#include "be/cac/be_cac_reflect.h"
#include "be/cac/cacpartdb.h"
#include "be/cac/linkedpool.hpp"
#include "recipes/schemamanager.h"
namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {
namespace BE {

static cVarBoolRef kbPrintOutDB("FE_CAC", "kbPrintOutDB", "Print out parts DB at loadup", false, NULL);

/// One player's Create-A-Character record: the character recipe and settings (CACRecordData),
/// its thumbnail, the skin and hair colour indices, the part installed in each PARTSLOT and the parts
/// owned per slot.
class CACRecord
{
public:
    static const unsigned short sInvalidIndexValue;
private:
    CACRecordData mRecordData;
    JPEG::tImageBuffer mThumbnail;
    int mSkinColour;
    int mFacialHairColour;
    int mHairColour;
    eastl::array<_CACPartID,14> mInstalledPartIDs;
    eastl::hash_map<enum PARTSLOT,eastl::vector<_CACPartID,eastl::allocator>,PARTSLOT_Hash,eastl::equal_to<enum PARTSLOT>,eastl::allocator,false> mOwnedPartIDs;

public:
    CACRecord();

    void Init();

    bool SetMorphZone(MORPH_ZONES zone, float val);

    float GetMorphZone(MORPH_ZONES zone);

    bool SetPhysics(ePhysicsSettings slot, float val);

    float GetPhysics(ePhysicsSettings slot);

    bool Checkout();

    _CACPartID GetInstalledPartID(PARTSLOT slot) const;

    void GetOwnedPartIDs(eastl::vector<_CACPartID,eastl::allocator> &partids, bool includeInstalled);

    void GetOwnedPartIDs(eastl::vector<_CACPartID,eastl::allocator> &partids, PARTSLOT slot, bool includeInstalled);

    void SetInstalledPartID(PARTSLOT slot, _CACPartID partid);

    void ExchangePart(PARTSLOT slot, _CACPartID partid);

    void ReplaceInstalledPart(PARTSLOT slot, const _CACPartID &partid);

    void SetOwnedPartID(PARTSLOT slot, _CACPartID partid);

    bool IsOwnedPartID(PARTSLOT slot, const _CACPartID &partid) const;

    bool IsOwnedPartID(const _CACPartID &partid) const;

    bool RemovePartID(PARTSLOT slot, _CACPartID partid);

    void RemoveAllParts(PARTSLOT slot);

    // 0x838EDD18
    void SetCharacterGestureSet(eCACCharacterGestures gestures)
    {
        mRecordData.gestures = gestures;
    }

    // 0x838EDE18
    eCACCharacterGestures GetCharacterGestureSet() const
    {
        return mRecordData.gestures;
    }

    // 0x838EDD70
    void SetCharacterStance(eCACCharacterStance s)
    {
        mRecordData.stance = s;
    }

    // 0x838E7EE0
    eCACCharacterStance GetCharacterStance() const
    {
        return mRecordData.stance;
    }

    // 0x838EDDC8
    void SetCharacterStyle(eCACCharacterStyle s)
    {
        mRecordData.style = s;
    }

    // 0x838EDE98
    eCACCharacterStyle GetCharacterStyle() const
    {
        return mRecordData.style;
    }

    void SetCharacterGender(bool male);

    // 0x83837EB8
    bool IsCharacterMale() const
    {
        return true;
    }

    // 0x838380A0
    int GetSkinColourIndex() const
    {
        return mSkinColour;
    }

    // 0x83837F08
    void SetSkinColourIndex(int colour)
    {
        mSkinColour = colour;
    }

    // 0x838E7E30
    int GetFacialHairColourIndex() const
    {
        return mFacialHairColour;
    }

    // 0x838E7EC8
    void SetFacialHairColourIndex(int colour)
    {
        mFacialHairColour = colour;
    }

    // 0x838E7E78
    int GetHairColourIndex() const
    {
        return mHairColour;
    }

    // 0x83837F60
    void SetHairColourIndex(int colour)
    {
        mHairColour = colour;
    }

    Schema::eHatType GetHatType() const;

    // 0x838E7F48
    void SetHatType(Schema::eHatType hattype)
    {
        mRecordData.hatType = hattype;
    }

    // 0x82C1CF50
    CACRecordData &GetData()
    {
        return mRecordData;
    }

    const CACRecordData &GetData() const;

    // 0x82C1CF58
    const JPEG::tImageBuffer &GetThumbnail() const
    {
        return mThumbnail;
    }

    void SetThumbnail(const JPEG::tImageBuffer &buffer);
};

/// The Create-A-Character back-end module: the players' CAC records (mPlayer) and a temporary part
/// stack per player (mTempPartStack: PushPart, PopPart, ...). Saved to the memory card as "CAC"; the
/// m*Hash members are the MemcardChunk::StringHash keys of its fields ("CACBackend::NumberOfParts", ...).
class CACBackEnd : public IBackEndModule, public EA::Memcard::IMemcardSavable
{
    unsigned int mNumPartsHash;
    unsigned int mPartModelHash;
    unsigned int mPartTextureHash;
    unsigned int mPartSlotHash;
    unsigned int mPartInstalledHash;
    unsigned int mTunableHash;
    unsigned int mMorphZoneHash;
    unsigned int mSkinColourHash;
    unsigned int mHairColourHash;
    unsigned int mFaceHairColourHash;
    unsigned int mCharacterValidHash;
    unsigned int mRecordDataHash;
    unsigned int mThumbnailSizeHash;
    unsigned int mThumbnailHash;
    unsigned int mTotalNumberOfPurchaseableItems;
    static CACRecord mPlayer[MAX_PLAYERS];
    static eastl::stack<CACPart,eastl::vector<CACPart,eastl::allocator> > mTempPartStack[MAX_PLAYERS];

public:
    CACBackEnd();

    // 0x838E7AF8
    virtual ~CACBackEnd()
    {
    }

    virtual void Init();

    virtual void Purge();

    virtual void LoadData();

    virtual void SaveData();

    virtual void DefaultData();

    unsigned int GetCACHeaderSize();

    bool SaveCACHeaderData(char *writeBuffer);

    static int GetPartList(eastl::vector<_CACPartID,eastl::allocator> &parts, PARTSLOT slot, PLAYERS playerNum);

    static int GetOwnedPartList(eastl::vector<_CACPartID,eastl::allocator> &parts, PARTSLOT slot, bool includeInstalled, PLAYERS playerNum);

    static int GetAllOwnedPartList(eastl::vector<_CACPartID,eastl::allocator> &parts, bool includeInstalled, PLAYERS playerNum);

    static _CACPartID GetInstalledPartID(PARTSLOT slot, PLAYERS playerNum);

    static void GetInstalledHairID(_CACPartID &hairID, PLAYERS playerNum);

    static Schema::CharacterSchema *GetCACMasterRecipe();

    static bool UninstallPart(PARTSLOT slot, PLAYERS playerNum, eastl::vector<enum PARTSLOT,eastl::allocator> *affectedSlots);

    static bool SetMorphZone(MORPH_ZONES zone, float val, PLAYERS playerNum);

    static float GetMorphZone(MORPH_ZONES zone, PLAYERS playerNum);

    static bool SetPhysics(ePhysicsSettings slot, float val, PLAYERS playerNum);

    static float GetPhysics(ePhysicsSettings slot, PLAYERS playerNum);

    static bool Checkout(PLAYERS playerNum);

    static bool PushPart(CACPart part, PLAYERS playerNum);

    static CACPart PopPart(PLAYERS playerNum);

    static bool ReplaceTopPart(CACPart part, PLAYERS playerNum);

    static bool GetTopPart(CACPart &part, PLAYERS playerNum);

    static bool ClearTempPartStack(PLAYERS playerNum);

    static bool LoadAndRenderCharacter(PLAYERS playerNum);

    static bool UpdateMorphs(PLAYERS playerNum);

    static bool UpdateCharacterTransform(rw::math::vpu::Matrix44 transform, PLAYERS playerNum);

    static bool UpdateRenderStatus(eCaCRenderStatus status, PLAYERS playerNum);

    static bool UnloadRenderedCharacters();

    static bool UnloadCharacter(PLAYERS playerNum);

    static void SetDefaultSkater(PLAYERS playerNum);

    static bool SwapRenderedPart(assman::cAssetID assetID, PARTSLOT slot, PLAYERS playerNum);

    static bool LoadRing(PARTSLOT slot, PLAYERS playerNum);

    static bool RingNext(PLAYERS playerNum);

    static bool RingPrevious(PLAYERS playerNum);

    static bool InstallCurrentRingSelection(PLAYERS playerNum);

    static bool UnloadRing(PLAYERS playerNum);

    static void GetCharacterStancesAvailable(eastl::vector<eastl::basic_string<char,eastl::allocator>,eastl::allocator> &stancesList);

    static void GetCharacterStylesAvailable(eastl::vector<eastl::basic_string<char,eastl::allocator>,eastl::allocator> &stylesList);

    static void GetCharacterGestureSetsAvailable(eastl::vector<eastl::basic_string<char,eastl::allocator>,eastl::allocator> &gestureList);

    // 0x838EDCD8
    static void SetCharacterGestureSet(eCACCharacterGestures g, PLAYERS playerNum)
    {
        mPlayer[playerNum].SetCharacterGestureSet(g);
    }

    // 0x838EDDE0
    static eCACCharacterGestures GetCharacterGestureSet(PLAYERS playerNum)
    {
        return mPlayer[playerNum].GetCharacterGestureSet();
    }

    // 0x838EDD30
    static void SetCharacterStance(eCACCharacterStance s, PLAYERS playerNum)
    {
        mPlayer[playerNum].SetCharacterStance(s);
    }

    // 0x838EDE28
    static eCACCharacterStance GetCharacterStance(PLAYERS playerNum)
    {
        return mPlayer[playerNum].GetCharacterStance();
    }

    // 0x838EDD88
    static void SetCharacterStyle(eCACCharacterStyle s, PLAYERS playerNum)
    {
        mPlayer[playerNum].SetCharacterStyle(s);
    }

    // 0x838EDE60
    static eCACCharacterStyle GetCharacterStyle(PLAYERS playerNum)
    {
        return mPlayer[playerNum].GetCharacterStyle();
    }

    static void SetCharacterGender(bool male, PLAYERS playerNum);

    // 0x83837E80
    static bool IsCharacterMale(PLAYERS playerNum)
    {
        return mPlayer[playerNum].IsCharacterMale();
    }

    // 0x83838068
    static int GetCharacterSkinColourIndex(PLAYERS playerNum)
    {
        return mPlayer[playerNum].GetSkinColourIndex();
    }

    // 0x83837EC8
    static void SetCharacterSkinColourIndex(int colour, PLAYERS playerNum)
    {
        mPlayer[playerNum].SetSkinColourIndex(colour);
    }

    // 0x838E7DF8
    static int GetCharacterFacialHairColourIndex(PLAYERS playerNum)
    {
        return mPlayer[playerNum].GetFacialHairColourIndex();
    }

    // 0x838E7E88
    static void SetCharacterFacialHairColourIndex(int colour, PLAYERS playerNum)
    {
        mPlayer[playerNum].SetFacialHairColourIndex(colour);
    }

    // 0x838E7E40
    static int GetCharacterHairColourIndex(PLAYERS playerNum)
    {
        return mPlayer[playerNum].GetHairColourIndex();
    }

    // 0x83837F20
    static void SetCharacterHairColourIndex(int colour, PLAYERS playerNum)
    {
        mPlayer[playerNum].SetHairColourIndex(colour);
    }

    // 0x82C1CF68
    static CACRecordData &GetRecordData(PLAYERS playerNum)
    {
        return mPlayer[playerNum].GetData();
    }

    // 0x838E7F08
    static void SetCharacterHatType(Schema::eHatType hattype, PLAYERS playerNum)
    {
        mPlayer[playerNum].SetHatType(hattype);
    }

    static Schema::eHatType GetCharacterHatType(PLAYERS playerNum);

    static void GetCharacterBeardAttributes(eCACBeard &beardstyle, int &beardcolour, PLAYERS playerNum);

    // 0x82C1CF88
    static const JPEG::tImageBuffer &GetThumbnail(PLAYERS playerNum)
    {
        return mPlayer[playerNum].GetThumbnail();
    }

    // 0x838380B0
    static void SetThumbnail(const JPEG::tImageBuffer &buffer, PLAYERS playerNum)
    {
        mPlayer[playerNum].SetThumbnail(buffer);
    }

    static void GetInstalledParts(eastl::vector<CACPart,eastl::allocator> &parts, PLAYERS playerNum);

    static bool InstallPart(const _CACPartID &partid, PARTSLOT slot, bool applyCost, PLAYERS playerNum, eastl::vector<enum PARTSLOT,eastl::allocator> *affectedSlots);

    static bool InstallPart(const _CACPartID &partid, bool updateCash, PLAYERS playerNum, eastl::vector<enum PARTSLOT,eastl::allocator> *affectedSlots);

    static bool ExchangeInstalledPart(_CACPartID partid, PARTSLOT slot, bool applyCostDiff, PLAYERS playerNum);

    static bool OwnPart(_CACPartID partid, PARTSLOT slot, int cost, PLAYERS playerNum);

    static bool IsCharacterValid(PLAYERS playerNum);

    static void InitPlayer(PLAYERS playerNum);

    static void SerializeRecipe(Schema::CharacterSchema *recipe, PLAYERS playerNum);

    static void GetInstalledSkinParts(eastl::vector<_CACPartID,eastl::allocator> &parts, PLAYERS playerNum);

    static void GetInstallListForPart(eastl::map<enum PARTSLOT,_CACPartID,eastl::less<enum PARTSLOT>,eastl::allocator> &partsToInstall, const _CACPartID &installPartID, PARTSLOT installSlot, PLAYERS playerNum);

    // 0x83838110
    static bool IsPartOwned(const _CACPartID &partid, PLAYERS playerNum)
    {
        return mPlayer[playerNum].IsOwnedPartID(partid);
    }

    static bool IsCharacterStanceRegular(PLAYERS playerNum);

    unsigned int GetTotalNumberOfPurchaseableItems();

    void SetTotalNumberOfPurchaseableItems(unsigned int numItems);

    static int GetNumberOfItemsPurchased(PLAYERS playerNum);

    static int GetNumberOfItemsOwned(PARTSLOT slot, PLAYERS playerNum);

private:
    static void GetAssociatedSkinForPart(_CACPartID &skinpartid, PARTSLOT &skinslot, PARTSLOT slot, const _CACPartID &partid, PLAYERS playerNum);

    static void GetAssociatedHairForHat(_CACPartID &hairpartid, PARTSLOT &hairslot, PARTSLOT slot, const _CACPartID &partid, PLAYERS playerNum);

    void SaveCharacterSettings(PLAYERS player);

    void SaveInstalledParts(PLAYERS player);

    void SaveOwnedParts(PLAYERS player);

    void SaveRecordData(PLAYERS player);

    void LoadCharacterSettings(PLAYERS player);

    void LoadInstalledParts(PLAYERS player);

    void LoadOwnedParts(PLAYERS player);

    void LoadRecordData(PLAYERS player);
};

/// A part entry: its asset (mValue), slot and installed flag; entries are chained by index
/// (mNextElement; Default sets mValue to sInvalidValue and the index to CACRecord::sInvalidIndexValue).
class PartRecord
{
public:
    static const assman::cAssetID sInvalidValue;
    unsigned short mIsInstalled : 1;
    unsigned short mUnused : 15;
    assman::cAssetID mValue;
    PARTSLOT mSlot;
    unsigned short mNextElement;

    PartRecord(CACPart part, PARTSLOT slot);

    PartRecord();

    void Default();

    bool IsDefault();

    PartRecord &operator=(const PartRecord &rhs);

    bool operator==(const PartRecord &rhs);
};

extern const _CACPartID kInvalidPartID;

} // namespace BE
} // namespace Sk8

#endif // BE_CAC_BE_CAC_H
