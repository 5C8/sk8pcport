// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::IMediaSaveBackEnd: shared code of the media save states (slot screen, thumbnails, saving to a slot).

#include "imediasavebackend.h"

#include "be/be_replay.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/beMemoryCard/dev/include/memcardphoto.hpp"
#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "main/hdcacheman.h"
#include "main/modules/gamemodule.h"
#include "net/NetUtil.h"

namespace Sk8 {

#line 16
// 0x838D08D0
void IMediaSaveBackEnd::OnEnterImpl()
{
    OpenScreen(FE::eSk8FEScreenState_MediaSaveSlotSelection, NULL);
    LoadMediaPictures();
}
// 0x838D0928
void IMediaSaveBackEnd::OnLeave()
{
    ResetSaveCountLimiter();
    BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
    replayBackEnd->FreePhotoBuffer();
    CloseScreen(false);
    OnLeaveImpl();
}
// 0x838D0998
void IMediaSaveBackEnd::LoadMediaPictures(BE::ProfileBackEnd::eBrowserMode mode)
{
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    int maxFiles = profileBackEnd->GetMaxBrowserFileCount(mode);
    eastl::string jpgPathName;

    FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
    fePic->Reset();

    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {
        for (int i = 1; i < maxFiles + 1; i++)
        {
            if (profileBackEnd->IsSlotFull(mode, i))
            {
                jpgPathName = profileBackEnd->GetBrowserFileName(mode, i);
                jpgPathName.append("THUMB.JPG");
                char mCacheFilePath[256];
                rw::core::stdc::Sprintf(mCacheFilePath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgPathName.c_str());

                fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyReplaysJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromFile(mCacheFilePath, 142.0f, 79.0f));
            }
            else
            {
                fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyReplaysJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromFile("data/fe/source/images/mediasave/MEDIASAVEEMPTY.JPG", 142.0f, 79.0f));
            }
        }
    }
    else
    {
        for (int i = 0; i < maxFiles; i++)
        {
            // No cache drive: every slot shows the empty image.
            fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyReplaysJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromFile("data/fe/source/images/mediasave/MEDIASAVEEMPTY.JPG", 142.0f, 79.0f));
        }
    }

    fePic->Setup(maxFiles);
}

// 0x838D0C88
void IMediaSaveBackEnd::SaveToSlot(int index, EA::Memcard::MemcardEntryState entryState)
{
    // Slot names are one-based.
    index++;

    // Online, tell the flow that a replay screen was entered.
    if (Net::IsInOnlineGame())
    {
        Flow::Manager &manager = SK8App->GetFlowMan();
        Flow::StateMessage *message = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_OnlineEnterReplay();
        manager.SendMessage(message);
    }

    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_Memcard_Start_Flow();
    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    msg->mEntryState = entryState;

    mGeneratedFilename.clear();

    switch (entryState)
    {
    case EA::Memcard::MEMCARD_PHOTO_SAVE:
        {
            msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActivePhoto();
            EA::Memcard::MemcardPhoto *photo = (EA::Memcard::MemcardPhoto *)msg->mMemcardFile;
            photo->SetOnCompleteOpenReplayPopup();
            mGeneratedFilename.sprintf("%s_%s_%d", EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActivePhoto()->GetSaveTypePrefix(), profileBackEnd->GetProfileName(), index);
        }
        break;

    case EA::Memcard::MEMCARD_REPLAY_SAVE:
        msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveReplay();
        mGeneratedFilename.sprintf("%s_%s_%d", EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveReplay()->GetSaveTypePrefix(), profileBackEnd->GetProfileName(), index);
        break;

    case EA::Memcard::MEMCARD_ONLINEPHOTO_SAVE:
        msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveOnlinePhoto();
        mGeneratedFilename.sprintf("%s_%s_%d", EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveOnlinePhoto()->GetSaveTypePrefix(), profileBackEnd->GetProfileName(), index);
        break;

    case EA::Memcard::MEMCARD_ONLINEFOOTAGE_SAVE:
        msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveOnlineFootage();
        mGeneratedFilename.sprintf("%s_%s_%d", EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveOnlineFootage()->GetSaveTypePrefix(), profileBackEnd->GetProfileName(), index);
        break;

    default:
        {
            // Anything else saves the active photo, as MEMCARD_PHOTO_SAVE does.
            msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActivePhoto();
            EA::Memcard::MemcardPhoto *photo = (EA::Memcard::MemcardPhoto *)msg->mMemcardFile;
            photo->SetOnCompleteOpenReplayPopup();
            mGeneratedFilename.sprintf("%s_%s_%d", EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActivePhoto()->GetSaveTypePrefix(), profileBackEnd->GetProfileName(), index);
        }
        break;
    }

    msg->mMemcardFile->SetFilename(mGeneratedFilename.c_str());
    manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
}


/// Next saves into the slot the replay state has selected, Previous pops the state and cancels; each
/// only while saves are left this visit.
/// \return Always false (input not consumed).
// 0x838D11B8
bool IMediaSaveBackEnd::ReceiveInputImpl(int ScreenId, int keycode, int controller)
{
    switch (keycode)
    {
    case FE::eAptInput_AptNext:
        {
            if (mMaxSaveOps > 0 && mCurrentSaveCount < mMaxSaveOps)
            {
                mCurrentSaveCount++;
                BackEndState_Replay *replay = (BackEndState_Replay *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay);
                SaveToSlot(replay->GetSaveMediaSlotSelected());
            }
        }
        break;

    case FE::eAptInput_AptPrevious:
        {
            if (mMaxSaveOps > 0 && mCurrentSaveCount < mMaxSaveOps)
            {
                mCurrentSaveCount++;
                TheBackEndStateManager::Instance().PopState();
                ExecuteCancel();
            }
        }
        break;
    }

    return false;
}

} // namespace Sk8
