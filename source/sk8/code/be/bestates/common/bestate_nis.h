// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_NIS: the back-end state of the NIS (non-interactive sequence) screens, which
/// preloads and opens the front-end screens of each NIS state (sponsor screens and bios included).

#ifndef BE_BESTATES_COMMON_BESTATE_NIS_H
#define BE_BESTATES_COMMON_BESTATE_NIS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/list.h"
#include "rw/core/resource/resourcetarget.h"
#include "xcore/containers/xcontainer_common.h"
#include "attribsys/runtime/attribsys.h"
#include "be/be_unlockables.h"
#include "presentation/visualdirector/vddata.h"
#include "render/jpeg.h"
#include "render/lighting/lightman.h"
#include "render/renderreflecttypes.h"
#include "rw/math/vpu/matrix44.h"
#include "be/bestates/bestate.h"
#include "EASTL/allocator.h"
#include "EASTL/functional.h"
#include "EASTL/vector.h"
#include "fe/fe_thumbnail.h"
#include "xcore/containers/xhash_map.h"

namespace Sk8 {
namespace FE {

// fe/fe_thumbnail.h defines these after its includes, some of which lead back here: declared ahead
// (MSVC forward-declared enums) so that this header compiles in either order.
enum eSk8FEScreenState : int;
enum eSk8HUDNISState : int;

} // namespace FE

/// Back-end state of the NIS screens (1760 bytes): the table of the NIS states (81) with their Xbox 360
/// and PS3 screens and sponsor ids, the screens loaded so far (mScreenMap, mLoadedScreenIds) and the
/// sponsors to load. OnLoaded, the loaded callback of the preloaded screens, marks one as loaded (the
/// callback object is a heap tScreenObj naming the screen).
class BackEndState_NIS : public BackEndState
{
public:
    /// Hash of a screen for ScreenMap: the screen's value.
    struct FEScreenState_hash
    {
        // 0x838F93A8
        unsigned int operator()(const FE::eSk8FEScreenState &val) const
        {
            return static_cast<unsigned int>(val);
        }
    };

    typedef xcore::xhash_map<enum FE::eSk8FEScreenState,int,7,0,BackEndState_NIS::FEScreenState_hash,eastl::equal_to<enum FE::eSk8FEScreenState>,0> ScreenMap;
    /// A preloaded screen, the callback object of OnLoaded.
    struct tScreenObj
    {
        FE::eSk8FEScreenState state;
    };

    /// One NIS state: whether it shows a sponsor (and which), and its screen on each platform.
    struct sNISStateTable
    {
        FE::eSk8HUDNISState mNISState;
        bool mIsSponsor;
        int mSponsorId;
        FE::eSk8FEScreenState m360Screen;
        FE::eSk8FEScreenState mPS3Screen;
    };

private:
    FE::eSk8HUDNISState mNISState;
    bool mReadyToSetScreenState;
    int mSubtitleId;
    BackEndState_NIS::sNISStateTable mNISStateTable[81];
    BackEndState_NIS::ScreenMap mScreenMap;
    eastl::vector<int,eastl::allocator> mLoadedScreenIds;
    eastl::vector<int,eastl::allocator> mSponsorsToLoad;
    static int mNumLoaded;
    static int mNumScreensToLoad;
    int mLastScreenId;
    bool mbSponsorReady;
    int mNumBiosShown;

public:
    BackEndState_NIS();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void SetState(int state);

    virtual void OnUpdate(unsigned int dT);

    void PreloadNISStates(const eastl::vector<enum FE::eSk8HUDNISState,eastl::allocator> &nisStates);

    void DeletePreloadedScreens();

    void MarkAsLoaded(FE::eSk8FEScreenState screen, int screenId);

    // 0x83836490
    const eastl::vector<int,eastl::allocator> &GetSponsorIds() const
    {
        return mSponsorsToLoad;
    }

    // 0x838364A0
    void SponsorReady()
    {
        mbSponsorReady = true;
        CheckLoadComplete();
    }

    // 0x83836480
    int GetNumBiosShown() const
    {
        return mNumBiosShown;
    }

    static void OnLoaded(int screenId, void *pObject);

protected:
    void OnLeaveState(FE::eSk8HUDNISState state);

    void OnEnterState(FE::eSk8HUDNISState state);

    void OpenScreen(FE::eSk8HUDNISState nisState, FE::eSk8FEScreenState screen);

    void CheckLoadComplete();

    void PreloadNISState(FE::eSk8HUDNISState nisState);

    void UnloadScreen(FE::eSk8FEScreenState screenState);

    void SetupNISOverlayPreload(int numOverlays);
};

} // namespace Sk8

#endif // BE_BESTATES_COMMON_BESTATE_NIS_H
