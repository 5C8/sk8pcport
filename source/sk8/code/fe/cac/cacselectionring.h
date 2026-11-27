// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CACSelectionRing: the ring of part models the player scrolls through in Create-a-Character.

#ifndef FE_CAC_CACSELECTIONRING_H
#define FE_CAC_CACSELECTIONRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xfixed_vector.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/containers/xcontainer_common.h"
#include "EASTL/string.h"
#include "EASTL/vector.h"
#include "rw/math/vpu/vector3.h"
#include "assman/assetloader.h"    // assman::cAssetRequestCallback
#include "be/cac/be_cac.h"
#include "command/commanddata.h"    // eRingAssetStatus
#include "generated/eventsys/messages/cmsgrecipeloaded.h"
#include "eventsys/runtime/hermes.h"
#include "xcore/containers/xfixed_string.h"

namespace Sk8 {

/// Layout of one create-a-character selection ring (CaCSelectionRingManager keeps 22, one per
/// ring, handed to each CACSelectionRing): items shown and loaded, item positions, the selected
/// item's position, rotation, scale and spacing, with separate values for non-widescreen displays.
struct CacSelectionRingTunables
{
    int itemsToShow;
    int itemsToLoad;
    eastl::vector<rw::math::vpu::Vector3,eastl::allocator> pos;
    rw::math::vpu::Vector3 selected_pos;
    float rotation_y;
    float rotation_x;
    float scale;
    float spacing;
    rw::math::vpu::Vector3 non_widescreen_offset;
    float non_widescreen_spacing;
    float non_widescreen_rotation_x;
    float non_widescreen_rotation_y;
};

} // namespace Sk8

namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {
namespace BE {

class CACPart;

} // namespace BE

/// One item of a selection ring: the part it shows, its model asset and load status, and the
/// ring position it is drawn at.
class CACSelRingItem : public assman::cAssetRequestCallback
{
    eRingAssetStatus mStatus;
    assman::cAssetID mAssetID;
    BE::_CACPartID mPartID;
    bool mDisplayData;
    int mScreenIndex;

public:
    CACSelRingItem(const CACSelRingItem &source)
    : assman::cAssetRequestCallback(),
      mAssetID(),
      mPartID()
    {
        // Copies everything except mDisplayData.
        SetPartID(source.GetPartID());
        SetAssetID(source.GetAssetID());
        SetStatus(source.GetStatus());
        SetScreenIndex(source.GetScreenIndex());
    }

    CACSelRingItem()
    : assman::cAssetRequestCallback(),
      mStatus(eRingAssetStatus_None),
      mAssetID(assman::kInvalidAssetID),
      mPartID(BE::kInvalidPartID),
      mScreenIndex(-1)
    {
    }

    CACSelRingItem &operator=(const CACSelRingItem &source)
    {
        // Copies everything except mDisplayData.
        SetPartID(source.GetPartID());
        SetAssetID(source.GetAssetID());
        SetStatus(source.GetStatus());
        SetScreenIndex(source.GetScreenIndex());
        return *this;
    }

    virtual void OnComplete(assman::cAssetID assetID)
    {
    }

    eRingAssetStatus GetStatus() const
    {
        return mStatus;
    }

    assman::cAssetID GetAssetID() const
    {
        return mAssetID;
    }

    BE::_CACPartID GetPartID() const
    {
        return mPartID;
    }

    void Display(bool display)
    {
        mDisplayData = display;
    }

    bool Display() const
    {
        return mDisplayData;
    }

    int GetScreenIndex() const
    {
        return mScreenIndex;
    }

    void SetPartID(BE::_CACPartID partid)
    {
        mPartID = partid;
    }

    void SetAssetID(assman::cAssetID assetID)
    {
        mAssetID = assetID;
    }

    void SetStatus(eRingAssetStatus status)
    {
        mStatus = status;
    }

    void SetScreenIndex(int index)
    {
        mScreenIndex = index;
    }

    // (virtual destructor: compiler-generated, as the PDB has it)
};

/// The selection ring of one part slot: loads the models of the parts a manufacturer offers, shows
/// them around the character and rotates to the next or previous one.
class CACSelectionRing
{
public:
    enum eCACSelectionRingStatus
    {
        eCACSelectionRingStatus_Ready = 0,
        eCACSelectionRingStatus_Loading = 1,
        eCACSelectionRingStatus_Showing = 2,
        eCACSelectionRingStatus_Moving = 3,
        eCACSelectionRingStatus_Hiding = 4,
        eCACSelectionRingStatus_Unloading = 5,
    };

private:
    Hermes::SmartHandle mRecipeLoadedListener;
    int mSelectedIndex;
    int mNumToShow;
    int mNumToLoad;
    CacSelectionRingTunables &mDisplayData;
    eastl::vector<rw::math::vpu::Vector3,eastl::allocator> mPositions;
    BE::PARTSLOT mSlot;
    xcore::xfixed_vector<CACSelRingItem,300,9,0,1> mItems;
    Schema::CharacterSchema *mCACMaster;
    CACSelectionRing::eCACSelectionRingStatus mRingStatus;
    xcore::xfixed_string<char,64,9,0,0> mLoadingName;
    int mLoadingNumber;
    unsigned int mManufacturer;

public:
    CACSelectionRing(BE::PARTSLOT slot, CacSelectionRingTunables &tunables, Schema::CharacterSchema *cacRecipe);

    ~CACSelectionRing();

    void Load(BE::_CACPartID selected, BE::PLAYERS playerNum, unsigned int manufacturerID, BE::eCACSkateShopTypes skateshop);

    void Update(unsigned int dT);

    BE::_CACPartID GetCurrentSelection() const;

    BE::PARTSLOT GetCurrentSlot() const
    {
        return mSlot;
    }

    void Next(BE::_CACPartID &nextitem);

    void Previous(BE::_CACPartID &previtem);

    void Hide();

    void Show();

    bool IsReady(BE::PARTSLOT slot) const;

    bool IsReady();

    void Unload();

    bool UnloadComplete()
    {
        return mItems.empty();
    }

    unsigned int GetManufacturerID() const
    {
        return mManufacturer;
    }

private:
    void DoShowTasks();

    void DoMoveTasks(int, int);

    void DoMoveTasks();

    void DoHideTasks();

    void DoUnloadingTasks();

    int GetStartingIndex(BE::_CACPartID selected, eastl::vector<BE::_CACPartID,eastl::allocator> &partslist);

    void DebugOutputAssetInfo(BE::_CACPartID partID, int listIndex);

    void DebugTextOutputAssetInfo(const char *title, BE::_CACPartID partID, int listIndex);

    void RingItemRecipeLoad(int indexToLoad, CACSelRingItem &loadingItem);

    void RingItemDraw(int itemIndex, int screenIndex, CACSelRingItem &showingItem);

    void RingItemHide(CACSelRingItem &item);

    void RingItemUnload(CACSelRingItem &item);

    void SortList(eastl::vector<BE::_CACPartID,eastl::allocator> &partslist, BE::PARTSLOT slot) const;

    void RemovePartsNotMadeBy(eastl::vector<BE::_CACPartID,eastl::allocator> &partslist, BE::PARTSLOT slot, unsigned int manufacturerID) const;

    void CalculatePositions();

    void InitialLoadRequests();

    void ReceiveRecipeLoadedMessage(const cMsgRecipeLoaded &msg);
};

/// Orders bottoms (pants) parts for the ring.
struct SelectionRingSort_Bottoms
{
    bool operator()(const BE::CACPart *p1, const BE::CACPart *p2) const;
};

} // namespace Sk8

#endif // FE_CAC_CACSELECTIONRING_H
