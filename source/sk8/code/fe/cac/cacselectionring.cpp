// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::CACSelectionRing: the Create-a-Character ring of part models (load, show, rotate, hide, unload).

#include "cacselectionring.h"

#include "assets/gameassetmanager.h"
#include "be/cac/cacpartdb.h"
#include "EASTL/sort.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgrecipeloaded.h"
#include "generated/eventsys/messages/cmsgrendercharacter.h"
#include "generated/eventsys/messages/cmsgshowassetname.h"
#include "juice/juiceskatefemanager.h"
#include "presentation/presentation.h"
#include "recipes/schemamanager.h"
#include "rw/math/fpu/constants.h"

// The #line directives put each assert, print and Lock call on the line the binary passes as __LINE__.

namespace Sk8 {

typedef SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> > TheFrontEndManager;
typedef SingletonHolder<BE::CACPartDB, DynamicMemorySingletonTypeTraits<BE::CACPartDB> > TheCACPartDB;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
typedef SingletonHolder<SchemaManager, DynamicMemorySingletonTypeTraits<SchemaManager> > TheSchemaManager;
typedef SingletonHolder<Juice::SkateFEManager::JuiceSkateFEManager, DynamicMemorySingletonTypeTraits<Juice::SkateFEManager::JuiceSkateFEManager> > TheJuiceSkateFEManager;

/// Largest number in a ring recipe name ("cac_ring_<slot>[_<manufacturer>_]<n>"); the count starts again at 0.
#define CAC_RING_MAX_LOADING_NUMBER 999999

/// ReceiveRecipeLoadedMessage: the search ran past both ends of the ring without finding the recipe.
enum { kRingItemNotFound = 0x7FFFFFFF };

static cVarBoolRef kbEnableCACAssetInfo("FE_CAC", "kbEnableCACAssetInfo", "Display CAC asset info", false, NULL);
static cVarIntRef kInitialListIndex("FE_CAC", "kInitialListIndex", "Initial CAC ring index override", -1, -1, 200, NULL);

/**
  \brief Sets up an empty ring of a part slot; the recipe names of its items start with "cac_ring_<slot>".
  \param slot       The part slot the ring shows.
  \param tunables   Number of items to show and to load, positions, spacing, rotation and scale.
  \param cacRecipe  The CaC master recipe the item recipes are made from.
*/
// 0x838126F0
CACSelectionRing::CACSelectionRing(BE::PARTSLOT slot, CacSelectionRingTunables &tunables, Schema::CharacterSchema *cacRecipe)
    : mRecipeLoadedListener(),
      mSelectedIndex(-1),
      mNumToShow(tunables.itemsToShow),
      mNumToLoad(tunables.itemsToLoad),
      mDisplayData(tunables),
      mPositions(),
      mSlot(slot),
      mItems(),
      mCACMaster(cacRecipe),
      mRingStatus(eCACSelectionRingStatus_Ready),
      mLoadingName("cac_ring_"),
      mLoadingNumber(0),
      mManufacturer(0)
{
    mLoadingName.append(TheCACPartDB::Get().ConvertToComponentString(slot));
}

/**
  \brief Fills the ring with the parts of its slot (the owned ones of a manufacturer in the backpack, else the
         skate shop's), selects the given part (or kInitialListIndex) and requests the first recipe loads.
  \param selected        The part to select first (kInvalidPartID: the first unlocked one).
  \param playerNum       The player whose owned parts the backpack shows.
  \param manufacturerID  The brand whose parts the ring shows (0: every brand).
  \param skateshop       The skate shop (eCACSkateShopTypes_Backpack: the owned parts).
*/
// 0x83812808
void CACSelectionRing::Load(BE::_CACPartID selected, BE::PLAYERS playerNum, unsigned int manufacturerID, BE::eCACSkateShopTypes skateshop)
{
    mManufacturer = manufacturerID;
    if (mManufacturer > 0)
    {
        mLoadingName.append_sprintf("_%u_", mManufacturer);
    }

#line 50
    XCORE_ASSERT_MSG(IsReady(), "Request to load ring before ready state. Current state of ring is %d.\n", mRingStatus);

    mRecipeLoadedListener = TheFrontEndManager::Instance().GetBroadcaster().AddHandler(this, &CACSelectionRing::ReceiveRecipeLoadedMessage, 0);

    BE::CACBackEnd *cacbe = (BE::CACBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CAC);
    eastl::vector<BE::_CACPartID,eastl::allocator> partslist;

    int num = 0;
    const BE::CACPartDB *partsdb = &TheCACPartDB::Get();
    switch (skateshop)
    {
        case BE::eCACSkateShopTypes_Backpack:
            BE::CACBackEnd::GetOwnedPartList(partslist, mSlot, true, playerNum);
            RemovePartsNotMadeBy(partslist, mSlot, mManufacturer);
            break;

        default:
            partsdb->GetParts(partslist, mSlot, manufacturerID);
            partsdb->FilterPartsForDisplay(partslist, mSlot, skateshop);
            break;
    }

    num = partslist.size();

    SortList(partslist, mSlot);

    if (num <= 0)
    {
#line 76
        XCORE_PRINT("FE", "A selection ring for slot '%s' (%d) has been requested that contains no items.\n", partsdb->ConvertToComponentString(mSlot), mSlot);
    }
    else
    {
        if (num < mNumToLoad)
        {
            mNumToLoad = num;
        }

        if (num < mNumToShow)
        {
            mNumToShow = num;
        }

        CalculatePositions();

        mItems.resize(num);
        eastl::vector<BE::_CACPartID,eastl::allocator>::iterator iter = partslist.begin();
        eastl::vector<BE::_CACPartID,eastl::allocator>::iterator endparts = partslist.end();
        xcore::xfixed_vector<CACSelRingItem,300,9,0,1>::iterator itemsIter = mItems.begin();
        for (; iter != endparts; ++iter, ++itemsIter)
        {
            itemsIter->SetPartID(*iter);
        }

        if (kInitialListIndex < 0)
        {
            mSelectedIndex = GetStartingIndex(selected, partslist);
        }
        else
        {
            // Debug override; an index past the end selects the last item (an index equal to num is kept).
            mSelectedIndex = kInitialListIndex;
            if (mSelectedIndex > num)
            {
                mSelectedIndex = num - 1;
            }
        }

        InitialLoadRequests();
    }

    mRingStatus = eCACSelectionRingStatus_Showing;
}

/**
  \brief Requests the recipe loads of the selected item and of mNumToLoad - 1 items around it, alternating
         one before and one after.
*/
// 0x83812B68
void CACSelectionRing::InitialLoadRequests()
{
#line 125
    XCORE_ASSERT_MSG(mNumToLoad >= mNumToShow, "Requested to load %d items and show %d... ??\n", mNumToLoad, mNumToShow);
    RingItemRecipeLoad(mSelectedIndex, mItems.at(mSelectedIndex));
    int numLoaded = 1;
    int offsetFromSelected = 1;
    int curIndex = 0;
    while (numLoaded < mNumToLoad)
    {
        curIndex = (mSelectedIndex - offsetFromSelected + mItems.size()) % mItems.size();
        RingItemRecipeLoad(curIndex, mItems.at(curIndex));
        ++numLoaded;
        if (numLoaded < mNumToLoad)
        {
            curIndex = (mSelectedIndex + offsetFromSelected + mItems.size()) % mItems.size();
            RingItemRecipeLoad(curIndex, mItems.at(curIndex));
            ++numLoaded;
        }

        ++offsetFromSelected;
    }
}

/**
  \brief One screen position per shown item: the selected position, moved along y by spacing for each step
         away from the middle one.
*/
// 0x83812D30
void CACSelectionRing::CalculatePositions()
{
    mPositions.clear();
    rw::math::vpu::Vector3 v(mDisplayData.selected_pos.GetX(), mDisplayData.selected_pos.GetY(), mDisplayData.selected_pos.GetZ());
    mPositions.resize(mNumToShow, v);

    int selectedItemPos = mNumToShow / 2;

    for (int i = 1; i < mNumToShow; ++i)
    {
        if (selectedItemPos + i < (int)mPositions.size())
        {
            mPositions[selectedItemPos + i].SetY(mPositions[selectedItemPos + i].GetY() + mDisplayData.spacing * (float)i);
        }

        if (selectedItemPos - i >= 0)
        {
            mPositions[selectedItemPos - i].SetY(mPositions[selectedItemPos - i].GetY() - mDisplayData.spacing * (float)i);
        }
    }
}

/**
  \brief The index of a part in the list, or else of the first part without a lock group, or else 0.
  \param selected   The part to find.
  \param partslist  The ring's parts.
  \return           The index to select first.
*/
// 0x83812F90
int CACSelectionRing::GetStartingIndex(BE::_CACPartID selected, eastl::vector<BE::_CACPartID,eastl::allocator> &partslist)
{
    eastl::vector<BE::_CACPartID,eastl::allocator>::iterator iter = partslist.begin(), endparts = partslist.end();
    int selectedindex = -1;
    int indexpos = 0;

    if (selected != BE::kInvalidPartID)
    {
        for (; iter != endparts; ++iter, ++indexpos)
        {
            if (*iter == selected)
            {
                selectedindex = indexpos;
            }
        }
    }

    // Not in the list: the first unlocked part.
    if (selectedindex < 0)
    {
        const BE::CACPartDB *db = &TheCACPartDB::Get();
        iter = partslist.begin(), endparts = partslist.end();
        const BE::CACPart *pref = NULL;
        for (indexpos = 0; iter != endparts && selectedindex == -1; ++iter, ++indexpos)
        {
            pref = db->GetPart(*iter, mSlot);
            if (!pref->HasLockGroup())
            {
                selectedindex = indexpos;
            }
        }

        if (selectedindex < 0)
        {
            selectedindex = 0;
        }
    }

    return selectedindex;
}

// 0x83813118
CACSelectionRing::~CACSelectionRing()
{
#line 216
    XCORE_ASSERT_MSG(mItems.empty(), "Cannot unload selection ring until AFTER all of its items are unloaded");
    mCACMaster = NULL;
}

/**
  \brief Runs the tasks of the ring's current status (showing, moving, hiding, unloading).
  \param dT  Elapsed time (unused).
*/
// 0x838131B8
void CACSelectionRing::Update(unsigned int dT)
{
    switch (mRingStatus)
    {
            // Unreachable: the binary has this break ahead of the first case label (ready and loading rings
            // have nothing to do, so there is no default).
            break;

        case eCACSelectionRingStatus_Showing:
            DoShowTasks();
            break;

        case eCACSelectionRingStatus_Moving:
            DoMoveTasks();
            break;

        case eCACSelectionRingStatus_Hiding:
            DoHideTasks();
            break;

        case eCACSelectionRingStatus_Unloading:
            DoUnloadingTasks();
            break;
    }
}

/**
  \brief Draws the mNumToShow items around the selected one at their screen positions (when their position
         changed or they were hidden) and hides the visible items outside them.
*/
// 0x83813260
void CACSelectionRing::DoShowTasks()
{
    if (mItems.size() != 0)
    {
#line 251
        XCORE_ASSERT_MSG(mSelectedIndex < (int)mItems.size(), "Request to show items being executed, but currently selected index in ring is out of bounds\n");

        // The screen position of each item, -1 for the ones not shown.
        eastl::vector<int,eastl::allocator> screenIndexList;
        for (unsigned int i = 0; i < mItems.size(); ++i)
        {
            screenIndexList.push_back(-1);
        }

        int halfToShow = mNumToShow / 2;
        for (int i = 0; i < mNumToShow; ++i)
        {
            int curIndex = (mSelectedIndex - halfToShow + i + mItems.size()) % mItems.size();
            screenIndexList.at(curIndex) = i;
        }

        for (unsigned int i = 0; i < mItems.size(); ++i)
        {
            int screenIndex = screenIndexList.at(i);

            if (screenIndex >= 0)
            {
                eRingAssetStatus status = mItems.at(i).GetStatus();

                // A loading item is drawn once ReceiveRecipeLoadedMessage marks it loaded.
                if (status == eRingAssetStatus_Hidden ||
                    ((status == eRingAssetStatus_Visible || status == eRingAssetStatus_Loaded) && mItems.at(i).GetScreenIndex() != screenIndex))
                {
                    RingItemDraw(i, screenIndex, mItems.at(i));
                    mItems.at(i).SetScreenIndex(screenIndex);
                }
            }
            else
            {
                if (mItems.at(i).GetStatus() == eRingAssetStatus_Visible)
                {
                    RingItemHide(mItems.at(i));
                    mItems.at(i).SetScreenIndex(-1);
                }
            }
        }
    }
}

/**
  \brief After the ring turned: requests the recipes of the mNumToLoad items around the selected one and
         unloads the loaded items outside them, then shows the ring again.
*/
// 0x83813530
void CACSelectionRing::DoMoveTasks()
{
#line 301
    XCORE_ASSERT_MSG(mSelectedIndex < (int)mItems.size(), "Request to show items being executed, but currently selected index in ring is out of bounds\n");

    // eRingAssetStatus_Loaded for the items to keep loaded, eRingAssetStatus_None for the others.
    eastl::vector<eRingAssetStatus,eastl::allocator> statusToBe;
    for (unsigned int i = 0; i < mItems.size(); ++i)
    {
        statusToBe.push_back(eRingAssetStatus_None);
    }
    int halfToLoad = mNumToLoad / 2;
    for (int i = 0; i < mNumToLoad; ++i)
    {
        int curIndex = (mSelectedIndex - halfToLoad + i + mItems.size()) % mItems.size();
        statusToBe.at(curIndex) = eRingAssetStatus_Loaded;
    }

    for (unsigned int i = 0; i < mItems.size(); ++i)
    {
        eRingAssetStatus curstatus = mItems.at(i).GetStatus();
        eRingAssetStatus toBeStatus = statusToBe.at(i);

        if (toBeStatus == eRingAssetStatus_Loaded)
        {
            if (curstatus == eRingAssetStatus_None)
            {
                RingItemRecipeLoad(i, mItems.at(i));
            }
        }
        else if (curstatus != eRingAssetStatus_None)
        {
            if (curstatus == eRingAssetStatus_Loading)
            {
                // Still loading: left for a later move or for DoUnloadingTasks.
            }
            else
            {
                RingItemUnload(mItems.at(i));
            }
        }
    }

    mRingStatus = eCACSelectionRingStatus_Showing;
}

/**
  \brief Hides every visible item.
*/
// 0x83813788
void CACSelectionRing::DoHideTasks()
{
    for (unsigned int i = 0; i < mItems.size(); ++i)
    {
        eRingAssetStatus curstatus = mItems.at(i).GetStatus();
        if (curstatus == eRingAssetStatus_Visible)
        {
            RingItemHide(mItems.at(i));
        }
    }
}

/**
  \brief Unloads every loaded item; once no item is still loading, empties the ring, makes it ready again
         and stops listening for loaded recipes.
*/
// 0x83813820
void CACSelectionRing::DoUnloadingTasks()
{
    bool success = true;
    for (unsigned int i = 0; i < mItems.size(); ++i)
    {
        eRingAssetStatus curstatus = mItems.at(i).GetStatus();

        if (curstatus != eRingAssetStatus_None)
        {
            if (curstatus == eRingAssetStatus_Loading)
            {
                success = false;
            }
            else
            {
                RingItemUnload(mItems.at(i));
            }
        }
    }

    if (success)
    {
        mItems.clear();
        mRingStatus = eCACSelectionRingStatus_Ready;
        mRecipeLoadedListener.Release();
    }
}

/**
  \brief Requests the recipe of an item: a material clone of the CaC master recipe with the item's part model
         and material variant in its slot's component, named "<mLoadingName><n>".
  \param indexToLoad  The item's index in the ring.
  \param loadingItem  The item; it is the recipe's load callback and gets the recipe's asset ID.
*/
// 0x83813900
void CACSelectionRing::RingItemRecipeLoad(int indexToLoad, CACSelRingItem &loadingItem)
{
    BE::CACPart part;
    xcore::xmap<Util::PooledString,eastl::pair<assman::cAssetID,assman::cAssetID>,38,0,eastl::less<Util::PooledString> > selections;
    const BE::CACPartDB *cacpartdb = &TheCACPartDB::Get();

    char recipeName[64];
    ++mLoadingNumber;
    if (mLoadingNumber > CAC_RING_MAX_LOADING_NUMBER)
    {
        mLoadingNumber = 0;
    }

    rw::core::stdc::Snprintf(recipeName, sizeof(recipeName), "%s%d", mLoadingName.c_str(), mLoadingNumber);

    BE::_CACPartID itemID = loadingItem.GetPartID();

    cacpartdb->GetPart(part, itemID);
    eastl::basic_string<char,eastl::allocator> slotDesc(cacpartdb->ConvertToComponentString(part.GetSlot()));
    eastl::pair<assman::cAssetID,assman::cAssetID> model_modvariant = eastl::make_pair(part.GetModelID(), part.GetMaterialVariantID());
    selections.insert(eastl::make_pair(slotDesc.c_str(), model_modvariant));

    DebugTextOutputAssetInfo("LOADING RECIPE FOR ITEM", itemID, indexToLoad);

    loadingItem.SetStatus(eRingAssetStatus_Loading);
#line 414
    mCACMaster->Lock(__FILE__, __LINE__);
    Schema::CharacterSchema *recipe = mCACMaster->CreateRecipeByComponentModelAndMaterialVariant(recipeName, selections, &loadingItem, Schema::CharacterSchema::CloneType_MaterialClone);
    loadingItem.SetAssetID(recipe->GetAssetID());
    mCACMaster->Unlock();
}

/**
  \brief Draws an item at a screen position of the ring (translated, rotated by the tunables' x and y
         rotation, scaled); a loading item is skipped.
  \param itemIndex    The item's index in the ring.
  \param screenIndex  The screen position.
  \param showingItem  The item.
*/
// 0x83813B40
void CACSelectionRing::RingItemDraw(int itemIndex, int screenIndex, CACSelRingItem &showingItem)
{
    eRingAssetStatus curstatus = showingItem.GetStatus();

    if (curstatus == eRingAssetStatus_Loading)
    {
        // Not loaded yet: ReceiveRecipeLoadedMessage marks it loaded, and DoShowTasks draws it then.
    }
    else
    {
        // zPos (the distance from the near end of the ring) is computed but not used.
        float zPos = (float)screenIndex;
        int half = mNumToShow / 2;
        if (screenIndex > half)
        {
            zPos = (float)mNumToShow - zPos;
        }

        bool initialDraw = curstatus == eRingAssetStatus_Loaded;

        {
            BE::_CACPartID itemID = showingItem.GetPartID();

            if (initialDraw)
            {
                DebugTextOutputAssetInfo("DRAWING FOR FIRST TIME", itemID, itemIndex);
            }

            if (itemIndex == mSelectedIndex && showingItem.Display())
            {
                DebugOutputAssetInfo(itemID, itemIndex);
                showingItem.Display(false);
            }
        }

        rw::math::vpu::Matrix44 mat;
        mat.SetIdentity();

        mat = rw::math::vpu::Matrix44Translate(mat, mPositions[screenIndex]);
        mat = rw::math::vpu::RotateAroundXAxis(mat, mDisplayData.rotation_x * rw::math::fpu::DEGREES_TO_RADIANS);
        mat = rw::math::vpu::RotateAroundYAxis(mat, mDisplayData.rotation_y * rw::math::fpu::DEGREES_TO_RADIANS);
        mat = rw::math::vpu::ScaleRow(mat, mDisplayData.scale, mDisplayData.scale, mDisplayData.scale);

        // The first draw also sets the recipe; later draws only move the item.
        cMsgRenderCharacter smsg(showingItem.GetAssetID(), stdRecipe, mat, static_cast<eCommand>(updateRecipe + !initialDraw));
        Presentation::Get()->GetBroadcaster().SendMsg(smsg);
        showingItem.SetStatus(eRingAssetStatus_Visible);
    }
}

/**
  \brief Hides an item by moving it far below the screen.
  \param item  The item.
*/
// 0x83813E38
void CACSelectionRing::RingItemHide(CACSelRingItem &item)
{
    rw::math::vpu::Vector3 pos(0.0f, -200.0f, 0.5f);
    rw::math::vpu::Matrix44 mat = rw::math::vpu::Matrix44FromTranslation(pos);

    cMsgRenderCharacter smsg(item.GetAssetID(), stdRecipe, mat, updateTrans);
    Presentation::Get()->GetBroadcaster().SendMsg(smsg);
    item.SetStatus(eRingAssetStatus_Hidden);
}

/**
  \brief Asks the schema manager to unload an item's recipe.
  \param item  The item.
*/
// 0x83813F10
void CACSelectionRing::RingItemUnload(CACSelRingItem &item)
{
    Schema::CharacterSchema *unloadRecipe = TheGameAssetManager::Get().GetRegistryObject<Schema::CharacterSchema>(item.GetAssetID());
    SchemaManager *schemaMan = &TheSchemaManager::Get();
    schemaMan->RequestUnload(unloadRecipe, NULL);

    item.SetStatus(eRingAssetStatus_None);
}

/**
  \brief The selected item's part.
  \return  Its part ID; kInvalidPartID for an empty ring.
*/
// 0x83813F88
BE::_CACPartID CACSelectionRing::GetCurrentSelection() const
{
    if (mItems.size() != 0)
    {
        return mItems.at(mSelectedIndex).GetPartID();
    }

    return BE::kInvalidPartID;
}

/**
  \brief Turns the ring to the next item (the one before the selected index).
  \param nextitem  Receives the new selected part (kInvalidPartID for an empty ring).
*/
// 0x83814030
void CACSelectionRing::Next(BE::_CACPartID &nextitem)
{
#line 506
    XCORE_ASSERT_MSG(IsReady(), "Attempting to move the ring to the next item before the ring is ready. Current status of ring is %d.\n", mRingStatus);
    nextitem = BE::kInvalidPartID;
    if (mItems.size() != 0)
    {
        // The info overlay shows the newly selected item.
        mItems.at(mSelectedIndex).Display(false);
        mSelectedIndex = (mSelectedIndex - 1 + mItems.size()) % mItems.size();
        mItems.at(mSelectedIndex).Display(true);
        nextitem = mItems.at(mSelectedIndex).GetPartID();
        mRingStatus = eCACSelectionRingStatus_Moving;
    }
}

/**
  \brief Turns the ring to the previous item (the one after the selected index).
  \param previtem  Receives the new selected part (kInvalidPartID for an empty ring).
*/
// 0x83814178
void CACSelectionRing::Previous(BE::_CACPartID &previtem)
{
#line 521
    XCORE_ASSERT_MSG(IsReady(), "Attempting to move the ring to the previous item before the ring is ready. Current status of ring is %d.\n", mRingStatus);
    previtem = BE::kInvalidPartID;
    if (mItems.size() != 0)
    {
        // The info overlay shows the newly selected item.
        mItems.at(mSelectedIndex).Display(false);
        mSelectedIndex = (mSelectedIndex + 1) % mItems.size();
        mItems.at(mSelectedIndex).Display(true);
        previtem = mItems.at(mSelectedIndex).GetPartID();
        mRingStatus = eCACSelectionRingStatus_Moving;
    }
}

// 0x838142B0
void CACSelectionRing::Show()
{
#line 536
    XCORE_ASSERT_MSG(IsReady(), "Attempting to Show the ring before the ring is ready, current ring status is %d\n", mRingStatus);
    mRingStatus = eCACSelectionRingStatus_Showing;
}

/**
  \brief Starts hiding the ring, and clears the asset info overlay.
*/
// 0x83814328
void CACSelectionRing::Hide()
{
#line 543
    XCORE_ASSERT_MSG(IsReady(), "Attempting to Hide the ring before the ring is ready. Current status of ring is %d.\n", mRingStatus);
    mRingStatus = eCACSelectionRingStatus_Hiding;

    DebugOutputAssetInfo(BE::kInvalidPartID, -1);
}

/**
  \brief Whether the ring accepts requests; always true in this build.
  \return  true.
*/
// 0x838143B8
bool CACSelectionRing::IsReady()
{
    return true;
}

/**
  \brief Starts unloading the ring, and clears the asset info overlay.
*/
// 0x838143C8
void CACSelectionRing::Unload()
{
    mRingStatus = eCACSelectionRingStatus_Unloading;
    DebugOutputAssetInfo(BE::kInvalidPartID, 0);
}

/**
  \brief With kbEnableCACAssetInfo (or Juice's CaC asset info switch): prints a part's attributes.
  \param title      The heading.
  \param partID     The part (kInvalidPartID: nothing is printed).
  \param listIndex  Its index in the ring.
*/
// 0x83814410
void CACSelectionRing::DebugTextOutputAssetInfo(const char *title, BE::_CACPartID partID, int listIndex)
{
    // Juice turns the asset info on remotely.
    if (TheJuiceSkateFEManager::Get().GetCaCAssetInfo())
    {
        kbEnableCACAssetInfo.Set(true);
    }

    if (kbEnableCACAssetInfo)
    {
        FE::FEStringList partStrList;

        if (partID != BE::kInvalidPartID)
        {
            xcore::xfixed_string<char,128,9,0,0> val("");
            xcore::xfixed_string<char,32,9,0,0> key("");
            eastl::basic_string<char,eastl::allocator> keyvalstr;
            const BE::CACPartDB *partdb = &TheCACPartDB::Get();

            const BE::CACPart *part = partdb->GetPart(partID);

#line 584
            XCORE_PRINT("FE", "\n[SELECTION RING] %s:\n", title);
            XCORE_PRINT("FE", "List index position: %d/%d\n", listIndex + 1, mItems.size());
            XCORE_PRINT("FE", "Part ID: %#I64x:%#I64x\n", partID.model(), partID.material());
            for (BE::eCACPartAttribute i = BE::eCACPartAttribute_LockGroup; i < BE::eCACPartAttribute_Count; i = static_cast<BE::eCACPartAttribute>(i + 1))
            {
                keyvalstr.clear();
                partdb->ConvertToAttributeKeyname(key, i);
                keyvalstr.append(key.c_str());
                keyvalstr.append(" : ");
                partdb->GetStringAttrib(val, i, part);
                keyvalstr.append(val.c_str());
                keyvalstr.make_upper();
                XCORE_PRINT("FE", "%s\n", keyvalstr.c_str());
            }
            XCORE_PRINT("FE", "\n");
        }
    }
}

/**
  \brief With kbEnableCACAssetInfo (or Juice's CaC asset info switch): shows a part's attributes in the asset
         info overlay (cMsgShowAssetName); kInvalidPartID sends an empty list, which clears it.
  \param partID     The part.
  \param listIndex  Its index in the ring.
*/
// 0x838146E0
void CACSelectionRing::DebugOutputAssetInfo(BE::_CACPartID partID, int listIndex)
{
    // Juice turns the asset info on remotely.
    if (TheJuiceSkateFEManager::Get().GetCaCAssetInfo())
    {
        kbEnableCACAssetInfo.Set(true);
    }

    if (kbEnableCACAssetInfo)
    {
        FE::FEStringList partStrList;

        if (partID != BE::kInvalidPartID)
        {
            eastl::basic_string<char,eastl::allocator> keyvalstr;
            const BE::CACPartDB *partdb = &TheCACPartDB::Get();

            const BE::CACPart *part = partdb->GetPart(partID);

            keyvalstr.sprintf("List index position: %d/%d", listIndex, mItems.size());
            partStrList.PushString(keyvalstr.c_str());
            keyvalstr.clear();

            keyvalstr.sprintf("PART ID: %#I64x:%#I64x", partID.model(), partID.material());
            partStrList.PushString(keyvalstr.c_str());
            keyvalstr.clear();

            xcore::xfixed_string<char,32,9,0,0> key;
            xcore::xfixed_string<char,128,9,0,0> val;

            for (BE::eCACPartAttribute i = BE::eCACPartAttribute_LockGroup; i < BE::eCACPartAttribute_Count; i = static_cast<BE::eCACPartAttribute>(i + 1))
            {
                keyvalstr.clear();
                partdb->ConvertToAttributeKeyname(key, i);
                keyvalstr.append(key.c_str());
                keyvalstr.append(" : ");
                partdb->GetStringAttrib(val, i, part);
                keyvalstr.append(val.c_str());
                keyvalstr.make_upper();
                partStrList.PushString(keyvalstr.c_str());
            }
        }

        cMsgShowAssetName msg(partStrList);
        Presentation *presentation = Presentation::Get();
        if (presentation != NULL)
        {
            presentation->GetBroadcaster().SendMsg(msg);
        }
    }
}

/**
  \brief A recipe finished loading: searches the ring outward from the selected item for the item with that
         recipe and marks it loaded.
  \param msg  The message (the recipe's asset ID).
*/
// 0x83814968
void CACSelectionRing::ReceiveRecipeLoadedMessage(const cMsgRecipeLoaded &msg)
{
    assman::cAssetID loadedItemID = msg.GetAssetID();

    // Look at the items i after and i before the selected one, for growing i.
    int listsize = mItems.size();
    int foundindex = -1;

    for (int i = 0; foundindex == -1; ++i)
    {
        if (i + mSelectedIndex >= listsize && mSelectedIndex - i < 0)
        {
            foundindex = kRingItemNotFound;
        }
        else
        {
            if (mSelectedIndex + i < listsize && mSelectedIndex + i >= 0)
            {
                if (mItems.at(mSelectedIndex + i).GetAssetID() == loadedItemID)
                {
                    foundindex = mSelectedIndex + i;
                }
            }

            if (foundindex == -1 && mSelectedIndex - i >= 0 && mSelectedIndex - i < listsize)
            {
                if (mItems.at(mSelectedIndex - i).GetAssetID() == loadedItemID)
                {
                    foundindex = mSelectedIndex - i;
                }
            }
        }
    }

    if (foundindex != kRingItemNotFound)
    {
        mItems.at(foundindex).SetAssetID(loadedItemID);
        mItems.at(foundindex).SetStatus(eRingAssetStatus_Loaded);
    }
}

/**
  \brief Whether this is the ring of a slot and accepts requests (ready, showing or moving).
  \param slot  The slot.
  \return      true when ready.
*/
// 0x83814B88
bool CACSelectionRing::IsReady(BE::PARTSLOT slot) const
{
    return mSlot == slot
        && (mRingStatus == eCACSelectionRingStatus_Showing
            || mRingStatus == eCACSelectionRingStatus_Moving
            || mRingStatus == eCACSelectionRingStatus_Ready);
}

// 0x838528B0
bool SelectionRingSort_Bottoms::operator()(const BE::CACPart *p1, const BE::CACPart *p2) const
{
    return p1->GetPantStyle() < p2->GetPantStyle();
}

/**
  \brief Orders the ring's parts: bottoms (pants) by pant style; other slots keep the database order.
  \param partslist  The parts; reordered in place.
  \param slot       Their slot.
*/
// 0x83814BF8
void CACSelectionRing::SortList(eastl::vector<BE::_CACPartID,eastl::allocator> &partslist, BE::PARTSLOT slot) const
{
    if (partslist.size() != 0)
    {
        switch (slot)
        {
            case BE::BOTTOM:
            {
                xcore::xvector<BE::CACPart const *,9,0> parts;
                parts.reserve(partslist.size());
                eastl::vector<BE::_CACPartID,eastl::allocator>::iterator iter = partslist.begin(), endlist = partslist.end();
                const BE::CACPartDB *db = &TheCACPartDB::Get();
                const BE::CACPart *partref = NULL;
                for (; iter != endlist; ++iter)
                {
                    partref = db->GetPart(*iter);
                    parts.push_back(partref);
                }

                eastl::sort(parts.begin(), parts.end(), SelectionRingSort_Bottoms());

                xcore::xvector<BE::CACPart const *,9,0>::iterator prefiter = parts.begin(), prefend = parts.end();
                for (int i = 0; prefiter != prefend; ++prefiter, ++i)
                {
                    partslist[i] = (*prefiter)->GetPartDatabaseID();
                }
                break;
            }
        }
    }
}

/**
  \brief Removes the parts another brand made (and IDs the database does not know).
  \param partslist       The parts; changed in place.
  \param slot            Their slot.
  \param manufacturerID  The brand to keep (0: keep every part).
*/
// 0x83814D98
void CACSelectionRing::RemovePartsNotMadeBy(eastl::vector<BE::_CACPartID,eastl::allocator> &partslist, BE::PARTSLOT slot, unsigned int manufacturerID) const
{
    if (!partslist.empty() && manufacturerID != 0)
    {
        eastl::vector<BE::_CACPartID,eastl::allocator>::iterator iter = partslist.begin(), endlist = partslist.end();
        const BE::CACPartDB *db = &TheCACPartDB::Get();
        while (iter != endlist)
        {
            const BE::CACPart *pref = db->GetPart(*iter, slot);
            if (pref == NULL || pref->GetManufacturerHALID() != manufacturerID)
            {
                if (pref == NULL)
                {
#line 784
                    XCORE_SPAM("ERROR!!!! CACSelectionRing: Part id given does not represent any valid part in the CAC parts database!!!!\n");
                }

                iter = partslist.erase(iter);
                endlist = partslist.end();
            }
            else
            {
                ++iter;
            }
        }
    }
}

} // namespace Sk8
