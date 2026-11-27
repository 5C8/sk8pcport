// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CaCSelectionRingManager: drives the Create-a-Character part selection rings.

#ifndef FE_CAC_CACSELECTIONRINGMANAGER_H
#define FE_CAC_CACSELECTIONRINGMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/cac/cacselectionring.h"
#include "EASTL/string.h"
#include "EASTL/vector.h"
#include "rw/math/vpu/vector3.h"
#include "be/cac/be_cac_defines.h"
#include "EASTL/queue.h"
#include "fe/fe_thumbnail.h"    // eCaCState, eCaCEvent

namespace Sk8 {
namespace BE {

class CACBackEnd;

} // namespace BE

class CACSelectionRing;

namespace FE {

/// Loads, shows, hides and steps the selection ring of the current CaC part slot, one queued
/// command at a time, with the ring tunables of each state.
class CaCSelectionRingManager
{
public:
    enum eCACSelRingCmd
    {
        eCACSelRingCmd_None = 0,
        eCACSelRingCmd_Load = 1,
        eCACSelRingCmd_Hide = 2,
        eCACSelRingCmd_Show = 3,
        eCACSelRingCmd_Next = 4,
        eCACSelRingCmd_Previous = 5,
        eCACSelRingCmd_Unload = 6,
    };

private:
    Sk8::CacSelectionRingTunables mTunables[22];
    eCaCState mCurrentState;
    Sk8::CACSelectionRing *mCurrentRing;
    Sk8::BE::PARTSLOT mActiveSlot;
    eastl::queue<enum CaCSelectionRingManager::eCACSelRingCmd,eastl::deque<enum CaCSelectionRingManager::eCACSelRingCmd,eastl::allocator,64> > mCurrentCommand;
    bool mShutdown;
    bool mActive;
    unsigned int mManufacturerID;
    Sk8::BE::PLAYERS mActivePlayer;
    Sk8::BE::eCACSkateShopTypes mSkateShop;
    Sk8::BE::CACBackEnd *mCaCBackend;

public:
    CaCSelectionRingManager();

    ~CaCSelectionRingManager();

    void Initialize();

    void Purge();

    void Startup(Sk8::BE::PLAYERS playernum, Sk8::BE::eCACSkateShopTypes skateShop);

    void Shutdown();

    bool IsShutdown() const
    {
        return mShutdown;
    }

    void Update(unsigned int dT);

    void SetCurrentState(eCaCState state);

    void OnEvent(eCaCEvent eventID);

    void RingNext(Sk8::BE::_CACPartID &nextID);

    void RingPrevious(Sk8::BE::_CACPartID &prevID);

    Sk8::BE::_CACPartID GetCurrentSelection() const;

    Sk8::BE::PARTSLOT GetCurrentRingSlot();

    bool RingReady(Sk8::BE::PARTSLOT slot, unsigned int ringbrand) const;

    bool IsActive()
    {
        return mActive;
    }

    void Show(Sk8::BE::PARTSLOT slot, unsigned int manufacturer_id);

    void Hide();

private:
    void Previous();

    void Next();

    bool LoadRing(Sk8::BE::PARTSLOT slot);

    void UnloadRing();

    void GetTunables();
};

} // namespace FE
} // namespace Sk8

#endif // FE_CAC_CACSELECTIONRINGMANAGER_H
