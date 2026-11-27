// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Create-A-Character back end: part records, the per-player CAC record, CACBackEnd and its memory card data.

#include "be_cac.h"

#include "cacpartdb.h"
#include "cacpricetag.h"
#include "be/be_fe.h"
#include "be/be_players.h"
#include "be/be_profile.h"
#include "be/be_stats.h"
#include "be/beMemoryCard/dev/include/memcardchunk.hpp"
#include "generated/attribsys/classes/cac_details.h"
#include "juice/juicehookmanager.h"
#include "scaffold/attrib/attribsysutils.h"
#include "Util/ByteStream.h"
#include "xcore/impl/xallocator.h"
#include <string.h>

namespace Sk8 {
namespace BE {

const _CACPartID kInvalidPartID(assman::kNullAssetID, assman::kNullAssetID);

static cVarBoolRef kbPrintOutSaveLoad("FE_CAC", "kbPrintOutSaveLoad", "Print out save/load parts list", false, NULL);

/// Owned parts per slot (CACRecord::mOwnedPartIDs).
typedef eastl::hash_map<PARTSLOT, eastl::vector<_CACPartID>, PARTSLOT_Hash> CACOwnedPartMap;
const assman::cAssetID PartRecord::sInvalidValue = assman::kNullAssetID;

/// An empty part record (no asset, no next element).
// 0x8387E700
PartRecord::PartRecord() : mValue(PartRecord::sInvalidValue), mNextElement(CACRecord::sInvalidIndexValue)
{
}



/// A record for the part's model in the given slot.
// 0x8387E740
PartRecord::PartRecord(CACPart part, PARTSLOT slot) : mValue(part.GetModelID()), mSlot(slot), mNextElement(CACRecord::sInvalidIndexValue)
{
}
/// Clears the record (no asset, no next element).
// 0x8387E7B0
void PartRecord::Default()
{
    mValue = PartRecord::sInvalidValue;
    mNextElement = CACRecord::sInvalidIndexValue;
}
/// True when the record holds no asset and links to no next element.
// 0x8387E7E0
bool PartRecord::IsDefault()
{

    if ((unsigned __int64)mValue == (unsigned __int64)PartRecord::sInvalidValue && mNextElement == CACRecord::sInvalidIndexValue)
    {
        return true;
    }
    else
    {
        return false;
    }
}
// 0x8387E858
PartRecord &PartRecord::operator=(const PartRecord &rhs)
{
    if (this == &rhs)
    {
        return *this;
    }

    mIsInstalled = rhs.mIsInstalled;
    mValue = rhs.mValue;
    mSlot = rhs.mSlot;

    return *this;
}
/// Same asset in the same slot.
// 0x8387E8D0
bool PartRecord::operator==(const PartRecord &rhs)
{
    if ((unsigned __int64)mValue == (unsigned __int64)rhs.mValue && mSlot == rhs.mSlot)
    {
        return true;
    }
    return false;
}

/// Back to defaults: no recipe, default physics tuning, no hat, morphs cleared, goofy/normal/cool.
// 0x8387E948
void CACRecordData::Reset()
{
    recipeDatasize = 0;

    tuningValues[ePhysicsSetting_TruckTightness] = kTruckTightnessDefault;
    tuningValues[ePhysicsSetting_WheelStiffness] = kWheelStiffnessDefault;

    hatType = Schema::eHatType_None;

    eastl::fill(morphes, morphes + TOTAL_MORPH_ZONES, 0.0f);
    validMorphes = false;

    stance = eCACCharacterStance_Goofy;
    style = eCACCharacterStyle_Normal;
    gestures = eCACCharacterGestures_Cool;
}

/// True when the record holds recipe data.
// 0x8387EA00
bool CACRecordData::IsValid() const
{
    return recipeDatasize != 0;
}

/// Writes the record: version, recipe size and bytes, morphs (when valid), tuning, hat, stance, style, gestures.
// 0x8387EA20
void CACRecordData::Pack(Sk8::ByteStream &bs) const
{
    // Version first, so Unpack can tell older records.
    int version = DataVersion;
    bs.Write(version);

    // Recipe.
    XCORE_ASSERT_MSG(recipeDatasize != 0, "There's no recipe data in this record!\n");
    bs.Write(recipeDatasize);
    bs.WriteBytes(recipeData, recipeDatasize);

    // Morphs, only when they were set.
    bs.Write(validMorphes);

    if (validMorphes)
    {
        bs.Write(morphes, TOTAL_MORPH_ZONES);
    }

    // Physics tuning.
    bs.Write(tuningValues, ePhysicsSetting_MAX);

    // Hat type.
    bs.WriteEnum(hatType);

    // Stance.
    bs.WriteEnum(stance);

    // Style.
    bs.WriteEnum(style);

    // Gestures.
    bs.WriteEnum(gestures);
}


/// Reads a record written by Pack; stance, style and gestures only from version 3 records on.
// 0x8387EB40
void CACRecordData::Unpack(Sk8::ByteStream &bs)
{
    Reset();

    // Version.
    int version = DataVersion;
    bs.Read(version);

    // Recipe.
    bs.Read(recipeDatasize);
    XCORE_ASSERT_MSG(recipeDatasize != 0, "There's no recipe data in this record!\n");
    bs.ReadBytes(recipeData, recipeDatasize);

    // Morphs.
    bs.Read(validMorphes);

    if (validMorphes)
    {
        bs.Read(morphes, TOTAL_MORPH_ZONES);
    }

    bs.Read(tuningValues, ePhysicsSetting_MAX);

    bs.ReadEnum(hatType);

    if (version >= DataVersion)
    {
        // Stance.
        bs.ReadEnum(stance);

        // Style.
        bs.ReadEnum(style);

        // Gestures.
        bs.ReadEnum(gestures);
    }
}

const unsigned short CACRecord::sInvalidIndexValue = 0xffffu;









/// An empty record (Init).
// 0x8387EC78
CACRecord::CACRecord() : mRecordData(), mThumbnail(), mSkinColour(0), mFacialHairColour(0), mHairColour(0)
{
    Init();
}

/// Resets the record data, uninstalls every slot, drops the owned parts, colours and thumbnail.
// 0x8387ED08
void CACRecord::Init()
{
    mRecordData.Reset();


    for (int i = 0; i < MAX_PARTSLOT; ++i)
    {
        mInstalledPartIDs[i] = kInvalidPartID;
    }
    mOwnedPartIDs.clear();

    mSkinColour = 0;
    mHairColour = 0;
    mFacialHairColour = 0;

    SetThumbnail(JPEG::tImageBuffer());
}

/// Frees the current thumbnail and takes over the given buffer (the record owns it from now on).
// 0x8387EDC8
void CACRecord::SetThumbnail(const JPEG::tImageBuffer &buffer)
{
    if (mThumbnail.buffer != NULL)
    {
        delete[] mThumbnail.buffer;
        mThumbnail.buffer = NULL;
    }
    mThumbnail = buffer;
}

/// The part installed in a slot (kInvalidPartID when none).
// 0x8387EE30
_CACPartID CACRecord::GetInstalledPartID(PARTSLOT slot) const
{
    return mInstalledPartIDs[slot];
}

/// Appends the parts owned in a slot (and the installed one when includeInstalled) to partids.
// 0x8387EE98
void CACRecord::GetOwnedPartIDs(eastl::vector<_CACPartID> &partids, PARTSLOT slot, bool includeInstalled)
{
    if (includeInstalled && mInstalledPartIDs[slot] != kInvalidPartID)
    {
        partids.push_back(mInstalledPartIDs[slot]);
    }
    CACOwnedPartMap::iterator cacpartit = mOwnedPartIDs.find(slot);
    if (cacpartit != mOwnedPartIDs.end())
    {
        eastl::vector<_CACPartID> &parts = (*cacpartit).second;
        eastl::vector<_CACPartID>::iterator iter;
        eastl::vector<_CACPartID>::iterator iterend;
        for (iter = parts.begin(),
             iterend = parts.end();
             iter != iterend; ++iter)
        {
            if (*iter != kInvalidPartID)
            {
                partids.push_back(*iter);
            }
        }
    }
}
/// Appends the parts owned in every slot (and the installed ones when includeInstalled) to partids.
// 0x8387EFD0
void CACRecord::GetOwnedPartIDs(eastl::vector<_CACPartID> &partids, bool includeInstalled)
{
    for (int i = ARM; i < MAX_PARTSLOT; ++i)
    {
        GetOwnedPartIDs(partids, (PARTSLOT)i, includeInstalled);
    }
}
/// Installs a part in a slot: the part leaves the owned list, and the part installed there before
/// becomes owned. The invalid part id is ignored.
// 0x8387F038
void CACRecord::SetInstalledPartID(PARTSLOT slot, _CACPartID partid)
{
    if (partid != kInvalidPartID)
    {
        // The part is no longer in the owned list once installed.
        RemovePartID(slot, partid);

        // Find (or make) the slot's owned list; the part installed now goes into it.
        CACOwnedPartMap::iterator slotList = mOwnedPartIDs.find(slot);
        if (slotList == mOwnedPartIDs.end())
        {
            eastl::pair<CACOwnedPartMap::iterator, bool> inserted = mOwnedPartIDs.insert(slot);

            XCORE_ASSERT_MSG(inserted.second == true, "Error inserting %d!", slot);

            if (!inserted.second)
            {
                return;
            }

            slotList = inserted.first;
        }


        if (mInstalledPartIDs[slot] != kInvalidPartID)
        {
            eastl::vector<_CACPartID> &parts = (*slotList).second;
            parts.push_back(mInstalledPartIDs[slot]);
        }


        mInstalledPartIDs[slot] = partid;
    }
}

/// Installs a part in a slot; the part installed there before becomes owned.
// 0x8387F1B8
void CACRecord::ExchangePart(PARTSLOT slot, _CACPartID partid)
{
    _CACPartID lastInstalled = mInstalledPartIDs[slot];
    RemovePartID(slot, partid);
    mInstalledPartIDs[slot] = partid;
    SetOwnedPartID(slot, lastInstalled);
}

/// Overwrites a slot's installed part (the old one is not kept as owned).
// 0x8387F270
void CACRecord::ReplaceInstalledPart(PARTSLOT slot, const _CACPartID &partid)
{
    XCORE_ASSERT_MSG(slot != MAX_PARTSLOT, "Call to replace part for invalid slot MAX_PARTSLOT.");
    mInstalledPartIDs[slot] = partid;
}

/// Adds a part to a slot's owned list unless it is owned already (in any slot) or invalid.
// 0x8387F2F0
void CACRecord::SetOwnedPartID(PARTSLOT slot, _CACPartID partid)
{
    if (!IsOwnedPartID(partid) && partid != kInvalidPartID)
    {
        mOwnedPartIDs[slot].push_back(partid);
    }
}

/// True when the part is installed or owned in any slot.
// 0x8387F378
bool CACRecord::IsOwnedPartID(const _CACPartID &partid) const
{
    bool owned = false;
    for (int i = 0; !owned && i < MAX_PARTSLOT; ++i)
    {
        owned = IsOwnedPartID((PARTSLOT)i, partid);
    }

    return owned;
}

/// True when the part is installed in the slot or in the slot's owned list.
// 0x8387F3F0
bool CACRecord::IsOwnedPartID(PARTSLOT slot, const _CACPartID &partid) const
{
    bool owned = mInstalledPartIDs[slot] == partid;

    CACOwnedPartMap::const_iterator slotList = mOwnedPartIDs.find(slot);
    if (slotList != mOwnedPartIDs.end())
    {
        if (slotList->second.size() != 0)
        {
            for (eastl::vector<_CACPartID>::const_iterator iter = slotList->second.begin(),
                 enditer = (*slotList).second.end();
                 iter != enditer && !owned; ++iter)
            {
                owned = partid == *iter;
            }
        }
    }

    return owned;
}
/// Takes a part out of a slot: uninstalls it, or removes it from the slot's owned list.
/// \return True when the part was installed or owned there.
// 0x8387F500
bool CACRecord::RemovePartID(PARTSLOT slot, _CACPartID partid)
{
    if (partid != kInvalidPartID)
    {
        if (IsOwnedPartID(slot, partid))
        {
            if (mInstalledPartIDs[slot] == partid)
            {
                mInstalledPartIDs[slot] = kInvalidPartID;
                return true;
            }
            else
            {
                CACOwnedPartMap::iterator slotList = mOwnedPartIDs.find(slot);
                if (slotList != mOwnedPartIDs.end())
                {
                    eastl::vector<_CACPartID> &parts = (*slotList).second;

                    if (!parts.empty())
                    {
                        for (eastl::vector<_CACPartID>::iterator iter = parts.begin(),
                             iterend = parts.end();
                             iter != iterend; ++iter)
                        {
                            if (partid == *iter)
                            {
                                parts.erase(iter);

                                return true;
                            }
                        }
                    }
                }
            }
        }
    }

    return false;
}
// 0x8387F690
void CACRecord::RemoveAllParts(PARTSLOT slot)
{

    mInstalledPartIDs[slot] = kInvalidPartID;
    CACOwnedPartMap::iterator slotList = mOwnedPartIDs.find(slot);
    if (slotList != mOwnedPartIDs.end())
    {
        slotList->second.clear();
    }
}
/// Sets one morph zone value (the morphs become valid).
// 0x8387F728
bool CACRecord::SetMorphZone(MORPH_ZONES zone, float val)
{
    mRecordData.validMorphes = true;
    mRecordData.morphes[zone] = val;
    return true;
}

// 0x8387F760
float CACRecord::GetMorphZone(MORPH_ZONES zone)
{
    return mRecordData.morphes[zone];
}

// 0x8387F780
bool CACRecord::SetPhysics(ePhysicsSettings slot, float val)
{
    mRecordData.tuningValues[slot] = val;
    return true;
}

// 0x8387F7B0
float CACRecord::GetPhysics(ePhysicsSettings slot)
{
    return mRecordData.tuningValues[slot];
}
/// Logs every installed part's model to Juice (CaCAssetIntoBELogging).
// 0x8387F7D0
bool CACRecord::Checkout()
{

    for (int i = 0; i < MAX_PARTSLOT; ++i)
    {
        SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> >::Instance().CaCAssetIntoBELogging((int)mInstalledPartIDs[i].model());
    }

    return true;
}




CACRecord CACBackEnd::mPlayer[MAX_PLAYERS];
eastl::stack<CACPart> CACBackEnd::mTempPartStack[MAX_PLAYERS];
// 0x8387F848
CACBackEnd::CACBackEnd() : IBackEndModule(BE_MODULE_CAC), IMemcardSavable("CAC")
{

    mNumPartsHash = EA::Memcard::MemcardChunk::StringHash("CACBackend::NumberOfParts");
    mPartModelHash = EA::Memcard::MemcardChunk::StringHash("CACBackend::PartModel");
    mPartTextureHash = EA::Memcard::MemcardChunk::StringHash("CACBackend::PartTexture");
    mPartSlotHash = EA::Memcard::MemcardChunk::StringHash("CACBackend::PartSlot");
    mPartInstalledHash = EA::Memcard::MemcardChunk::StringHash("CACBackend::PartInstalledFlag");
    mTunableHash = EA::Memcard::MemcardChunk::StringHash("CACBackend::PhysicsTunable");
    mMorphZoneHash = EA::Memcard::MemcardChunk::StringHash("CACBackend::MorphZone");
    mSkinColourHash = EA::Memcard::MemcardChunk::StringHash("CACBackend::SkinColour");
    mHairColourHash = EA::Memcard::MemcardChunk::StringHash("CACBackend::HairColour");
    mFaceHairColourHash = EA::Memcard::MemcardChunk::StringHash("CACBackend::FacialHairColour");
    mCharacterValidHash = EA::Memcard::MemcardChunk::StringHash("CACBackend::CharacterAssetsValid");
    mRecordDataHash = EA::Memcard::MemcardChunk::StringHash("CACBackend::CACRecordData");
    mThumbnailSizeHash = EA::Memcard::MemcardChunk::StringHash("CACBackend::ThumbnailSize");
    mThumbnailHash = EA::Memcard::MemcardChunk::StringHash("CACBackend::Thumbnail");
}
// 0x8387F9C8
void CACBackEnd::Init()
{
}
/// Fills stancesList with the stance names of the cac_details attribute collection.
// 0x8387F9D0
void CACBackEnd::GetCharacterStancesAvailable(eastl::vector<eastl::string> &stancesList)
{
    eastl::vector<unsigned __int64> keyVector;
    AttribSysUtils::GetCollections(Attrib::Gen::cac_details::ClassKey(), keyVector);

    XCORE_ASSERT(keyVector.size() == 1);
    Attrib::Gen::cac_details cacAttribs(keyVector[0], 0);
    int count = cacAttribs.Num_mStances();
    for (int i = 0; i < count; ++i)
    {
        stancesList.push_back(cacAttribs.mStances(i));
    }
}
/// Fills stylesList with the style names of the cac_details attribute collection.
// 0x8387FAF8
void CACBackEnd::GetCharacterStylesAvailable(eastl::vector<eastl::string> &stylesList)
{
    eastl::vector<unsigned __int64> keyVector;
    AttribSysUtils::GetCollections(Attrib::Gen::cac_details::ClassKey(), keyVector);

    XCORE_ASSERT(keyVector.size() == 1);
    Attrib::Gen::cac_details cacAttribs(keyVector[0], 0);
    int count = cacAttribs.Num_mStyles();
    for (int i = 0; i < count; ++i)
    {
        stylesList.push_back(cacAttribs.mStyles(i));
    }
}
/// Fills gestureList with the gesture set names of the cac_details attribute collection.
// 0x8387FC20
void CACBackEnd::GetCharacterGestureSetsAvailable(eastl::vector<eastl::string> &gestureList)
{
    eastl::vector<unsigned __int64> keyVector;
    AttribSysUtils::GetCollections(Attrib::Gen::cac_details::ClassKey(), keyVector);

    XCORE_ASSERT(keyVector.size() == 1);
    Attrib::Gen::cac_details cacAttribs(keyVector[0], 0);
    int count = cacAttribs.Num_mGestureSets();
    for (int i = 0; i < count; ++i)
    {
        gestureList.push_back(cacAttribs.mGestureSets(i));
    }
}

// 0x8387FD48
void CACBackEnd::Purge()
{
}


/// Fills parts with the database's unlocked parts of a slot for the player's gender.
/// \return  The number of parts.
// 0x8387FD50
int CACBackEnd::GetPartList(eastl::vector<_CACPartID> &parts, PARTSLOT slot, PLAYERS playerNum)
{
    CACPartDB &db = SingletonHolder<CACPartDB, DynamicMemorySingletonTypeTraits<CACPartDB> >::Get();
    XCORE_ASSERT_MSG(db.IsLoaded(), "Database is not loaded and partlist has been requested. Why isn't the part database loaded?\n");
    return db.GetParts(parts, slot, IsCharacterMale(playerNum), false);
}
/// Fills parts with the parts the player owns in a slot. \return  The size of parts.
// 0x8387FDE8
int CACBackEnd::GetOwnedPartList(eastl::vector<_CACPartID> &parts, PARTSLOT slot, bool includeInstalled, PLAYERS playerNum)
{
    mPlayer[playerNum].GetOwnedPartIDs(parts, slot, includeInstalled);

    return parts.size();
}
/// Fills parts with the parts the player owns in every slot. \return  The size of parts.
// 0x8387FE40
int CACBackEnd::GetAllOwnedPartList(eastl::vector<_CACPartID> &parts, bool includeInstalled, PLAYERS playerNum)
{
    mPlayer[playerNum].GetOwnedPartIDs(parts, includeInstalled);
    return parts.size();
}
// 0x8387FE90
Schema::CharacterSchema *CACBackEnd::GetCACMasterRecipe()
{
    CACPartDB &db = SingletonHolder<CACPartDB, DynamicMemorySingletonTypeTraits<CACPartDB> >::Get();
    XCORE_ASSERT_MSG(db.IsLoaded(), "Request for master CAC recipe failed - CAC Part DB is NOT loaded.");
    return db.GetMasterRecipe();
}

// 0x8387FF00
_CACPartID CACBackEnd::GetInstalledPartID(PARTSLOT slot, PLAYERS playerNum)
{
    return mPlayer[playerNum].GetInstalledPartID(slot);
}
// 0x8387FF50
void CACBackEnd::GetInstalledHairID(_CACPartID &hairID, PLAYERS playerNum)
{
    hairID = GetInstalledPartID(HAIR, playerNum);
    if (hairID == kInvalidPartID)
    {
        eastl::vector<_CACPartID> hairparts;
        GetOwnedPartList(hairparts, HAIR, true, playerNum);

        if (hairparts.size() != 0)
        {
            hairID = hairparts.at(0);
        }
    }
}
// 0x83880010
bool CACBackEnd::SetMorphZone(MORPH_ZONES zone, float val, PLAYERS playerNum)
{
    return mPlayer[playerNum].SetMorphZone(zone, val);
}
// 0x83880058
float CACBackEnd::GetMorphZone(MORPH_ZONES zone, PLAYERS playerNum)
{
    return mPlayer[playerNum].GetMorphZone(zone);
}
// 0x83880098
bool CACBackEnd::SetPhysics(ePhysicsSettings slot, float val, PLAYERS playerNum)
{
    return mPlayer[playerNum].SetPhysics(slot, val);
}
// 0x838800E0
float CACBackEnd::GetPhysics(ePhysicsSettings slot, PLAYERS playerNum)
{
    return mPlayer[playerNum].GetPhysics(slot);
}
// 0x83880120
bool CACBackEnd::Checkout(PLAYERS playerNum)
{
    return mPlayer[playerNum].Checkout();
}
// 0x83880158
bool CACBackEnd::PushPart(CACPart part, PLAYERS playerNum)
{
    mTempPartStack[playerNum].push(part);
    return true;
}
// 0x838801B8
CACPart CACBackEnd::PopPart(PLAYERS playerNum)
{
    CACPart part;

    if (!mTempPartStack[playerNum].empty())
    {
        part = mTempPartStack[playerNum].top();
        mTempPartStack[playerNum].pop();
    }

    return part;
}
/// Overwrites the top of the player's temporary part stack, or pushes the part when the stack is empty.
// 0x838802D0
bool CACBackEnd::ReplaceTopPart(CACPart part, PLAYERS playerNum)
{
    if (!mTempPartStack[playerNum].empty())
    {
        CACPart &topPart = mTempPartStack[playerNum].top();
        topPart = part;
    }
    else
    {
        PushPart(part, playerNum);
    }

    return true;
}
// 0x838803E0
bool CACBackEnd::GetTopPart(CACPart &part, PLAYERS playerNum)
{
    if (!mTempPartStack[playerNum].empty())
    {
        part = mTempPartStack[playerNum].top();
        return true;
    }
    else
        return false;
}

// 0x83880498
bool CACBackEnd::ClearTempPartStack(PLAYERS playerNum)
{
    int size = mTempPartStack[playerNum].size();
    for (int i = 0; i < size; ++i)
    {
        mTempPartStack[playerNum].pop();
    }
    return mTempPartStack[playerNum].empty();
}
// 0x83880530
void CACBackEnd::SaveData()
{
    PLAYERS player;

    for (int i = 0; i < MAX_PLAYERS; ++i)
    {
        player = (PLAYERS)i;
        if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "Saving player %d.\n", i);

        SaveCharacterSettings(player);

        WriteBoolToChunk(mCharacterValidHash, IsCharacterValid(player));
        if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "SaveCharacterParts,%d\n", IsCharacterValid(player));

        if (IsCharacterValid(player))
        {
            SaveInstalledParts(player);
            SaveOwnedParts(player);
            SaveRecordData(player);
        }
    }
}
/// Reads what SaveData wrote: each player is reset first, parts and record data only for a valid character.
// 0x838806A8
void CACBackEnd::LoadData()
{
    PLAYERS player = PLAYER1;
    bool characterValid = false;

    for (int i = 0; i < MAX_PLAYERS; ++i)
    {
        if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "Loading player %d.\n", i);

        player = (PLAYERS)i;

        InitPlayer(player);

        LoadCharacterSettings(player);

        if (ReadHashSkipUnknownHashValues(mCharacterValidHash)) ReadBool(characterValid, true);
        if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "LoadCharacterParts,%d\n", characterValid);


        if (characterValid)
        {
            LoadInstalledParts(player);
            LoadOwnedParts(player);
            LoadRecordData(player);
        }
    }
}
// 0x83880848
void CACBackEnd::SaveCharacterSettings(PLAYERS player)
{
    if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "Character Details:\nDetail,Value\n");

    WriteIntToChunk(mSkinColourHash, GetCharacterSkinColourIndex(player));
    if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "CharacterSkinColour,%d\n", GetCharacterSkinColourIndex(player));

    WriteIntToChunk(mHairColourHash, GetCharacterHairColourIndex(player));
    if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "CharacterHairColour,%d\n", GetCharacterHairColourIndex(player));

    WriteIntToChunk(mFaceHairColourHash, GetCharacterFacialHairColourIndex(player));
    if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "CharacterFacialHairColour,%d\n", GetCharacterFacialHairColourIndex(player));
}
// 0x83880A20
void CACBackEnd::LoadCharacterSettings(PLAYERS player)
{
    int intVal = 0;

    if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "Character Details:\nDetail,Value\n");

    if (ReadHashSkipUnknownHashValues(mSkinColourHash)) ReadInt(intVal, true);
    SetCharacterSkinColourIndex(intVal, player);
    if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "CharacterSkinColour,%d\n", intVal);

    if (ReadHashSkipUnknownHashValues(mHairColourHash)) ReadInt(intVal, true);
    SetCharacterHairColourIndex(intVal, player);
    if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "CharacterHairColour,%d\n", intVal);

    if (ReadHashSkipUnknownHashValues(mFaceHairColourHash)) ReadInt(intVal, true);
    SetCharacterFacialHairColourIndex(intVal, player);
    if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "CharacterFacialHairColour,%d\n", intVal);
}
// 0x83880C48
void CACBackEnd::SaveInstalledParts(PLAYERS player)
{
    if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "Character Installed Parts:\nSlotID,PartID\n");
    _CACPartID partID = kInvalidPartID;


    for (int slot = 0; slot < MAX_PARTSLOT; ++slot)
    {
        partID = GetInstalledPartID((PARTSLOT)slot, player);

        if (partID != kInvalidPartID)
        {
            if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "%d,%#I64x:%#I64x\n", slot, partID.model(), partID.material());
        }
        else
        {
            if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "%d,No Installed Part\n", slot);
        }
        WriteUInt64ToChunk(mPartModelHash, partID.model());
        WriteUInt64ToChunk(mPartTextureHash, partID.material());
    }
}
// 0x83880E38
void CACBackEnd::LoadInstalledParts(PLAYERS player)
{
    _CACPartID partID = kInvalidPartID;
    unsigned __int64 uint64Val = (unsigned __int64)-1;

    if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "Character Installed Parts:\nSlotID,PartID\n");

    for (int slotid = 0; slotid < MAX_PARTSLOT; ++slotid)
    {
        if (ReadHashSkipUnknownHashValues(mPartModelHash)) ReadUInt64(uint64Val, true);
        partID._model = uint64Val;
        if (ReadHashSkipUnknownHashValues(mPartTextureHash)) ReadUInt64(uint64Val, true);
        partID._material = uint64Val;
        if (partID != kInvalidPartID)
        {
            mPlayer[player].SetInstalledPartID((PARTSLOT)slotid, partID);

            if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "%d,%#I64x:%#I64x\n", slotid, partID.model(), partID.material());
        }
        else
        {
            if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "%d,No Installed Part\n", slotid);
        }
    }
}
// 0x83881070
void CACBackEnd::SaveOwnedParts(PLAYERS player)
{
    eastl::vector<_CACPartID> partList;
    eastl::vector<_CACPartID>::iterator partEnd;
    eastl::vector<_CACPartID>::iterator partIter;
    int numParts;
    if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "Character Owned Parts:\nSlotID,PartID\n");

    numParts = GetAllOwnedPartList(partList, false, player);
    WriteIntToChunk(mNumPartsHash, numParts);
    if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "(Player owns %d parts total)\n", numParts);


    for (int slotnum = 0; slotnum < MAX_PARTSLOT; ++slotnum)
    {
        partList.clear();
        if (GetOwnedPartList(partList, (PARTSLOT)slotnum, false, player) > 0)
        {
            for (partIter = partList.begin(),
                 partEnd = partList.end();
                 partIter != partEnd; ++partIter)
            {
                XCORE_ASSERT_MSG(*partIter != kInvalidPartID, "An invalid asset was 'owned' by this character in slot %d\n", slotnum);
                WriteUInt64ToChunk(mPartModelHash, partIter->model());
                WriteUInt64ToChunk(mPartTextureHash, partIter->material());
                WriteIntToChunk(mPartSlotHash, slotnum);
                if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "%d,%#I64x:%#I64x\n", slotnum, partIter->model(), partIter->material());
            }
        }
    }
}
// 0x83881300
void CACBackEnd::LoadOwnedParts(PLAYERS player)
{
    _CACPartID partID = kInvalidPartID;
    int numParts = 0;
    unsigned __int64 uint64Val = 0;
    int intVal = 0;
    PARTSLOT slot = MAX_PARTSLOT;

    if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "Character Owned Parts:\nSlotID,PartID\n");

    if (ReadHashSkipUnknownHashValues(mNumPartsHash)) ReadInt(numParts, true);
    if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "(Player owns %d parts total)\n", numParts);


    while (numParts > 0)
    {
        if (ReadHashSkipUnknownHashValues(mPartModelHash)) ReadUInt64(uint64Val, true);
        partID._model = uint64Val;
        if (ReadHashSkipUnknownHashValues(mPartTextureHash)) ReadUInt64(uint64Val, true);
        partID._material = uint64Val;
        if (ReadHashSkipUnknownHashValues(mPartSlotHash)) ReadInt(intVal, true);
        slot = (PARTSLOT)intVal;

        OwnPart(partID, slot, 0, player);
        if (kbPrintOutSaveLoad) XCORE_PRINT("FE", "%d,%#I64x:%#I64x\n", slot, partID.model(), partID.material());

        --numParts;
    }
}
// 0x83881588
void CACBackEnd::SaveRecordData(PLAYERS player)
{

    const CACRecordData &data = mPlayer[player].GetData();
    WriteDataToChunk(mRecordDataHash, &data, sizeof(CACRecordData));


    const JPEG::tImageBuffer &thumb = mPlayer[player].GetThumbnail();
    WriteIntToChunk(mThumbnailSizeHash, thumb.size);

    if (thumb.size != 0)
    {
        XCORE_ASSERT(thumb.buffer != NULL);
        WriteDataToChunk(mThumbnailHash, thumb.buffer, thumb.size);
    }
}
// 0x83881680
void CACBackEnd::LoadRecordData(PLAYERS player)
{
    CACRecordData &data = mPlayer[player].GetData();

    // Record data.
    bool dataOk = false;
    if (ReadHashSkipUnknownHashValues(mRecordDataHash))
    {
        void *chunkData = NULL;
        unsigned int chunkSize = 0;
        if (ReadData(chunkData, chunkSize, true) && chunkSize == sizeof(CACRecordData))
        {
            rw::core::stdc::MemCopy(&data, chunkData, chunkSize);

            dataOk = true;
        }
    }


    if (!dataOk)
    {
        XCORE_SPAM("Warning: Invalid CACRecordData, defaulting to zero\n");
        data.Reset();
    }

    // Thumbnail: its size, then its bytes, copied into a new buffer the record owns.
    bool thumbOk = false;
    if (ReadHashSkipUnknownHashValues(mThumbnailSizeHash))
    {
        int size;
        if (ReadInt(size, true) && size != 0)
        {
            if (ReadHashSkipUnknownHashValues(mThumbnailHash))
            {
                void *thumbnailData = NULL;
                unsigned int thumbnailDataSize = 0;
                if (ReadData(thumbnailData, thumbnailDataSize, true) && thumbnailDataSize != 0)
                {
                    JPEG::tImageBuffer buffer;
                    buffer.size = thumbnailDataSize;
                    buffer.buffer = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_CAC).Alloc(buffer.size, "CACThumb", EA::Allocator::MEM_PERM);
                    rw::core::stdc::MemCopy(buffer.buffer, thumbnailData, thumbnailDataSize);

                    mPlayer[player].SetThumbnail(buffer);
                    thumbOk = true;
                }
            }
        }
    }


    if (!thumbOk)
    {
        XCORE_SPAM("Warning: Invalid CAC Thumbnail, clearing\n");
        mPlayer[player].SetThumbnail(JPEG::tImageBuffer());
    }
}


/// Resets every player's CAC record.
// 0x83881918
void CACBackEnd::DefaultData()
{
    for (int i = 0; i < MAX_PLAYERS; ++i)
    {
        InitPlayer((PLAYERS)i);
    }
}
/// Size of the CAC save header (SaveCACHeaderData).
// 0x83881968
unsigned int CACBackEnd::GetCACHeaderSize()
{
    return sizeof(int);
}


/// Writes the CAC save header: one int tag, 0x000D00D3.
// 0x83881978
bool CACBackEnd::SaveCACHeaderData(char *writeBuffer)
{
    int tempInt = 0x000D00D3;

    rw::core::stdc::MemCopy(writeBuffer, &tempInt, sizeof(tempInt));

    return true;
}

/// Fills parts with the database entries of the player's installed parts (a slot with none is reported).
// 0x838819C0
void CACBackEnd::GetInstalledParts(eastl::vector<CACPart> &parts, PLAYERS playerNum)
{
    CACPartDB &db = SingletonHolder<CACPartDB, DynamicMemorySingletonTypeTraits<CACPartDB> >::Get();
    XCORE_ASSERT_MSG(db.IsLoaded(), "Request to get installed parts from CACBE failed - CAC parts database not yet loaded.");

    _CACPartID pid;
    CACPart part;

    for (int i = 0; i < MAX_PARTSLOT; ++i)
    {
        pid = mPlayer[playerNum].GetInstalledPartID((PARTSLOT)i);
        if (pid != kInvalidPartID)
        {
            db.GetPart(part, pid);
            parts.push_back(part);
        }
        else
        {
            XCORE_PRINT("FE", "** CAC ** : No installed or default part for slot %d.\n", i);
        }
    }
}


// 0x83881B10
bool CACBackEnd::IsCharacterStanceRegular(PLAYERS playerNum)
{
    return mPlayer[playerNum].GetCharacterStance() == eCACCharacterStance_Regular;
}

/// Installs a part in the slot the database gives it. \return  False when the database is not loaded or has no such part.
// 0x83881B58
bool CACBackEnd::InstallPart(const _CACPartID &partid, bool updateCash, PLAYERS playerNum, eastl::vector<PARTSLOT> *affectedSlots)
{
    CACPartDB &db = SingletonHolder<CACPartDB, DynamicMemorySingletonTypeTraits<CACPartDB> >::Get();
    XCORE_ASSERT_MSG(db.IsLoaded(), "Request to install a part failed - CAC parts database is not yet loaded.");

    if (db.IsLoaded())
    {
        const CACPart *part = db.GetPart(partid);
        if (part != NULL)
        {
            PARTSLOT slot = part->GetSlot();
            return InstallPart(partid, slot, updateCash, playerNum, affectedSlots);
        }
    }

    return false;
}
/// Empties a slot (the hair slot also loses its owned parts) and installs whatever the slot then needs.
// 0x83881C30
bool CACBackEnd::UninstallPart(PARTSLOT slot, PLAYERS playerNum, eastl::vector<PARTSLOT> *affectedSlots)
{


    if (slot != HAIR)
    {
        mPlayer[playerNum].ExchangePart(slot, kInvalidPartID);
    }
    else
    {
        mPlayer[playerNum].RemoveAllParts(slot);
    }
    return InstallPart(kInvalidPartID, slot, false, playerNum, affectedSlots);
}


// 0x83881CD0
bool CACBackEnd::InstallPart(const _CACPartID &partid, PARTSLOT slot, bool applyCost, PLAYERS playerNum, eastl::vector<PARTSLOT> *affectedSlots)
{
    bool installOK = (partid == kInvalidPartID);

    if (!installOK)
    {
        // Pay for the part.
        ProfileBackEnd *profilebe = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PROFILE));
        StatsBackEnd *statsBackEnd = static_cast<StatsBackEnd *>(BackEndManager::GetInterface(BE_MODULE_STATS));

        CACPricetag pricedItem;
        pricedItem.Set(partid, playerNum);
        if (!applyCost)
        {
            pricedItem.ApplyDiscount(100);
        }

        if (pricedItem.Affordable() && pricedItem.Unlocked())
        {
            if (!pricedItem.Owned() && pricedItem.UndiscountedCost() > 0)
            {
                profilebe->RemoveFromCash(pricedItem.Cost());
                statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Buy_An_Item, 1.0f, false);
                FEBackEnd *feBackEnd = static_cast<FEBackEnd *>(BackEndManager::GetInterface(BE_MODULE_FE));
                eFESkateShopTypes shopType = feBackEnd->GetSkateShopType();
                if (shopType == eFESkateShopTypes_Street)
                {
                    statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Shopping_At_Joel_Money_Spent, pricedItem.FloatCost(), false);
                }
                else if (shopType == eFESkateShopTypes_Punk)
                {
                    statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Shopping_At_Slappy_Money_Spent, pricedItem.FloatCost(), false);
                }
                else if (shopType == eFESkateShopTypes_Adidas)
                {
                    statsBackEnd->UpdateStats(StatsBackEnd::eStatistic_Shopping_At_Adidas_Money_Spent, pricedItem.FloatCost(), false);
                }
            }

            installOK = true;
        }
    }

    if (installOK)
    {
        eastl::map<PARTSLOT, _CACPartID> partsToInstall;
        GetInstallListForPart(partsToInstall, partid, slot, playerNum);
        CACPartDB &db = SingletonHolder<CACPartDB, DynamicMemorySingletonTypeTraits<CACPartDB> >::Get();
        eastl::map<PARTSLOT, _CACPartID>::iterator iter = partsToInstall.begin();
        eastl::map<PARTSLOT, _CACPartID>::iterator endparts = partsToInstall.end();
        for (; iter != endparts; ++iter)
        {
            switch (iter->first)
            {
                case ARM:
                case LEG:
                case ROSTRAL:
                    // Skin parts and the face just replace what is there (nothing becomes owned).
                    mPlayer[playerNum].ReplaceInstalledPart(iter->first, iter->second);
                    break;

                case HAIR:
                    if (iter->second == kInvalidPartID)
                    {
                        // No hair to install (a hat hides it): keep the player's hair as the only owned one.
                        if (partid != kInvalidPartID)
                        {
                            _CACPartID hairID = partid;
                            if (slot != HAIR)
                            {
                                GetInstalledHairID(hairID, playerNum);
                            }
                            mPlayer[playerNum].RemoveAllParts(HAIR);
                            mPlayer[playerNum].SetOwnedPartID(HAIR, hairID);
                        }
                        else
                        {
                            mPlayer[playerNum].ExchangePart(iter->first, iter->second);
                        }
                    }
                    else
                    {
                        mPlayer[playerNum].RemoveAllParts(HAIR);
                        mPlayer[playerNum].ReplaceInstalledPart(iter->first, iter->second);
                    }
                    break;

                case HAT:
                {
                    // The hat type follows the installed hat.
                    const CACPart *hatpart = db.GetPart(iter->second, HAT);
                    if (hatpart != NULL)
                    {
                        SetCharacterHatType(hatpart->GetHatType(), playerNum);
                    }
                    else
                    {
                        SetCharacterHatType(Schema::eHatType_None, playerNum);
                    }

                    mPlayer[playerNum].SetInstalledPartID(iter->first, iter->second);
                    break;
                }

                default:
                    mPlayer[playerNum].SetInstalledPartID(iter->first, iter->second);
            }

            if (affectedSlots != NULL)
            {
                affectedSlots->push_back(iter->first);
            }
        }
        return true;
    }

    return false;
}






// 0x83882288
void CACBackEnd::GetInstallListForPart(eastl::map<PARTSLOT, _CACPartID> &partsToInstall, const _CACPartID &installPartID, PARTSLOT installSlot, PLAYERS playerNum)
{
    partsToInstall.clear();

    _CACPartID assocPartID = kInvalidPartID;
    PARTSLOT assocSlot = MAX_PARTSLOT;

    CACPartDB &db = SingletonHolder<CACPartDB, DynamicMemorySingletonTypeTraits<CACPartDB> >::Get();

    switch (installSlot)
    {
        case HAIR:
        {
            _CACPartID hatid = mPlayer[playerNum].GetInstalledPartID(HAT);
            _CACPartID hairid = kInvalidPartID;
            db.GetHairModelForHat(hairid, hatid, installPartID); // the hair model that fits under the hat
            partsToInstall.insert(eastl::make_pair(installSlot, hairid));

            // The face variant for the new hair colour (corn rows keep the default colour 4).
            _CACPartID rostralID = mPlayer[playerNum].GetInstalledPartID(ROSTRAL);
            _CACPartID altRostralID = kInvalidPartID;
            int haircolour = 4;
            const CACPart *hairpart = db.GetPart(hairid, HAIR);
            if (hairpart != NULL && hairpart->GetHairStyle() != eCACHeadHair_CornRows)
            {
                haircolour = hairpart->GetHairColourIndex();
            }
            db.GetAlternateRostralByHairColour(altRostralID, rostralID, haircolour);
            partsToInstall.insert(eastl::make_pair(ROSTRAL, altRostralID));
            break;
        }

        case SKATE_DECK:
            db.GetInGameSkateboard(assocPartID, installPartID);
            partsToInstall.insert(eastl::make_pair(installSlot, assocPartID));

            break;

        case BOTTOM:
            assocPartID = GetInstalledPartID(BELT, playerNum);
            if (assocPartID != kInvalidPartID)
            {
                if (db.DoesPantPartSupportBelt(installPartID)) // a belt stays only on pants that support one
                {
                    partsToInstall.insert(eastl::make_pair(BELT, assocPartID));
                }
                else
                {
                    partsToInstall.insert(eastl::make_pair(BELT, kInvalidPartID));
                }
            }
            partsToInstall.insert(eastl::make_pair(installSlot, installPartID));

            break;

        default:
            partsToInstall.insert(eastl::make_pair(installSlot, installPartID));
    }

    GetAssociatedSkinForPart(assocPartID, assocSlot, installSlot, installPartID, playerNum);
    if (assocSlot != MAX_PARTSLOT)
    {
        partsToInstall.insert(eastl::make_pair(assocSlot, assocPartID));
    }

    GetAssociatedHairForHat(assocPartID, assocSlot, installSlot, installPartID, playerNum);
    if (assocSlot != MAX_PARTSLOT)
    {
        partsToInstall.insert(eastl::make_pair(assocSlot, assocPartID));
    }
}
// 0x838826C0
void CACBackEnd::GetAssociatedHairForHat(_CACPartID &hairpartid, PARTSLOT &hairslot, PARTSLOT slot, const _CACPartID &partid, PLAYERS playerNum)
{
    hairpartid = kInvalidPartID;
    hairslot = MAX_PARTSLOT;

    if (slot == HAT)
    {
        CACPartDB &db = SingletonHolder<CACPartDB, DynamicMemorySingletonTypeTraits<CACPartDB> >::Get();

        eastl::vector<_CACPartID> partids;
        mPlayer[playerNum].GetOwnedPartIDs(partids, HAIR, true);

        if (partids.size() != 0)
        {

            if (partids.size() != 1)
            {
                XCORE_PRINT("FE", "Player currently owns %d HAIR parts. This is an ERROR! Player should only ever own 0 or 1 hair part. Ever.\n", partids.size());
            }

            _CACPartID currentHair = partids.at(0);
            db.GetHairModelForHat(hairpartid, partid, currentHair);
            hairslot = HAIR;
        }
    }
}
// 0x83882830
void CACBackEnd::GetAssociatedSkinForPart(_CACPartID &skinpartid, PARTSLOT &skinslot, PARTSLOT slot, const _CACPartID &partid, PLAYERS playerNum)
{
    skinpartid = kInvalidPartID;
    skinslot = MAX_PARTSLOT;


    switch (slot)
    {
        case OUTER_TORSO:
        {
            skinslot = ARM;
        }
        break;

        case BOTTOM:
        {
            skinslot = LEG;
        }
    }



    if (skinslot != MAX_PARTSLOT)
    {
        CACPartDB &db = SingletonHolder<CACPartDB, DynamicMemorySingletonTypeTraits<CACPartDB> >::Get();
        XCORE_ASSERT_MSG(db.IsLoaded(), "Request to get associated skin parts failed, CAC parts database is not yet loaded.");

        int skincolourindex = GetCharacterSkinColourIndex(playerNum);
        db.GetAssociatedSkinPart(skinpartid, partid, skincolourindex);
    }
}


// 0x83882938
bool CACBackEnd::ExchangeInstalledPart(_CACPartID partid, PARTSLOT slot, bool applyCostDiff, PLAYERS playerNum)
{
    CACPartDB &db = SingletonHolder<CACPartDB, DynamicMemorySingletonTypeTraits<CACPartDB> >::Get();
    XCORE_ASSERT_MSG(db.IsLoaded(), "Request to exchange a part failed, CAC parts DB is not yet loaded.");

    const CACPart *part = NULL;

    int cash = 0;
    int cost = 0;

    if (applyCostDiff)
    {
        // Cost difference between the new part and the installed one.
        ProfileBackEnd *profilebe = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PROFILE));
        cash = profilebe->GetTotalCash();

        part = db.GetPart(partid, slot);
        if (part != NULL)
        {
            cost = part->GetCost();
        }

        part = db.GetPart(mPlayer[playerNum].GetInstalledPartID(slot), slot);
        if (part != NULL)
        {
            cost -= part->GetCost();
        }

        // Binary bug, kept: the cash is taken before the check below, so it goes even when the exchange fails.
        profilebe->RemoveFromCash(cost);
    }

    if (cash >= cost)
    {
        mPlayer[playerNum].ExchangePart(slot, partid);

        if (slot == HAT)
        {
            part = db.GetPart(partid, slot);
            if (part != NULL)
            {
                SetCharacterHatType(part->GetHatType(), playerNum);
            }
            else
            {
                SetCharacterHatType(Schema::eHatType_None, playerNum);
            }
        }
    }



    return cash >= cost;
}
// 0x83882B30
bool CACBackEnd::OwnPart(_CACPartID partid, PARTSLOT slot, int cost, PLAYERS playerNum)
{
    ProfileBackEnd *profilebe = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PROFILE));
    int cash = profilebe->GetTotalCash();

    if (cash >= cost)
    {
        profilebe->RemoveFromCash(cost);
        mPlayer[playerNum].SetOwnedPartID(slot, partid);
    }

    return cash >= cost;
}

/// True when the player has a face (rostral) installed and a recipe in the record data.
// 0x83882BE8
bool CACBackEnd::IsCharacterValid(PLAYERS playerNum)
{
    // A character needs a face, and record data with a recipe.


    return GetInstalledPartID(ROSTRAL, playerNum) != kInvalidPartID && GetRecordData(playerNum).IsValid();
}

/// Resets the player's CAC record.
// 0x83882C70
void CACBackEnd::InitPlayer(PLAYERS playerNum)
{

    mPlayer[playerNum].Init();
}

/// Packs the character recipe into the player's record data (recipeData, recipeDatasize).
// 0x83882CA8
void CACBackEnd::SerializeRecipe(Schema::CharacterSchema *recipe, PLAYERS playerNum)
{
    CACRecordData &data = GetRecordData(playerNum);

    Sk8::ByteStream bs;
    bs.Attach(data.recipeData, CACRecordData::RecipeMaxSize);

    recipe->Lock(__FILE__, __LINE__);
    recipe->Pack(bs);
    recipe->Unlock();

    XCORE_ASSERT(!bs.HadError());
    data.recipeDatasize = bs.GetPos();
}
// 0x83882D60
void CACBackEnd::GetInstalledSkinParts(eastl::vector<_CACPartID> &parts, PLAYERS playerNum)
{
    parts.push_back(mPlayer[playerNum].GetInstalledPartID(ARM));
    parts.push_back(mPlayer[playerNum].GetInstalledPartID(LEG));
}


// 0x83882DE0
unsigned int CACBackEnd::GetTotalNumberOfPurchaseableItems()
{
    return mTotalNumberOfPurchaseableItems;
}
// 0x83882DF0
void CACBackEnd::SetTotalNumberOfPurchaseableItems(unsigned int numItems)
{
    mTotalNumberOfPurchaseableItems = numItems;
}

/// Number of parts the player owns (installed ones included) that cost something.
// 0x83882E08
int CACBackEnd::GetNumberOfItemsPurchased(PLAYERS playerNum)
{
    eastl::vector<_CACPartID> parts;
    mPlayer[playerNum].GetOwnedPartIDs(parts, true);

    CACPartDB &db = SingletonHolder<CACPartDB, DynamicMemorySingletonTypeTraits<CACPartDB> >::Get();
    const CACPart *part = NULL;
    int count = 0;
    eastl::vector<_CACPartID>::iterator iter;
    eastl::vector<_CACPartID>::iterator partsend;
    for (iter = parts.begin(),
         partsend = parts.end();
         iter != partsend; ++iter)
    {
        part = db.GetPart(*iter);
        if (part != NULL && part->GetCost() > 0)
        {
            ++count;
        }
    }

    return count;
}
// 0x83882F08
int CACBackEnd::GetNumberOfItemsOwned(PARTSLOT slot, PLAYERS playerNum)
{
    eastl::vector<_CACPartID> parts;
    mPlayer[playerNum].GetOwnedPartIDs(parts, slot, true);
    return parts.size();
}
// 0x83882F88
void CACBackEnd::GetCharacterBeardAttributes(eCACBeard &beardstyle, int &beardcolour, PLAYERS playerNum)
{
    beardstyle = eCACBeard_None;
    beardcolour = -1;

    _CACPartID faceID = mPlayer[playerNum].GetInstalledPartID(ROSTRAL);
    XCORE_ASSERT_MSG(faceID != kInvalidPartID, "Request for beard style occurred when NO ROSTRAL is currently installed for player %d\n", playerNum);

    CACPartDB &db = SingletonHolder<CACPartDB, DynamicMemorySingletonTypeTraits<CACPartDB> >::Get();
    const CACPart *face = db.GetPart(faceID, ROSTRAL);
    if (face != NULL)
    {
        beardstyle = face->GetBeardStyle();
        beardcolour = face->GetBeardColourIndex();
    }
}

} // namespace BE
} // namespace Sk8
