// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::CaCSelectionRingManager: the queue of load, show, hide and unload commands for the CaC selection ring.

#include "cacselectionringmanager.h"

#include "cacselectionring.h"
#include "be/cac/be_cac.h"
#include "generated/attribsys/classes/cac_position.h"
#include "render/renderman.h"
#include "rw/math/vpu/detail/vector3_type_inline.h"
#include "scaffold/attrib/attribsysutils.h"

// The #line directives put each assert on the line the binary passes as __LINE__.

namespace Sk8 {
namespace FE {

static cVarIntRef kNumAccessoryItems("FE_CAC", "kNumAccessoryItems", "Number of Accessories to show in ring", 3, 0, 20, NULL);
static cVarIntRef kNumTorsoItems("FE_CAC", "kNumTorsoItems", "Number of Torso items to show in ring", 3, 0, 20, NULL);
static cVarIntRef kNumLegItems("FE_CAC", "kNumLegItems", "Number of Leg items to show in ring", 3, 0, 20, NULL);
static cVarIntRef kNumHairItems("FE_CAC", "kNumHairItems", "Number of Hair/Hat items to show in ring", 3, 0, 20, NULL);
static cVarIntRef kNumFeetItems("FE_CAC", "kNumFeetItems", "Number of Feet items to show in ring", 7, 0, 20, NULL);
static cVarIntRef kNumSkateDeckItems("FE_CAC", "kNumSkateDeckItems", "Number of Skate Deck items to show in ring", 3, 0, 20, NULL);
static cVarIntRef kNumSkateTruckItems("FE_CAC", "kNumSkateTruckItems", "Number of Skate Truck items to show in ring", 3, 0, 20, NULL);
static cVarIntRef kNumSkateWheelItems("FE_CAC", "kNumSkateWheelItems", "Number of Skate Wheel items to show in ring", 7, 0, 20, NULL);
static cVarIntRef kNumHatItems("FE_CAC", "kNumHatItems", "Number of Hat items to show in ring", 5, 0, 20, NULL);
static cVarIntRef kMaxItemsToLoad("FE_CAC", "kMaxItemsToLoad", "Total number of items to load for each ring", 11, 0, 20, NULL);

/**
  \brief An idle manager: no ring, no command, tunables loaded by Initialize.
*/
// 0x838111B0
CaCSelectionRingManager::CaCSelectionRingManager()
    : mCurrentState(eCaCState_None),
      mCurrentRing(NULL),
      mActiveSlot(Sk8::BE::MAX_PARTSLOT),
      mCurrentCommand(),
      mShutdown(false),
      mActive(false),
      mManufacturerID(0),
      mActivePlayer(Sk8::BE::PLAYER1),
      mSkateShop(Sk8::BE::eCACSkateShopTypes_InitialCAC)
{
    mCaCBackend = (Sk8::BE::CACBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_CAC);
}

// 0x83811268
CaCSelectionRingManager::~CaCSelectionRingManager()
{
    Purge();
    mCaCBackend = NULL;
}

/**
  \brief Resets the manager for a CaC session and loads the ring tunables.
*/
// 0x838112C0
void CaCSelectionRingManager::Initialize()
{
    mCurrentState = eCaCState_None;
    mActiveSlot = Sk8::BE::MAX_PARTSLOT;
    mCurrentCommand.empty();    // (sic) the result is discarded: the command queue is not cleared
    mShutdown = false;
    mActive = false;
    mManufacturerID = 0;
    mActivePlayer = Sk8::BE::PLAYER1;
    mSkateShop = Sk8::BE::eCACSkateShopTypes_InitialCAC;

    GetTunables();
}

/**
  \brief Loads the ring tunables of every CaC state from the cac_position collections: the eCaCState_None one
         sets every state, then each collection sets its own state; without widescreen, the standard
         definition offsets are added.
*/
// 0x83811348
void CaCSelectionRingManager::GetTunables()
{
    eastl::vector<unsigned __int64,eastl::allocator> keyVector;
    AttribSysUtils::GetCollections(Attrib::Gen::cac_position::ClassKey(), keyVector);

    eastl::vector<unsigned __int64,eastl::allocator>::iterator iter = keyVector.begin();
    eastl::vector<unsigned __int64,eastl::allocator>::iterator enditer = keyVector.end();

    bool initComplete = false;
    for (; iter != enditer && !initComplete; ++iter)
    {
        Attrib::Gen::cac_position cacpos(*iter, 0);

        initComplete = cacpos.cac_screen() == eCaCState_None;
        if (initComplete)
        {
            // The generic tunables: the default of every state.
            for (int i = 0; i < eCaCState_MAX; ++i)
            {
                mTunables[i].selected_pos = cacpos.selring_selected_item_position();
                mTunables[i].itemsToShow = cacpos.selring_num_items_shown();
                mTunables[i].itemsToLoad = cacpos.selring_num_items_loaded();
                mTunables[i].spacing = cacpos.selring_item_spacing();
                mTunables[i].rotation_x = cacpos.selring_item_rotation_x();
                mTunables[i].rotation_y = cacpos.selring_item_rotation_y();
                mTunables[i].scale = cacpos.selring_item_scale_factor();
                mTunables[i].non_widescreen_offset = cacpos.standard_def_offset();
                mTunables[i].non_widescreen_rotation_x = cacpos.standard_def_rotation_x();
                mTunables[i].non_widescreen_rotation_y = cacpos.standard_def_rotation_y();
                mTunables[i].non_widescreen_spacing = cacpos.standard_def_spacing();
            }
        }
    }

    iter = keyVector.begin();
    enditer = keyVector.end();
    eCaCState curstate = eCaCState_None;
    for (; iter != enditer; ++iter)
    {
        Attrib::Gen::cac_position cacpos(*iter, 0);

        curstate = cacpos.cac_screen();

        mTunables[curstate].selected_pos = cacpos.selring_selected_item_position();
        mTunables[curstate].itemsToShow = cacpos.selring_num_items_shown();
        mTunables[curstate].itemsToLoad = cacpos.selring_num_items_loaded();
        mTunables[curstate].spacing = cacpos.selring_item_spacing();
        mTunables[curstate].rotation_x = cacpos.selring_item_rotation_x();
        mTunables[curstate].rotation_y = cacpos.selring_item_rotation_y();
        mTunables[curstate].scale = cacpos.selring_item_scale_factor();
        mTunables[curstate].non_widescreen_offset = cacpos.standard_def_offset();
        mTunables[curstate].non_widescreen_rotation_x = cacpos.standard_def_rotation_x();
        mTunables[curstate].non_widescreen_rotation_y = cacpos.standard_def_rotation_y();
        mTunables[curstate].non_widescreen_spacing = cacpos.standard_def_spacing();
    }

    if (!Sk8::Render::GfxMan->IsWidescreen())
    {
        Sk8::CacSelectionRingTunables *current = NULL;
        for (int i = 0; i < eCaCState_MAX; ++i)
        {
            current = &mTunables[i];

            current->selected_pos.SetX(current->selected_pos.GetX() + current->non_widescreen_offset.GetX());
            current->selected_pos.SetY(current->selected_pos.GetY() + current->non_widescreen_offset.GetY());
            current->selected_pos.SetZ(current->selected_pos.GetZ() + current->non_widescreen_offset.GetZ());
            current->spacing += current->non_widescreen_spacing;
            current->rotation_x += current->non_widescreen_rotation_x;
            current->rotation_y += current->non_widescreen_rotation_y;
        }
    }
}

// 0x83811950
void CaCSelectionRingManager::Purge()
{
}

/**
  \brief Starts a CaC session for a player and a skate shop.
  \param playernum  The player.
  \param skateShop  The skate shop whose parts the rings show.
*/
// 0x83811958
void CaCSelectionRingManager::Startup(Sk8::BE::PLAYERS playernum, Sk8::BE::eCACSkateShopTypes skateShop)
{
    Initialize();
    mActivePlayer = playernum;
    mSkateShop = skateShop;
}

/**
  \brief Queues the unload of the ring; IsShutdown is true once it is done.
*/
// 0x838119A0
void CaCSelectionRingManager::Shutdown()
{
    UnloadRing();
}

/**
  \brief Runs the first queued command (removed once the ring has done it), then updates the ring.
  \param dT  Elapsed time.
*/
// 0x838119C8
void CaCSelectionRingManager::Update(unsigned int dT)
{
    if (!mCurrentCommand.empty())
    {
        switch (mCurrentCommand.front())
        {
            case eCACSelRingCmd_Load:
                if (mCurrentRing != NULL)
                {
#line 174
                    XCORE_ASSERT_MSG(mCurrentRing->GetCurrentSlot() == mActiveSlot, "Command to Load a ring was issued, but a ring of another slot is already loaded! Unload current ring first THEN load new.");
                    if (mCurrentRing->IsReady())
                    {
                        mShutdown = false;
                        mCurrentCommand.pop();
                    }
                }
                else
                {
                    // The command stays queued until the ring is ready (the branch above).
                    GetTunables();

                    mCurrentRing = new (kMemCategory_CAC, "CACSelectionRingManager::LoadRing", EA::Allocator::MEM_TEMP) Sk8::CACSelectionRing(mActiveSlot, mTunables[mCurrentState], Sk8::BE::CACBackEnd::GetCACMasterRecipe());
                    mCurrentRing->Load(Sk8::BE::kInvalidPartID, mActivePlayer, mManufacturerID, mSkateShop);
                }
                break;

            case eCACSelRingCmd_Unload:
                mActive = false;
                if (mCurrentRing != NULL)
                {
                    if (mCurrentRing->IsReady())
                    {
                        if (mCurrentRing->UnloadComplete())
                        {
                            delete mCurrentRing;
                            mCurrentRing = NULL;
                            mCurrentCommand.pop();
                            mShutdown = mCurrentCommand.empty();
                        }
                        else
                        {
                            mCurrentRing->Unload();
                        }
                    }
                }
                else
                {
                    mCurrentCommand.pop();
                    mShutdown = mCurrentCommand.empty();
                }
                break;

            case eCACSelRingCmd_Hide:
                mActive = false;
                if (mCurrentRing != NULL)
                {
                    if (mCurrentRing->IsReady())
                    {
                        mCurrentRing->Hide();
                        mCurrentCommand.pop();
                    }
                }
                else
                {
                    mCurrentCommand.pop();
                }
                break;

            case eCACSelRingCmd_Show:
                if (mCurrentRing != NULL)
                {
                    if (mCurrentRing->IsReady())
                    {
                        mCurrentRing->Show();
                        mActive = true;
                        mCurrentCommand.pop();
                    }
                }
                else
                {
#line 243
                    XCORE_ASSERT_MSG(false, "Ring is NULL yet Show called... is this expected behaviour?!\n");
                    mCurrentCommand.pop();
                }
                break;
        }
    }

    if (mCurrentRing != NULL)
    {
        mCurrentRing->Update(dT);
    }
}

/**
  \brief Records the current CaC state (it picks the ring tunables of the next ring loaded).
  \param state  The state.
*/
// 0x83811D98
void CaCSelectionRingManager::SetCurrentState(eCaCState state)
{
    if (mCurrentState != state)
    {
        mCurrentState = state;
    }
}

// 0x83811DC8
void CaCSelectionRingManager::OnEvent(eCaCEvent eventID)
{
}

/**
  \brief Shows the ring of a slot and brand: the current one when it matches, else (after hiding the current
         one) a newly loaded one.
  \param slot             The slot (MAX_PARTSLOT is ignored).
  \param manufacturer_id  The brand.
*/
// 0x83811DD8
void CaCSelectionRingManager::Show(Sk8::BE::PARTSLOT slot, unsigned int manufacturer_id)
{
    if (slot != Sk8::BE::MAX_PARTSLOT)
    {
        mManufacturerID = manufacturer_id;

        if (mCurrentRing != NULL && (mCurrentRing->GetCurrentSlot() != slot || mCurrentRing->GetManufacturerID() != mManufacturerID))
        {
            mCurrentCommand.push(eCACSelRingCmd_Hide);
            LoadRing(slot);
            mCurrentCommand.push(eCACSelRingCmd_Show);
        }
        else if (mCurrentRing != NULL)
        {
            mCurrentCommand.push(eCACSelRingCmd_Show);
        }
        else
        {
            LoadRing(slot);
            mCurrentCommand.push(eCACSelRingCmd_Show);
        }
    }
}

/**
  \brief Queues hiding the ring.
*/
// 0x83811EF0
void CaCSelectionRingManager::Hide()
{
    mCurrentCommand.push(eCACSelRingCmd_Hide);
}

/**
  \brief Queues loading the ring of a slot (after unloading the current one).
  \param slot  The slot.
  \return      Always true.
*/
// 0x83811F28
bool CaCSelectionRingManager::LoadRing(Sk8::BE::PARTSLOT slot)
{
    if (mCurrentRing != NULL)
    {
        mActiveSlot = slot;

        mCurrentCommand.push(eCACSelRingCmd_Unload);
        mCurrentCommand.push(eCACSelRingCmd_Load);
    }
    else
    {
        mActiveSlot = slot;
        mCurrentCommand.push(eCACSelRingCmd_Load);
    }

    return true;
}

/**
  \brief Queues unloading the ring.
*/
// 0x83811FC8
void CaCSelectionRingManager::UnloadRing()
{
    mShutdown = false;
    mCurrentCommand.push(eCACSelRingCmd_Unload);
}

/**
  \brief Turns the ring to its next part.
  \param nextID  Receives the part (kInvalidPartID without a ring).
*/
// 0x83812010
void CaCSelectionRingManager::RingNext(Sk8::BE::_CACPartID &nextID)
{
    if (mCurrentRing != NULL)
    {
        mCurrentRing->Next(nextID);
    }
    else
    {
        nextID = Sk8::BE::kInvalidPartID;
    }
}

/**
  \brief Turns the ring to its previous part.
  \param prevID  Receives the part (kInvalidPartID without a ring).
*/
// 0x83812068
void CaCSelectionRingManager::RingPrevious(Sk8::BE::_CACPartID &prevID)
{
    if (mCurrentRing != NULL)
    {
        mCurrentRing->Previous(prevID);
    }
    else
    {
        prevID = Sk8::BE::kInvalidPartID;
    }
}

/**
  \brief The ring's selected part.
  \return  Its part ID; kInvalidPartID without a ring.
*/
// 0x838120C0
Sk8::BE::_CACPartID CaCSelectionRingManager::GetCurrentSelection() const
{
    if (mCurrentRing != NULL)
    {
        return mCurrentRing->GetCurrentSelection();
    }

    return Sk8::BE::kInvalidPartID;
}

/**
  \brief The ring's slot.
  \return  Its slot; MAX_PARTSLOT without a ring.
*/
// 0x83812148
Sk8::BE::PARTSLOT CaCSelectionRingManager::GetCurrentRingSlot()
{
    if (mCurrentRing != NULL)
    {
        return mCurrentRing->GetCurrentSlot();
    }

    return Sk8::BE::MAX_PARTSLOT;
}

/**
  \brief Whether the ring of a slot and brand is loaded and ready.
  \param slot       The slot.
  \param ringbrand  The brand.
  \return           true when ready.
*/
// 0x83812190
bool CaCSelectionRingManager::RingReady(Sk8::BE::PARTSLOT slot, unsigned int ringbrand) const
{
    return mCurrentRing != NULL
        && mCurrentRing->GetCurrentSlot() == slot
        && mCurrentRing->GetManufacturerID() == ringbrand
        && mCurrentRing->IsReady(slot);
}

} // namespace FE
} // namespace Sk8
