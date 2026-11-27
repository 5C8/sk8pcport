// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_UnlockCoverage: the overlay that shows a newly unlocked magazine coverage.

#include "bestate_unlockcoverage.h"

#include "be/bestates/bestate_manager.h"
#include "be/bestates/skateshop/bestate_shopmagazines.h"
#include "challenge/progressionmanager.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgprogressactiondone.h"
#include "render/imageoperateman.h"
#include "render/jpeg.h"
#include "render/renderman.h"
#include "scaffold/singletons/thexallocator.h"
#include "sim/sim.h"
#include "xcore/impl/xallocator.h"

namespace Sk8 {

#line 8
// 0x838A7B78
BackEndState_UnlockCoverage::BackEndState_UnlockCoverage()
: mMomentIndex(0),
      mCoverageIndex(0),
      mPath(BE::eMapProgCategory_Hero),
      mDebug(false)
{
}
// 0x838A7BE8
void BackEndState_UnlockCoverage::OnEnter()
{
    const BE::ProfileBackEnd *profileBackEnd = static_cast<const BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
    if (!mDebug)
    {
        mPath = SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Instance().GetChallengePath(SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Instance().GetLastCompletedChallenge());
        mMomentIndex = mPath == BE::eMapProgCategory_Hero ? profileBackEnd->GetHeroCoverageIndex() - 1 : profileBackEnd->GetAntiHeroCoverageIndex() - 1; // newest on the path
        mCoverageIndex = mPath == BE::eMapProgCategory_Hero ? mMomentIndex + cProgressionManager::eCoverageMoment_Total : mMomentIndex; // anti-hero types first
    }

    OpenScreen(FE::eSk8FEScreenState_UnlockCoverageOverlay, NULL);
}
// 0x838A7CE8
void BackEndState_UnlockCoverage::OnIntroDone()
{
}
// 0x838A7CF0
void BackEndState_UnlockCoverage::OnLeave()
{
    CloseScreen(false);
    mDebug = false;
}
// 0x838A7D38
void BackEndState_UnlockCoverage::SetDebugMagazine(int mag)
{
    if (mag < cProgressionManager::eCoverageMoment_Total) // 0-6: hero moments, 7-13: anti-hero moments
    {
        mPath = BE::eMapProgCategory_Hero;
        mMomentIndex = mag;
    }
    else
    {
        mPath = BE::eMapProgCategory_AntiHero;
        mMomentIndex = mag - cProgressionManager::eCoverageMoment_Total;
    }

    mCoverageIndex = mPath == BE::eMapProgCategory_Hero ? mMomentIndex + cProgressionManager::eCoverageMoment_Total : mMomentIndex;
    mDebug = true;
}
// 0x838A7DD0
void BackEndState_UnlockCoverage::OnLoaded()
{
    BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));

    if (mMomentIndex < 0)
    {
        // No coverage unlocked.
        return;
    }
    // Decode the coverage photo the profile keeps, turn it into a texture and show it as the front-end
    // picture, cropped to the magazine cover's aspect.
    FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
    fePic->Reset();

    xcore::Allocator &allocator = TheXAllocator::Get().GetCoreAllocator(kMemCategory_BE);
    JPEG::tImageData imgData;
    assman::cAssetID assetID;

    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    BackEndState_ShopMagazines *be_ssm = static_cast<BackEndState_ShopMagazines *>(be.GetBackEndState(FE::eSk8HUDState_SkateShopMagazines));

    float width = 0.0f;
    float height = 0.0f;

    float pictureWidth = 640.0f;
    float pictureHeight = 360.0f;

    if (!mDebug)
    {
        bool bOKAY = JPEG::ReadJPEG(profileBackEnd->GetMagazineCoveragePhotoBuffer((BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES)mCoverageIndex), profileBackEnd->GetMagazineCoveragePhotoBufferSize((BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES)mCoverageIndex), imgData, allocator, true);
        XCORE_ASSERT(bOKAY);
        be_ssm->GetMagCoverWidthHeight((BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES)mCoverageIndex, width, height);
    }
    else // debug magazines show the SBM photo graffiti cover's photo
    {
        bool bOKAY = JPEG::ReadJPEG(profileBackEnd->GetMagazineCoveragePhotoBuffer(BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_PHOTOGRAFFITI), profileBackEnd->GetMagazineCoveragePhotoBufferSize(BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPE_SBM_PHOTOGRAFFITI), imgData, allocator, true);
        XCORE_ASSERT(bOKAY);
        be_ssm->GetMagCoverWidthHeight((BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES)mCoverageIndex, width, height);
    }

    bool bOk = Render::RenderMan::Get()->GetImageOperateMan()->GetTextureAssetFromJPEG(imgData, assetID, kMemCategory_FE);
    XCORE_ASSERT(bOk);
    // Width of the cover at the picture's height; the texture is cropped evenly left and right to it.
    float scaledWidth = (height / pictureHeight) * pictureWidth;


    rw::math::vpu::Vector2 uv0((1.0f - width / scaledWidth) * 0.5f, 0.0f);
    rw::math::vpu::Vector2 uv1(1.0f - (1.0f - width / scaledWidth) * 0.5f, 0.0f);
    rw::math::vpu::Vector2 uv2(1.0f - (1.0f - width / scaledWidth) * 0.5f, 1.0f);
    rw::math::vpu::Vector2 uv3((1.0f - width / scaledWidth) * 0.5f, 1.0f);


    fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyPhotosJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromAsset(assetID, pictureWidth, pictureHeight, uv0, uv1, uv2, uv3));

    // The texture asset holds its own copy of the pixels.
    delete[] imgData.data;

    fePic->Setup(1);
}

// 0x838A8238
void BackEndState_UnlockCoverage::OnOutroDone()
{

    FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
    fePic->Reset();

    cMsgProgressActionDone msgActionDone(cProgressionManager::eActionType_Screen);
    SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetBroadcaster().SendMsg(msgActionDone);
}
// 0x838A82A8
bool BackEndState_UnlockCoverage::ReceiveInput(int screenid, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptNext)
    {
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
    }

    return false;
}

} // namespace Sk8
