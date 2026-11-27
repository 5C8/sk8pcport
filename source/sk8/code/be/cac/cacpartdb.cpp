// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::CACPartDB: the create-a-character parts database (the parts file, its string table and the
/// master character recipe): loading and unloading, part lookups by id, slot, brand and attribute, and the
/// hair, skin, hat and skateboard part relations.

#include "cacpartdb.h"

#include "be_cac.h"
#include "assets/gameassetmanager.h"
#include "be/be_game.h"
#include "be/be_unlockables.h"
#include "Localizer/localizer.hpp"
#include "net/netfourcc.h"
#include "recipes/schemamanager.h"
#include "rw/core/filesys/directory.h"
#include "rw/core/timer/detail/inlines.h"
#include "util/ptrutil.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/xallocator.h"

#include <ctype.h>

/// Manufacturer hash of a part without a brand (label unknown; same value as cacpart.cpp kCACPartNoManufacturer).
enum { kPartDBNoManufacturer = 0x3B0ACA82 };

namespace Sk8 {
namespace BE {

const int CACPartDB::mPartSlotCounts[14] = {
    24,
    7,
    151,
    5,
    81,
    101,
    32,
    43,
    1160,
    158,
    27,
    85,
    1180,
    15
};
const char *CACPartDB::mCorrectedLockgroup = "band_he_a1_besttrick02";
const char *CACPartDB::mPartAttribKeys[24] = {
    "FE.lockGroup",
    "model",
    "materialvariant",
    "FE.assetCost",
    "FE.InnerModel",
    "FE.IsInner",
    "FE.StyleGroup",
    "FE.manufID",
    "FE.female",
    "FE.skinModel1",
    "FE.textureType",
    "FE.defaultGroup",
    "FE.isSponsored",
    "FE.hatType",
    "FE.skintone",
    "FE.inGameMatVar",
    "FE.beardStyle",
    "FE.beardColor",
    "FE.hairColor",
    "FE.hairStyle",
    "FE.sponsorshipID",
    "FE.pantType",
    "FE.skateShop",
    "FE.wristSupport"
};
const char *CACPartDB::mPartSlotNames[14] = {
    "Arm",
    "Belt",
    "Feet",
    "Glasses",
    "Hair",
    "Hat",
    "Leg",
    "Pants",
    "Rostral",
    "SkateBoard",
    "SkateTruck",
    "SkateWheel",
    "OuterTorso",
    "Wristband"
};

#line 16
/// Times a load step: prints "<name> took <seconds> seconds to load" when it goes out of scope.
struct LoadTimer
{
private:
    const char *mName;
    xcore::StopWatch mWatch;
public:
    // 0x838E81D8
    LoadTimer(const char *name) : mName(name), mWatch(rw::core::timer::Stopwatch::UnitsSeconds)
    {
        mWatch.Restart();
    }
    // 0x838E8228
    ~LoadTimer()
    {
        xcore::ConsolePrintFunction("%s took %.4f seconds to load\n", mName, mWatch.GetElapsedTimeFloat());
    }
};


































/// Passes the completed master recipe request on to the database (loaded or unloaded).
// 0x83883440
void CACPartDBSchemaLoadedCallback::OnComplete(assman::cAssetID assetID)
{
    CACPartDB &db = SingletonHolder<CACPartDB, DynamicMemorySingletonTypeTraits<CACPartDB> >::Get();
    if (mLoading)
    {
        db.CharacterRecipeLoaded(assetID);
    }
    else
    {
        db.CharacterRecipeUnloaded(assetID);
    }
}

// 0x838834A0
const char *CACPartDB::ConvertToComponentString(PARTSLOT slot) const
{
    XCORE_ASSERT_MSG(slot != MAX_PARTSLOT, "Requested string name of parts slot upper limit\n");
    return mPartSlotNames[slot];
}
// 0x83883510
const PARTSLOT CACPartDB::ConvertToPartslot(const char *slotname) const
{
    eastl::fixed_map<unsigned int,enum PARTSLOT,14,0,eastl::less<unsigned int>,eastl::allocator>::const_iterator found = mReversePartSlotMapping.find(GetStringHash(slotname));
    if (found != mReversePartSlotMapping.end())
    {
        return found->second;
    }
    return MAX_PARTSLOT;
}
/// The master recipe finished loading: keep it and mark the database loaded.
// 0x83883598
void CACPartDB::CharacterRecipeLoaded(assman::cAssetID recipeID)
{
    mSchema = SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryObject<Schema::CharacterSchema>(recipeID);
    mSchemaAssetID = recipeID;
    mDBStatus = eDBStatus_Loaded;
}

/// The master recipe finished unloading: the database is unloaded.
// 0x838835F8
void CACPartDB::CharacterRecipeUnloaded(assman::cAssetID recipeID)
{
    mDBStatus = eDBStatus_Unloaded;
}








/// Builds the attribute-key and slot-name hash maps and creates the recipe callback.
// 0x83883610
CACPartDB::CACPartDB()
    : mSchemaAssetID(), mSchema(NULL), mSchemaLoader(NULL), mDBStatus(eDBStatus_Unloaded), mReverseHashKeyMap(), mNumPartsForSale(0), mReversePartSlotMapping(), mPartData(NULL), mPartHeader(NULL), mParts(NULL), mStringData(NULL), mStringCount(0)
{
    int i = 0;
    for (i = 0; i < eCACPartAttribute_Count; ++i)
    {
        mPartAttribHashes[i] = GetStringHash(mPartAttribKeys[i]);
        mReverseHashKeyMap.insert(mPartAttribHashes[i]);
        mReverseHashKeyMap[mPartAttribHashes[i]] = (eCACPartAttribute)i;
    }


    unsigned int slotHash = 0;
    for (i = 0; i < MAX_PARTSLOT; ++i)
    {
        slotHash = GetStringHash(mPartSlotNames[i]);
        mReversePartSlotMapping.insert(slotHash);
        mReversePartSlotMapping[slotHash] = (PARTSLOT)i;
    }


    mSchemaLoader = new (kMemCategory_CAC, "CACPartDB::CallbackMechanism", 0) CACPartDBSchemaLoadedCallback;
}

// 0x83883840
CACPartDB::~CACPartDB()
{
    delete mSchemaLoader; mSchemaLoader = NULL;

    XCORE_ASSERT_MSG(IsUnloaded(), "Database destructor called before unloading database completed. Unload database before destruction!");
}
/// Starts loading the master character recipe (the game's CAC file); CharacterRecipeLoaded completes it.
// 0x83883910
void CACPartDB::LoadRecipe()
{
    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Loading, "Call to load CAC recipe occurs when db is not in the loading state! Current state is %d.", mDBStatus);
    if (mDBStatus == eDBStatus_Loading)
    {
        LoadTimer timer("Loading Recipe");

        GameBackEnd *gameBackEnd = static_cast<GameBackEnd *>(BackEndManager::GetInterface(BE_MODULE_GAME));
        mSchemaLoader->mLoading = true;

        SchemaManager *schemaMan = &SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> >::Get();
        schemaMan->LoadSchemaFromFile(gameBackEnd->GetCACFile(), Schema::CharacterSchema::Category_CreateACharacter, mSchemaLoader, NULL, kMemCategory_CharCAC, NULL, Schema::CharacterSchema::CloneType_NoClone);
    }
}
// 0x83883A20
void CACPartDB::UnloadRecipe()
{
    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Unloading, "Request to unload CAC database master recipe occurs when the database is NOT in the unloading state. Current " "state of database is %d", mDBStatus);
    if (mDBStatus == eDBStatus_Unloading)
    {
        if (mSchema != NULL)
        {
            mSchemaLoader->mLoading = false;
            SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> >::Get().RequestUnload(mSchema, mSchemaLoader);
        }
        mSchema = NULL;
        mSchemaAssetID = assman::kNullAssetID;
    }
}
// 0x83883B00
void CACPartDB::LoadDatabase()
{
    XCORE_ASSERT_MSG(mDBStatus != eDBStatus_Unloading, "Request to load database occurs when the database is currently unloading. Wait until the db is fully unloaded" " before calling Load again.");
    if (mDBStatus == eDBStatus_Unloaded)
    {
        mDBStatus = eDBStatus_Loading;

        LoadStrings();
        LoadParts();
        LoadRecipe();
        DoStatsTracking();

        FixData();
    }
}
// 0x83883BA0
void CACPartDB::UnloadDatabase()
{
    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Loaded, "Request to unload CAC database occured when the database was not in the Loaded state. Current state is %d.", mDBStatus);
    if (mDBStatus == eDBStatus_Loaded)
    {
        mDBStatus = eDBStatus_Unloading;

        xcore::Allocator &allocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_CAC);
        allocator.Free(mStringData, 0);
        allocator.Free(mPartData, 0);
        mStringData = NULL;
        mPartData = NULL;
        mPartHeader = NULL;
        mStrings = NULL;
        mStringCount = 0;

        UnloadRecipe();

        ClearStats();
    }
}

// 0x83883CD8
_CACPartID CACPartDB::GetPartID(CACPart &part)
{
    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Loaded, "Request to GetPartID from CAC database occured when the database was not in the Loaded state. Current state is %d.", mDBStatus);
    return part.GetPartDatabaseID();
}

// 0x83883D58
void CACPartDB::GetAlternateSkinColourPartID(_CACPartID &altSkinID, const _CACPartID &skinID, const int colourIndex) const
{
    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Loaded, "Request to GetAlternateSkinColourPartID from CAC database occured when the database was not in the Loaded sta" "te. Current state is %d.", mDBStatus);
    altSkinID = skinID;


    const CACPart *skinpart = GetPart(skinID);

    if (skinpart != NULL)
    {
        PARTSLOT slot = skinpart->GetSlot();
        switch (slot)
        {
            case ROSTRAL:
                GetRostralID(altSkinID, colourIndex, skinpart->GetHairColourIndex(), skinpart->GetBeardStyle(), skinpart->GetBeardColourIndex());
                if (altSkinID == kInvalidPartID)
                {
                    altSkinID = skinID;
                }
                break;


            case OUTER_TORSO:
                if (skinpart->HasSkinModel())
                {
                    break;
                }
                // A torso without its own skin model falls through to the arm/leg search.


            case ARM:
            case LEG:
                for (const CACPart *partBegin = PartBegin(slot),
                    *partEnd = PartEnd(slot);
                    partBegin != partEnd; ++partBegin)
                {
                    if (partBegin->GetModelID() == skinID.model() && partBegin->GetSkinToneIndex() == colourIndex)
                    {
                        altSkinID = partBegin->GetPartDatabaseID();
                        break;
                    }
                }
        }
    }
}
/// Copies a part out of the database.
/// \return True when the part exists.
// 0x83883F80
bool CACPartDB::GetPart(CACPart &part, const _CACPartID &id) const
{
    const CACPart *foundpart = GetPart(id);
    if (foundpart != NULL)
    {
        part = *foundpart;
    }
    return foundpart != NULL;
}
/// \return The part with this id in any slot, or NULL.
// 0x83884028
const CACPart *CACPartDB::GetPart(const _CACPartID &partid) const
{
    const CACPart *partref = NULL;
    for (int i = 0; i < MAX_PARTSLOT && partref == NULL; ++i)
    {
        partref = GetPart(partid, (PARTSLOT)i);
    }
    return partref;
}





/// \return The part with this id in a slot (binary search: a slot's parts are sorted by id), or NULL.
// 0x838840A0
const CACPart *CACPartDB::GetPart(const _CACPartID &partid, PARTSLOT slot) const
{
    XCORE_ASSERT(mPartHeader != NULL);
    if (mPartHeader != NULL)
    {
        if (slot != MAX_PARTSLOT)
        {
            struct S // 0x83884198: S::Compare (the lower_bound order: by part id)
            {
                static bool Compare(const CACPart &part, const _CACPartID &partid)
                {
                    return part.GetPartDatabaseID() < partid;
                }
            };

            const CACPart *partBegin = PartBegin(slot);
            const CACPart *partEnd = PartEnd(slot);
            const CACPart *partFound = eastl::lower_bound(partBegin, partEnd, partid, S::Compare);
            if (partFound != partEnd && partFound->GetPartDatabaseID() == partid)
            {
                return partFound;
            }
        }
    }

    return NULL;
}

// 0x838841E0
int CACPartDB::GetParts(eastl::vector<_CACPartID,eastl::allocator> &partids, PARTSLOT slot, unsigned int manufacturerID) const
{
    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Loaded, "Request to GetParts from CAC database occured when the database was not in the Loaded state. Current state is %d.", mDBStatus);
    int numAdded = 0;
    if (mDBStatus == eDBStatus_Loaded)
    {
        for (const CACPart *partBegin = PartBegin(slot),
            *partEnd = PartEnd(slot);
            partBegin != partEnd; ++partBegin)
        {
            if (manufacturerID == 0 || partBegin->GetManufacturerHALID() == manufacturerID)
            {
                partids.push_back(partBegin->GetPartDatabaseID());
                numAdded++;
            }
        }
    }
    return numAdded;
}
/// Appends a slot's parts of one brand (0: every part).
/// \return The number of parts appended.
// 0x838842F8
int CACPartDB::GetParts(xcore::xvector<CACPart const *,9,0> &partrefs, PARTSLOT slot, unsigned int manufacturerID) const
{
    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Loaded, "Request to GetParts (ref) from CAC database occured when the database was not in the Loaded state. Current state is %d.", mDBStatus);
    int numAdded = 0;
    if (mDBStatus == eDBStatus_Loaded)
    {
        for (const CACPart *partBegin = PartBegin(slot),
            *partEnd = PartEnd(slot);
            partBegin != partEnd; ++partBegin)
        {
            if (manufacturerID == 0 || partBegin->GetManufacturerHALID() == manufacturerID)
            {
                partrefs.push_back(partBegin);
                numAdded++;
            }
        }
    }
    return numAdded;
}

// 0x83884400
int CACPartDB::GetPartsByModelID(eastl::vector<_CACPartID,eastl::allocator> &partids, assman::cAssetID modelID, PARTSLOT slot) const
{
    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Loaded, "Request to GetParts from CAC database occured when the database was not in the Loaded state. Current state is %d.", mDBStatus);
    int numAdded = 0;

    if (mDBStatus == eDBStatus_Loaded)
    {
        for (const CACPart *partBegin = PartBegin(slot),
            *partEnd = PartEnd(slot);
            partBegin != partEnd; ++partBegin)
        {
            // Shipped bug, kept: tests and adds partEnd (one past the slot's last part), not partBegin.
            if (partEnd->GetModelID() == modelID)
            {
                partids.push_back(partEnd->GetPartDatabaseID());
                numAdded++;
            }
        }
    }

    return numAdded;
}

// 0x83884518
int CACPartDB::GetParts(eastl::vector<_CACPartID,eastl::allocator> &partids, PARTSLOT slot, bool isMale, bool includeLocked) const
{
    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Loaded, "Request to GetParts from CAC database occured when the database was not in the Loaded state. Current state is %d.", mDBStatus);
    int numAdded = 0;
    if (mDBStatus == eDBStatus_Loaded)
    {
        bool includePart = false;
        const CACPart *partBegin;
        const CACPart *partEnd;
        UnlockablesBackEnd *ulbe = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(BE_MODULE_UNLOCKABLES));
        xcore::xfixed_string<char,64,9,0,0> lockgroup;
        for (partBegin = PartBegin(slot),
            partEnd = PartEnd(slot);
            partBegin != partEnd; ++partBegin)
        {
            includePart = partBegin->GetSlot() == slot;
            includePart = includePart && partBegin->IsMale() == isMale;
            if (includePart && !includeLocked)
            {

                if (partBegin->HasLockGroup())
                {
                    includePart = ulbe->IsUnlocked(UnlockablesBackEnd::eUNLOCK_CLOTHING, UnlockablesBackEnd::GetStringHash(GetLockGroup(partBegin->GetPartDatabaseID())));
                }
            }


            if (includePart)
            {
                partids.push_back(partBegin->GetPartDatabaseID());
                numAdded++;
            }
        }
    }
    return numAdded;
}
// 0x83884700
int CACPartDB::GetParts(xcore::xvector<CACPart const *,9,0> &partrefs, PARTSLOT slot, bool isMale, bool includeLocked) const
{
    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Loaded, "Request to GetParts (ref) from CAC database occured when the database was not in the Loaded state. Current state is %d.", mDBStatus);
    int numAdded = 0;
    if (mDBStatus == eDBStatus_Loaded)
    {
        bool includePart = false;
        const CACPart *partBegin;
        const CACPart *partEnd;
        UnlockablesBackEnd *ulbe = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(BE_MODULE_UNLOCKABLES));
        xcore::xfixed_string<char,64,9,0,0> lockgroup;
        for (partBegin = PartBegin(slot),
            partEnd = PartEnd(slot);
            partBegin != partEnd; ++partBegin)
        {
            includePart = partBegin->GetSlot() == slot;
            includePart = includePart && partBegin->IsMale() == isMale;
            if (includePart && !includeLocked)
            {

                if (partBegin->HasLockGroup())
                {
                    includePart = ulbe->IsUnlocked(UnlockablesBackEnd::eUNLOCK_CLOTHING, UnlockablesBackEnd::GetStringHash(GetLockGroup(partBegin->GetPartDatabaseID())));
                }
            }


            if (includePart)
            {
                partrefs.push_back(partBegin);
                numAdded++;
            }
        }
    }
    return numAdded;
}

/// The skin part that goes with a clothing part (pants: leg skin, torso: arm skin) in a skin colour;
/// kInvalidPartID when there is none.
// 0x838848E0
void CACPartDB::GetAssociatedSkinPart(_CACPartID &skinpartid, const _CACPartID &partid, int colourIndex) const
{
    skinpartid = kInvalidPartID;
    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Loaded, "Request to GetAssociatedSkinPart from CAC database occured when the database was not in the Loaded state. Cur" "rent state is %d.", mDBStatus);
    if (mDBStatus == eDBStatus_Loaded)
    {
        if (partid != kInvalidPartID)
        {

            PARTSLOT slot = MAX_PARTSLOT;
            const CACPart *querypart = GetPart(partid);
            XCORE_ASSERT_MSG(querypart != NULL, "Finding associated skin for given part dies due to bad ID sent in for part. PartID is not kInvalidPartID, n" "or does it have an associated entry in the database.");

            if (querypart != NULL && querypart->HasSkinModel())
            {
                switch (querypart->GetSlot())
                {
                    case BOTTOM:
                        slot = LEG;
                        break;
                    case OUTER_TORSO:
                        slot = ARM;
                        break;
                }



                if (slot != MAX_PARTSLOT)
                {

                    _CACPartID baseSkinPartID = kInvalidPartID;
                    GetPartIDByModelName(baseSkinPartID, querypart->GetSkinModel(), slot);
                    GetAlternateSkinColourPartID(skinpartid, baseSkinPartID, colourIndex);
                }
            }
        }
    }
}

// 0x83884AA8
Schema::CharacterSchema *CACPartDB::GetMasterRecipe()
{
    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Loaded, "Request to GetMasterRecipe from CAC database occured when the database was not in the Loaded state. Current state is %d.", mDBStatus);
    XCORE_ASSERT_MSG(mSchema != NULL, "Request for master CAC recipe before CAC db fully loaded.");
    return mSchema;
}

// 0x83884B48
void CACPartDB::GetSchemaAssetID(assman::cAssetID &assetid) const
{
    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Loaded, "Request to GetSchemaAssetID from CAC database occured when the database was not in the Loaded state. Current state is %d.", mDBStatus);
    assetid = mSchemaAssetID;
}

// 0x83884BC0
_CACPartID CACPartDB::GetDefaultPartID(PARTSLOT slot, bool genderMale) const
{
    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Loaded, "Request to GetDefaultPartID from CAC database occured when the database was not in the Loaded state. Current state is %d.", mDBStatus);
    _CACPartID defpartid = kInvalidPartID;

    if (mDBStatus == eDBStatus_Loaded)
    {

        switch (slot)
        {
            case ARM:
            case LEG:
                break;
            default:
                for (const CACPart *partBegin = PartBegin(slot),
                    *partEnd = PartEnd(slot);
                    partBegin != partEnd && defpartid == kInvalidPartID; ++partBegin)
                {

                    if (partBegin->HasDefaultGroup())
                    {
                        GetInGamePart(defpartid, partBegin->GetPartDatabaseID());
                    }
                }
        }
    }
    return defpartid;
}

// 0x83884D60
unsigned int CACPartDB::GetStringHash(const char *keystring) const
{

    unsigned int hash = 0xFFFFFFFF;
    while (*keystring)
    {
        hash = (hash << 5) + hash;
        int lower = tolower(*keystring);
        hash += lower;
        keystring++;
    }
    return hash;
}
// 0x83884DE8
void CACPartDB::PrintOutPartDB()
{


    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Loaded, "Request to PrintOutPartDB from CAC database occured when the database was not in the Loaded state. Current state is %d.", mDBStatus);

    if (mDBStatus == eDBStatus_Loaded)
    {
        int i = 0;
        PARTSLOT slot = MAX_PARTSLOT;

        for (i = 0; i < MAX_PARTSLOT; ++i)
        {
            slot = (PARTSLOT)i;


            XCORE_PRINT("FE", "Size of the current CAC '%s' parts list = CACPart size %d * %d members of the list = %d (%d kB)\n", ConvertToComponentString(slot), sizeof(CACPart), mPartHeader->count[slot], mPartHeader->count[slot] * sizeof(CACPart), mPartHeader->count[slot] * sizeof(CACPart) / 1024);
        }

        XCORE_PRINT("FE", "Total number of parts in the database = %d, total size of all parts is %d kb.\n", mPartHeader->totalParts, mPartHeader->totalParts * sizeof(CACPart) / 1024);


        XCORE_PRINT("FE", "DB ROW; SLOT NAME; SLOT ID; MODEL ID; MODEL VARIANT ID; ");
        xcore::xfixed_string<char,32,9,0,0> key;
        for (i = 0; i < eCACPartAttribute_Count; ++i)
        {
            ConvertToAttributeKeyname(key, (eCACPartAttribute)i);
            key.make_upper();
            XCORE_PRINT("FE", "%s; ", key.c_str());
        }
        XCORE_PRINT("FE", "\n");
        int dbrow = 0;
        for (i = 0; i < MAX_PARTSLOT; ++i)
        {
            slot = (PARTSLOT)i;
            const CACPart *partBegin = PartBegin(slot);
            const CACPart *partEnd = PartEnd(slot);

            for (xcore::xfixed_string<char,128,9,0,0> val;
                partBegin != partEnd; ++partBegin)
            {
                dbrow++;
                XCORE_PRINT("FE", "%d;", dbrow);
                XCORE_PRINT("FE", "%s;%d;", ConvertToComponentString(slot), slot);
                XCORE_PRINT("FE", "%#I64x;", (unsigned __int64)partBegin->GetModelID());
                XCORE_PRINT("FE", "%#I64x;", (unsigned __int64)partBegin->GetMaterialVariantID());

                for (int attrib = 0; attrib < eCACPartAttribute_Count; ++attrib)
                {
                    val.clear();
                    GetStringAttrib(val, (eCACPartAttribute)attrib, partBegin);
                    XCORE_PRINT("FE", "%s;", val.c_str());
                }
                XCORE_PRINT("FE", "\n");
            }
        }
    }
    else
    {
        XCORE_PRINT("FE", "CAC parts database is not yet loaded - cannot print out part db yet.\n");
    }

}
// 0x838852E8
bool CACPartDB::GetKnownKeyName(eastl::basic_string<char,eastl::allocator> &keyname, unsigned int key)
{
    bool known = false;

    if (key == kInvalidAttribKey)
    {
        keyname = "INVALID KEY";
        known = true;
    }
    else
    {
        keyname = "new_key";
        for (int i = 0; i < eCACPartAttribute_Count; ++i)
        {
            if (mPartAttribHashes[i] == key)
            {
                keyname = mPartAttribKeys[i];
                known = true;
            }
        }
    }

    return known;
}
// 0x838853C0
void CACPartDB::GetPartIDByModelName(_CACPartID &partid, unsigned int modelnamehash, PARTSLOT slot) const
{
    partid = kInvalidPartID;

    for (const CACPart *partBegin = PartBegin(slot),
        *partEnd = PartEnd(slot);
        partBegin != partEnd; ++partBegin)
    {
        if (partBegin->GetModelName() == modelnamehash)
        {
            partid = partBegin->GetPartDatabaseID();
            break;
        }
    }
}
// 0x83885470
void CACPartDB::GetPartIDByMaterialVariantName(_CACPartID &partid, unsigned int matvarhash, PARTSLOT slot) const
{
    partid = kInvalidPartID;

    for (const CACPart *partBegin = PartBegin(slot),
        *partEnd = PartEnd(slot);
        partBegin != partEnd; ++partBegin)
    {
        if (partBegin->GetMaterialVariantName() == matvarhash)
        {
            partid = partBegin->GetPartDatabaseID();
            break;
        }
    }
}
// 0x83885520
void CACPartDB::ConvertToAttributeKeyname(xcore::xfixed_string<char,32,9,0,0> &name, eCACPartAttribute key) const
{
    name = mPartAttribKeys[key];
}
/// \return The attribute of an attribute key name (eCACPartAttribute_Count when unknown or empty).
// 0x83885578
eCACPartAttribute CACPartDB::ConvertToAttribute(const char *keyname) const
{
    if (keyname != NULL && *keyname != 0)
    {
        eastl::fixed_map<unsigned int,enum eCACPartAttribute,24,0,eastl::less<unsigned int>,eastl::allocator>::const_iterator foundmapping = mReverseHashKeyMap.find(GetStringHash(keyname));
        if (foundmapping != mReverseHashKeyMap.end())
        {
            return foundmapping->second;
        }
    }
    return eCACPartAttribute_Count;
}




/// Lists the brands (manufacturer HAL ids) of a slot's parts.
// 0x83885618
void CACPartDB::GetAvailableBrands(eastl::vector<unsigned int,eastl::allocator> &halids, PARTSLOT slot) const
{
    eastl::vector<_CACPartID,eastl::allocator> partids;
    GetParts(partids, slot, 0u);
    GetAvailableBrands(halids, partids);
}

/// Lists the distinct brands of some parts (parts without a brand are skipped).
// 0x83885688
void CACPartDB::GetAvailableBrands(eastl::vector<unsigned int,eastl::allocator> &halids, const eastl::vector<_CACPartID,eastl::allocator> &partids) const
{
    for (eastl::vector<_CACPartID,eastl::allocator>::const_iterator parts_iter = partids.begin(),
        parts_end = partids.end();
        parts_iter != parts_end; ++parts_iter)
    {
        unsigned int hal_id = GetManufacturerHALID(*parts_iter);


        if (hal_id != kPartDBNoManufacturer && eastl::find(halids.begin(), halids.end(), hal_id) == halids.end())
        {
            halids.push_back(hal_id);
        }
    }
}

/// Lists the distinct brands of some parts (parts without a brand are skipped).
// 0x83885768
void CACPartDB::GetAvailableBrands(eastl::vector<unsigned int,eastl::allocator> &halids, const xcore::xvector<CACPart const *,9,0> &partrefs) const
{
    for (xcore::xvector<CACPart const *,9,0>::const_iterator parts_iter = partrefs.begin(),
        parts_end = partrefs.end();
        parts_iter != parts_end; ++parts_iter)
    {
        unsigned int hal_id = (*parts_iter)->GetManufacturerHALID();


        if (hal_id != kPartDBNoManufacturer && eastl::find(halids.begin(), halids.end(), hal_id) == halids.end())
        {
            halids.push_back(hal_id);
        }
    }
}

// 0x83885848
void CACPartDB::GetHairModelForHat(_CACPartID &hairToUseID, const _CACPartID &hatID, const _CACPartID &currentHair) const
{
    hairToUseID = kInvalidPartID;

    if (currentHair != kInvalidPartID)
    {
        if (hatID != kInvalidPartID)
        {
            const CACPart *hatpart = GetPart(hatID);
            XCORE_ASSERT_MSG(hatpart != NULL, "FATAL: Part ID for hat is NOT the invalid ID, but the part does not exist in the database!! (Has someone " "initialized this part id to something other than BE::kInvalidPartID?)");

            if (DoesHatSupportHair(hatpart->GetHatType()))
            {
                GetHatHairModel(hairToUseID, currentHair);
            }

        }
        else
        {
            GetRegularHairModel(hairToUseID, currentHair);
        }
    }
}
// 0x83885948
void CACPartDB::GetRegularHairModel(_CACPartID &regHairID, const _CACPartID &hairID) const
{
    regHairID = kInvalidPartID;

    if (hairID != kInvalidPartID)
    {
        if (IsHatHair(hairID))
        {
            const CACPart *partBegin;
            const CACPart *partEnd;
            const CACPart *hairPart = GetPart(hairID, HAIR);

            XCORE_ASSERT_MSG(hairPart != NULL, "Given part ID is from the database, but has no associated model?!? Bad things just happened.");
            unsigned int hatHairModelNameHash = hairPart->GetModelName();
            int hatHairColour = hairPart->GetHairColourIndex();

            for (partBegin = PartBegin(HAIR),
                partEnd = PartEnd(HAIR);
                partBegin != partEnd; ++partBegin)
            {
                if (partBegin->HasInnerModel())
                {
                    if (hatHairModelNameHash == partBegin->GetInnerModel() && hatHairColour == partBegin->GetHairColourIndex())
                    {
                        regHairID = partBegin->GetPartDatabaseID();
                        return;
                    }
                }
            }
        }
        else
        {
            regHairID = hairID;
        }
    }
}

// 0x83885AC8
void CACPartDB::GetHatHairModel(_CACPartID &hatHairID, const _CACPartID &hairID) const
{
    hatHairID = kInvalidPartID;

    if (hairID != kInvalidPartID)
    {
        if (IsHatHair(hairID))
        {
            hatHairID = hairID;
        }
        else
        {
            const CACPart *hairPart = GetPart(hairID, HAIR);
            XCORE_ASSERT_MSG(hairPart != NULL, "WTF!?!? Hair item part ID is not = kInvalidPartID but the the part itself is not in the database. Did som" "eone init hairID to something other than kInvalidPartID? Bad move...");

            if (hairPart != NULL && hairPart->GetSlot() == HAIR)
            {
                GetHairIDByStyleAndColour(hatHairID, hairPart->GetHairStyle(), hairPart->GetHairColourIndex(), false);
            }
        }
    }
}
/// The hair part of a style and colour, regular (with an inner model) or hat hair (kInvalidPartID when
/// none).
// 0x83885BD8
void CACPartDB::GetHairIDByStyleAndColour(_CACPartID &newhairid, const eCACHeadHair style, const int haircolourindex, const bool regularHair) const
{
    newhairid = kInvalidPartID;

    for (const CACPart *partBegin = PartBegin(HAIR),
        *partEnd = PartEnd(HAIR);
        partBegin != partEnd; ++partBegin)
    {
        // Regular hair has an inner model (the hat-hair model it is worn over); hat hair has none.





        if (partBegin->GetHairStyle() == style && partBegin->HasInnerModel() == regularHair && partBegin->GetHairColourIndex() == haircolourindex)
        {
            newhairid = partBegin->GetPartDatabaseID();
            break;
        }
    }
}
/// \return False for beanies and crochet hats (no hair shows under them), true for other hats.
// 0x83885CB8
bool CACPartDB::DoesHatSupportHair(Schema::eHatType hattype) const
{
    switch (hattype)
    {
        case Schema::eHatType_Beenie:
        case Schema::eHatType_Crochet:
        {
            return false;
        }
    }

    return true;
}

// 0x83885CF8
bool CACPartDB::IsHatHair(const CACPart *pref) const
{
    return pref != NULL && pref->GetSlot() == HAIR && !pref->HasInnerModel();
}
// 0x83885D68
bool CACPartDB::IsHatHair(const _CACPartID &hairID) const
{
    const CACPart *hairPart = GetPart(hairID, HAIR);
    XCORE_ASSERT_MSG(hairPart != NULL, "Terrible things are happening. A given HAIR part ID does not = kInvalidPartID, yet it does not have a part in" " the part database!! Did someone init the hairID to something other than kInvalidPartID? Or is this not a HAI" "R part that was given to 'IsHatHair'!?");
    return IsHatHair(hairPart);
}


/// The in-game form of a skateboard deck (a display-only deck maps to the deck of its in-game material
/// variant); the deck itself when it is in-game or has no in-game form.
// 0x83885DE8
void CACPartDB::GetInGameSkateboard(_CACPartID &inGameSkateID, const _CACPartID &skateID) const
{
    inGameSkateID = kInvalidPartID;

    const CACPart *querypart = GetPart(skateID, SKATE_DECK);
    if (querypart != NULL)
    {
        inGameSkateID = skateID;

        if (!querypart->IsInGamePart())
        {
            GetPartIDByMaterialVariantName(inGameSkateID, querypart->GetInGameMaterialVariantName(), SKATE_DECK);
            if (inGameSkateID == kInvalidPartID)
            {

                inGameSkateID = skateID;
            }
        }
    }
}



/// \return The display-only deck whose in-game form is this deck (the deck itself when there is none).
// 0x83885EA8
const CACPart *CACPartDB::GetDisplayOnlySkateboard(const CACPart *deck) const
{
    const CACPart *equiv = deck;
    if (deck != NULL && deck->GetSlot() == SKATE_DECK && !deck->IsDisplayPart())
    {
        const CACPart *partBegin;
        const CACPart *partEnd;
        unsigned int givenMatVar = deck->GetMaterialVariantName();
        for (partBegin = PartBegin(SKATE_DECK),
            partEnd = PartEnd(SKATE_DECK);
            partBegin != partEnd; ++partBegin)
        {
            if (partBegin->IsDisplayPart() && partBegin->GetInGameMaterialVariantName() == givenMatVar)
            {
                return partBegin;
            }
        }
    }
    return equiv;
}
// 0x83885F88
void CACPartDB::GetDisplayOnlySkateboard(_CACPartID &dispSkateID, const _CACPartID &skateID) const
{
    dispSkateID = skateID;

    const CACPart *givenpart = GetDisplayOnlySkateboard(GetPart(skateID, SKATE_DECK));
    if (givenpart != NULL)
    {
        dispSkateID = givenpart->GetPartDatabaseID();
    }
}
// 0x83886000
bool CACPartDB::IsPartForDisplay(const CACPart *pref) const
{
    bool isDisplay = pref != NULL;

    if (pref != NULL)
    {

        switch (pref->GetSlot())
        {


            case OUTER_TORSO:
                // Torsos without a skin model are not shown.
                isDisplay = pref->HasSkinModel();
                break;

            case HAIR:
                isDisplay = pref->GetHairColourIndex() == 0 && !IsHatHair(pref);
                break;

            case SKATE_DECK:
                isDisplay = pref->IsDisplayPart();
        }
    }

    return isDisplay;
}


// 0x838860E8
bool CACPartDB::IsPartForDisplay(const _CACPartID &partid, PARTSLOT slot) const
{
    const CACPart *querypart = GetPart(partid, slot);
    return IsPartForDisplay(querypart);
}
// 0x83886130
void CACPartDB::FilterPartsForDisplay(xcore::xvector<CACPart const *,9,0> &prefs, eCACSkateShopTypes skateshop) const
{
    xcore::xvector<CACPart const *,9,0>::iterator iter = prefs.begin();
    xcore::xvector<CACPart const *,9,0>::iterator listend = prefs.end();
    while (iter != listend)
    {
        if (!IsPartForDisplay(*iter))
        {
            iter = prefs.erase(iter);
            listend = prefs.end();
        }
        else if (!IsPartInSkateshopsInventory(*iter, skateshop))
        {
            iter = prefs.erase(iter);
            listend = prefs.end();
        }
        else
        {
            ++iter;
        }
    }
}
/// Removes the ids of parts the front end does not show or the skate shop does not sell.
// 0x83886210
void CACPartDB::FilterPartsForDisplay(eastl::vector<_CACPartID,eastl::allocator> &partids, PARTSLOT slot, eCACSkateShopTypes skateshop) const
{
    eastl::vector<_CACPartID,eastl::allocator>::iterator iter = partids.begin();
    eastl::vector<_CACPartID,eastl::allocator>::iterator listend = partids.end();
    while (iter != listend)
    {
        if (!IsPartForDisplay(*iter, slot))
        {
            iter = partids.erase(iter);
            listend = partids.end();
        }
        else if (!IsPartInSkateshopsInventory(GetPart(*iter, slot), skateshop))
        {
            iter = partids.erase(iter);
            listend = partids.end();
        }
        else
        {
            ++iter;
        }
    }
}





/// The in-game form of a part (only skateboard decks have one; other parts are their own).
// 0x83886308
void CACPartDB::GetInGamePart(_CACPartID &inGamePartID, const _CACPartID &partid) const
{
    inGamePartID = partid;

    const CACPart *querypart = GetPart(partid);
    if (querypart != NULL)
    {
        switch (querypart->GetSlot())
        {

            case SKATE_DECK:
                GetInGameSkateboard(inGamePartID, partid);
                break;
        }
    }


}
// 0x83886388
void CACPartDB::GetAlternateHairColourPartID(_CACPartID &altHairID, const _CACPartID &hairID, const int colourIndex) const
{
    altHairID = hairID;
    const CACPart *hairpart = GetPart(hairID);
    if (hairpart != NULL)
    {
        GetHairIDByStyleAndColour(altHairID, hairpart->GetHairStyle(), colourIndex, hairpart->HasInnerModel());
    }
}

/// The rostral (face) part with the same skin tone and hair colour and another beard (the given one when
/// there is none).
// 0x83886420
void CACPartDB::GetAlternateRostralByBeard(_CACPartID &altRostralID, const _CACPartID &rostralID, const eCACBeard beardStyle, const int beardColour) const
{
    altRostralID = rostralID;
    const CACPart *rostral = GetPart(rostralID, ROSTRAL);
    if (rostral != NULL)
    {
        GetRostralID(altRostralID, rostral->GetSkinToneIndex(), rostral->GetHairColourIndex(), beardStyle, beardColour);
        if (altRostralID == kInvalidPartID)
        {
            altRostralID = rostralID;
        }
    }
}

// 0x838864D8
void CACPartDB::GetAlternateRostralByHairColour(_CACPartID &altRostralID, const _CACPartID &rostralID, const int hairColour) const
{
    altRostralID = rostralID;
    const CACPart *rostral = GetPart(rostralID, ROSTRAL);
    if (rostral != NULL)
    {
        GetRostralID(altRostralID, rostral->GetSkinToneIndex(), hairColour, rostral->GetBeardStyle(), rostral->GetBeardColourIndex());
        if (altRostralID == kInvalidPartID)
        {
            altRostralID = rostralID;
        }
    }
}

// 0x83886590
void CACPartDB::GetHairModelByStyleAndColour(_CACPartID &hairID, const eCACHeadHair hairstyle, const int haircolour) const
{
    hairID = kInvalidPartID;

    _CACPartID fill_inID = kInvalidPartID;

    for (const CACPart *partBegin = PartBegin(HAIR),
        *partEnd = PartEnd(HAIR);
        partBegin != partEnd && hairID == kInvalidPartID; ++partBegin)
    {
        if (partBegin->GetHairStyle() == hairstyle)
        {
            fill_inID = partBegin->GetPartDatabaseID();
            if (partBegin->GetHairColourIndex() == haircolour)
            {
                hairID = partBegin->GetPartDatabaseID();
                return;
            }
        }
    }

    XCORE_SPAM("**** CAC ERROR ***** NO HAIR MODEL with style %d and colour %d present in CAC database!!!!! *******", hairstyle, haircolour);
    hairID = fill_inID;
}
/// The rostral (face) part with a skin tone, hair colour, beard style and beard colour (the beard colour
/// does not matter without a beard); kInvalidPartID when there is none.
// 0x838866F8
void CACPartDB::GetRostralID(_CACPartID &rostralID, const int skintone, const int haircolour, const int beardstyle, const int beardcolour) const
{
    rostralID = kInvalidPartID;

    for (const CACPart *partBegin = PartBegin(ROSTRAL),
        *partEnd = PartEnd(ROSTRAL);
        partBegin != partEnd; ++partBegin)
    {








        if (partBegin->GetSkinToneIndex() == skintone && partBegin->GetHairColourIndex() == haircolour && partBegin->GetBeardStyle() == beardstyle && (beardstyle == eCACBeard_None || partBegin->GetBeardColourIndex() == beardcolour))
            rostralID = partBegin->GetPartDatabaseID(); // no break: the last match wins
    }
}



// 0x838867F8
void CACPartDB::ClearStats()
{
    mNumPartsForSale = 0;
}
/// Counts the parts for sale (a cost and shown by the front end).
// 0x83886810
void CACPartDB::DoStatsTracking()
{
    const CACPart *pref = PartBegin(ARM);
    const CACPart *partsEnd = PartEnd(WRISTBAND);
    for (mNumPartsForSale = 0;
        pref != partsEnd; ++pref)
    {
        if (pref->GetCost() > 0 && IsPartForDisplay(pref->GetPartDatabaseID(), pref->GetSlot()))
        {
            mNumPartsForSale++;
        }
    }
}
/// Loads the parts file (data\content/recipe/<category>/<CAC file>.parts): the header, then the parts at
/// the next 16-byte boundary.
// 0x838868E0
void CACPartDB::LoadParts()
{
    LoadTimer timer("Loading Parts");


    XCORE_ASSERT(mPartData == NULL);
    xcore::Allocator &allocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_CAC);

    GameBackEnd *gameBackEnd = static_cast<GameBackEnd *>(BackEndManager::GetInterface(BE_MODULE_GAME));

    char tempFilename[256];
    rw::core::stdc::Snprintf(tempFilename, 256, "data\\content/recipe/%s/%s.parts", Schema::CharacterSchema::GetCategoryString(Schema::CharacterSchema::Category_CreateACharacter), gameBackEnd->GetCACFile());
    xcore::ConvertSlashes(tempFilename, tempFilename);

    unsigned int fileSize = (unsigned int)rw::core::filesys::GetSize(tempFilename);
    XCORE_ASSERT(fileSize != 0);


    mPartData = allocator.Alloc(fileSize, "PartsDB", 0, 16, 0);
    mPartData = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().SyncLoadAt(tempFilename, mPartData, &fileSize);
    XCORE_ASSERT(mPartData != 0);

    mPartHeader = (PartsFileHeader *)mPartData;
    unsigned int parts = (unsigned int)mPartHeader + sizeof(PartsFileHeader);


    parts = (parts + 16 - 1) & ~(16 - 1);
    mParts = (CACPart *)parts;
}
/// Loads the string table (data\content/recipe/<category>/<CAC file>.strings): the string count, the
/// StringInfo records sorted by hash, then the strings, whose offsets are made pointers.
// 0x83886AB8
void CACPartDB::LoadStrings()
{
    LoadTimer timer("Loading Strings");

    XCORE_ASSERT(mStringData == NULL);
    xcore::Allocator &allocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_CAC);

    GameBackEnd *gameBackEnd = static_cast<GameBackEnd *>(BackEndManager::GetInterface(BE_MODULE_GAME));

    char tempFilename[256];
    rw::core::stdc::Snprintf(tempFilename, 256, "data\\content/recipe/%s/%s.strings", Schema::CharacterSchema::GetCategoryString(Schema::CharacterSchema::Category_CreateACharacter), gameBackEnd->GetCACFile());
    xcore::ConvertSlashes(tempFilename, tempFilename);


    unsigned int fileSize = (unsigned int)rw::core::filesys::GetSize(tempFilename);
    XCORE_ASSERT(fileSize != 0);


    mStringData = allocator.Alloc(fileSize, "StringDB", 0, 16, 0);
    mStringData = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().SyncLoadAt(tempFilename, mStringData, &fileSize);
    XCORE_ASSERT(mStringData != 0);

    void *ptr = mStringData;
    mStringCount = *PtrUtil::GetPtr<unsigned int>(ptr, 2);

    mStrings = (StringInfo *)ptr;
    char *dataPtr = (char *)(mStrings + mStringCount);

    // The file stores each string as an offset from the end of the StringInfo table.
    for (unsigned int i = 0; i < mStringCount; ++i)
    {
        StringInfo *info = &mStrings[i];
        info->str = info->str + (unsigned int)dataPtr;
    }
}






/// \return The string of a hash (binary search of the hash-sorted table), or NULL.
// 0x83886CF8
const char *CACPartDB::GetString(unsigned int hashId) const
{
    if (mStrings != NULL)
    {
        struct S // 0x83886DA8: S::Compare (the lower_bound order: by hash)
        {
            static bool Compare(const StringInfo &info, unsigned int hash)
            {
                return info.hash < hash;
            }
        };

        StringInfo *info = eastl::lower_bound(mStrings, mStrings + mStringCount, hashId, S::Compare);
        if (info != mStrings + mStringCount && info->hash == hashId)
        {
            return info->str;
        }
    }
    return NULL;
}
// 0x83886DD0
unsigned int CACPartDB::GetNumberOfPurchaseableItems() const
{
    XCORE_ASSERT_MSG(mDBStatus == eDBStatus_Loaded, "Request for database statistic 'purchaseable items' occured when the database was not in the Loaded state. Cu" "rrent state is %d.", mDBStatus);
    return mNumPartsForSale;
}
// 0x83886E40
bool CACPartDB::DoesPantPartSupportBelt(const _CACPartID &pantsID) const
{
    const CACPart *pantsPart = GetPart(pantsID, BOTTOM);
    if (pantsPart != NULL)
    {
        switch (pantsPart->GetPantStyle())
        {
            case eCACPantStyle_RegularCut:
            case eCACPantStyle_ShortsRegularCut:
                return true;
        }
    }



    return false;
}
// 0x83886EB8
void CACPartDB::GetStringAttrib(xcore::xfixed_string<char,128,9,0,0> &val, eCACPartAttribute key, const CACPart *partp) const
{
    val.clear();
    const char *strvalp = NULL;

    switch (key)
    {
        case eCACPartAttribute_LockGroup:
            strvalp = GetLockGroup(partp);
            break;
        case eCACPartAttribute_StyleGroup:
            strvalp = GetStyleGroup(partp);
            break;
        case eCACPartAttribute_DefaultGroup:
            strvalp = GetDefaultGroup(partp);
            break;
        case eCACPartAttribute_SourceModel:
            strvalp = GetModelName(partp);
            break;
        case eCACPartAttribute_VariantModel:
            strvalp = GetMaterialVariantName(partp);
            break;
        case eCACPartAttribute_AssetCost:
            val.sprintf("%d", partp->GetCost());
            break;
        case eCACPartAttribute_InnerModel:
            strvalp = GetInnerModel(partp);
            break;
        case eCACPartAttribute_IsInnerModel:
            if (partp->GetIsInner())
            {
                val = "true";
            }
            else
            {
                val = "false";
            }
            break;
        case eCACPartAttribute_Manufacturer:
            val = EA::Localizer::LocalizerManager::GetPackedString(partp->GetManufacturerHALID(), true);
            break;
        case eCACPartAttribute_IsFemale:
            switch (partp->GetGender())
            {
                case eCACPartGender_Unisex:
                    val = "Unisex";
                    break;
                case eCACPartGender_Male:
                    val = "Male";
                    break;
                case eCACPartGender_Female:
                    val = "Female";
            }
            break;
        case eCACPartAttribute_SkinModel1:
            strvalp = GetSkinModel(partp);
            break;
        case eCACPartAttribute_ColourIndex:
            val.sprintf("%d", partp->GetColourIndex());
            break;
        case eCACPartAttribute_Sponsored:
            if (partp->IsSponsored())
            {
                val = "true";
            }
            else
            {
                val = "false";
            }
            break;
        case eCACPartAttribute_HatType:
            switch (partp->GetHatType())
            {
                case Schema::eHatType_None: val = "none"; break;
                case Schema::eHatType_Helmet: val = "helmet"; break;
                case Schema::eHatType_Beenie: val = "beenie"; break;
                case Schema::eHatType_Crochet: val = "crochet"; break;
                case Schema::eHatType_FrontBrimOnly: val = "front brim"; break;
                case Schema::eHatType_FullBrim: val = "full brim"; break;
                default:
                    val = "undefined";
            }
            break;
        case eCACPartAttribute_UseInGame:
            strvalp = GetInGameMaterialVariantName(partp);
            break;
        case eCACPartAttribute_SkinTone:
            val.sprintf("%d", partp->GetSkinToneIndex());
            break;
        case eCACPartAttribute_HairColour:
            val.sprintf("%d", partp->GetHairColourIndex());
            break;
        case eCACPartAttribute_HairStyle:
        {
            eCACHeadHair hairStyle = partp->GetHairStyle();
            switch (hairStyle)
            {
                case eCACHeadHair_Bald:
                    val.sprintf("Bald (%d)", hairStyle);
                    break;
                case eCACHeadHair_ShortSpikey:
                    val.sprintf("ShortSpikey (%d)", hairStyle);
                    break;
                case eCACHeadHair_ShortCurly:
                    val.sprintf("ShortCurly (%d)", hairStyle);
                    break;
                case eCACHeadHair_FauxHawk:
                    val.sprintf("FauxHawk (%d)", hairStyle);
                    break;
                case eCACHeadHair_ShaggyMessy:
                    val.sprintf("ShaggyMessy (%d)", hairStyle);
                    break;
                case eCACHeadHair_CleanShort:
                    val.sprintf("CleanShort (%d)", hairStyle);
                    break;
                case eCACHeadHair_LongCurly:
                    val.sprintf("LongCurly (%d)", hairStyle);
                    break;
                case eCACHeadHair_ShortStraight:
                    val.sprintf("ShortStraight (%d)", hairStyle);
                    break;
                case eCACHeadHair_BuzzCut:
                    val.sprintf("BuzzCut (%d)", hairStyle);
                    break;
                case eCACHeadHair_CornRows:
                    val.sprintf("CornRows (%d)", hairStyle);
                    break;
                case eCACHeadHair_Afro:
                    val.sprintf("Afro (%d)", hairStyle);
                    break;
            }
            break;
        }
        case eCACPartAttribute_BeardStyle:
        {
            eCACBeard beardStyle = partp->GetBeardStyle();
            switch (beardStyle)
            {
                case eCACBeard_Stubble:
                    val.sprintf("Stubble (%d)", beardStyle);
                    break;
                case eCACBeard_SoulPatch:
                    val.sprintf("SoulPatch (%d)", beardStyle);
                    break;
                case eCACBeard_Magnum:
                    val.sprintf("Magnum (%d)", beardStyle);
                    break;
                case eCACBeard_Handlebar:
                    val.sprintf("Handlebar (%d)", beardStyle);
                    break;
                case eCACBeard_Goatee:
                    val.sprintf("Goatee (%d)", beardStyle);
                    break;
                case eCACBeard_Full:
                    val.sprintf("Full (%d)", beardStyle);
                    break;
                case eCACBeard_BillyGoat:
                    val.sprintf("BillyGoat (%d)", beardStyle);
                    break;
                case eCACBeard_None:
                    val.sprintf("None (%d)", beardStyle);
                    break;
            }
            break;
        }
        case eCACPartAttribute_BeardColour:
            val.sprintf("%d", partp->GetBeardColourIndex());
            break;
        case eCACPartAttribute_SponsorID:
            strvalp = GetSponsorID(partp);
            break;
        case eCACPartAttribute_PantStyle:
        {
            eCACPantStyle pantStyle = partp->GetPantStyle();
            switch (pantStyle)
            {
                case eCACPantStyle_None:
                    val.sprintf("None (%d)", pantStyle);
                    break;
                case eCACPantStyle_LowCut:
                    val.sprintf("LowCut (%d)", pantStyle);
                    break;
                case eCACPantStyle_RegularCut:
                    val.sprintf("RegularCut (%d)", pantStyle);
                    break;
            }
            break;
        }
        case eCACPartAttribute_SkateShop:
        {
            // The skate shop codes are the (up to four) characters of a FourCC.
            val.clear();
            Net::FourCC skateshops(partp->GetSkateshops());
            const char *codes = skateshops.c_str();
            for (const char *code = codes; code < codes + 4; ++code)
            {
                if (*code != 0)
                {
                    val.push_back(*code);
                }
            }
            break;
        }
        case eCACPartAttribute_WristSupport:
            if (partp->GetSlot() == ARM)
            {
                if (partp->SupportsWristItems())
                {
                    val = "true";
                }
                else
                {
                    val = "false";
                }
            }
            break;
        default:
            val.clear();
    }

    if (strvalp != NULL)
    {
        val = strvalp;
    }
}






/// \return True when a part is sponsored by the named sponsor.
// 0x83887828
bool CACPartDB::IsPartSponsoredBy(const char *currentSponsor, const CACPart *partref) const
{
    if (partref != NULL && partref->HasSponsorID())
    {
        return GetStringHash(currentSponsor) == partref->GetSponsorID();
    }
    return false;
}
// 0x838878A8
bool CACPartDB::IsPartInSkateshopsInventory(const CACPart *partref, eCACSkateShopTypes skateshop) const
{
    bool found = false;
    if (partref != NULL)
    {
        unsigned int skateshops = partref->GetSkateshops();
        found = skateshops == 0 || skateshop == eCACSkateShopTypes_All || skateshop == eCACSkateShopTypes_Backpack;
        if (!found && skateshops != 0)
        {
            const char *shop = (const char *)&skateshops;
            for (int i = 0; i < 4 && !found; ++i)
            {
                found = shop[i] == (char)skateshop;
            }
        }
    }

    return found;
}
// 0x838879C0
void CACPartDB::ConvertToPartRefList(xcore::xvector<CACPart const *,9,0> &partrefs, eastl::vector<_CACPartID,eastl::allocator> &partids) const
{
    eastl::vector<_CACPartID,eastl::allocator>::iterator iter = partids.begin();
    const CACPart *pref;
    eastl::vector<_CACPartID,eastl::allocator>::iterator endlist = partids.end();
    for (pref = NULL;
        iter != endlist; ++iter)
    {
        pref = GetPart(*iter);
        if (pref != NULL)

            partrefs.push_back(pref);
    }
}

#line 1586
// 0x83887A58
const CACPart *CACPartDB::GetDisplayOnlyPart(const CACPart *pref) const
{
    const CACPart *equiv = NULL;
    if (pref != NULL)
    {
        switch (pref->GetSlot())
        {

            case SKATE_DECK:
                equiv = GetDisplayOnlySkateboard(pref);
                break;
            default:
                equiv = pref;
        }
    }

    return equiv;
}

/// Patches the loaded data (see CorrectIncorrectlyTaggedData).
// 0x83887AD0
void CACPartDB::FixData()
{
    CorrectIncorrectlyTaggedData();
}


// 0x83887AF8
void CACPartDB::CorrectIncorrectlyTaggedData()
{
    char pant_tag[4] = "SPI";
    CACPart *partBegin;
    Net::FourCC pant_4cc(pant_tag);
    CACPart *partEnd;
    unsigned int silverManHAL;
    for (partBegin = ModPartBegin(BOTTOM),
        partEnd = ModPartEnd(BOTTOM);
        partBegin != partEnd; ++partBegin)
    {
        partBegin->SetSkateshops(pant_4cc.value());
    }





    for (partBegin = ModPartBegin(SKATE_TRUCK),
        partEnd = ModPartEnd(SKATE_TRUCK),
        silverManHAL = 0x07F3374B;
        partBegin != partEnd; ++partBegin)
    {
        if (partBegin->GetManufacturerHALID() == silverManHAL)
        {
            partBegin->SetLockGroup(0);
        }
    }

    {
        struct S // 0x83887CA0: S::Compare (the lower_bound order: by hash)
        {







            static bool Compare(const StringInfo &info, unsigned int hash)
            {
                return info.hash < hash;
            }
        };
        unsigned int wrongStringHash = GetStringHash("band_he_a1_bestrick02");
        StringInfo *info = eastl::lower_bound(mStrings, mStrings + mStringCount, wrongStringHash, S::Compare);
        if (info != mStrings + mStringCount && info->hash == wrongStringHash)
        {
            info->str = mCorrectedLockgroup;
        }
    }
}

} // namespace BE
} // namespace Sk8
