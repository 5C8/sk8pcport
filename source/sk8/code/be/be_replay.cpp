// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::BE::ReplayBackEnd (the replay editor module: replay and photo saving, movie rendering and
/// upload, photo capture) and Sk8::BE::ReplayEditingTimeline (the edited replay's keyframes).
#include "be_replay.h"

#include "netmemory.h"
#include "be_online.h"
#include "be_profile.h"
#include "be_unlockables.h"
#include "be/beMemoryCard/dev/include/fememcardinterface.hpp"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/beMemoryCard/dev/include/memcardphoto.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/common/bestate_popup.h"
#include "dataman/dataman.h"
#include "eathread/eathread_mutex.h"
#include "fe/fe.h"
#include "fe/movieencoder/movieencoder.hpp"
#include "generated/eventsys/messages/cmsgadvancetime.h"
#include "generated/eventsys/messages/cmsgenterencodertime.h"
#include "generated/eventsys/messages/cmsgentermanualtime.h"
#include "generated/eventsys/messages/cmsgfetimeline.h"
#include "generated/eventsys/messages/cmsgreceiveencodertimeline.h"
#include "generated/eventsys/messages/cmsgrenderingphotostoragecomplete.h"
#include "generated/eventsys/messages/cmsgreplayinmainguimode.h"
#include "generated/eventsys/messages/cmsgreplaysetcurrentframe.h"
#include "generated/eventsys/messages/cmsgreplaysetmanualtcinput.h"
#include "generated/eventsys/messages/cmsgreplaysetreplayselection.h"
#include "generated/eventsys/messages/cmsgreplaysetstartendframe.h"
#include "generated/eventsys/messages/cmsgreplaysetstate.h"
#include "generated/eventsys/messages/cmsgsetdsstwatermarking.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/hdcacheman.h"
#include "main/modules/gamemodule.h"
#include "main/simpres/datasysman.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "net/netuploadable.h"
#include "presentation/presentation.h"
#include "render/jpeg.h"
#include "render/postprocessor.h"
#include "render/renderman.h"
#include "renderengine/texturehelper.h"
#include "be/be_replay_defines.h"




static const float kVideoFPS = 30.0f;
namespace Sk8 {
namespace BE {

const char *kBaseFileName = "replayfmv";
sReplayEffectsTemplates ReplayBackEnd::gReplayEffectsTemplate[11] = { { "None", "None" }, { "Greyscale", "Greyscale" }, { "Sepia", "Sepia" }, { "Negative", "Negative" }, { "80s", "80s" }, { "Video", "Video" }, { "Experimental", "Experimental" }, { "Copper", "Copper" }, { "TBD1", "TBD1" }, { "TBD2", "TBD2" }, { "TBD3", "TBD3" } };














static cVarBoolRef kbSerializeCheck("FE", "kbSerializeCheck", "REPLAY - do serialcheck before save", true, NULL);
static cVarBoolRef kbSendTimelineToManual("FE", "kbSendTimelineToManual", "REPLAY - aa SEND MESSAGE TO MANUAL TC", true, NULL);

static cVarIntRef kVideoEncoderQuality("Movie", "kVideoEncoderQuality", "Video encoding quality factor (min quality for VP6).", 1000, 0, 10000, NULL);
static cVarIntRef kVideoEncoderDataRate("Movie", "kVideoEncoderDataRate", "Video encoding datarate in KB/s.", 175, 10, 1000, NULL);
static cVarEnumRef kVideoEncoderMovieType("Movie", "kVideoEncoderMovieType", "Video encoding movie type", 2, "AVI-JPEG, AVI-VP6, AVI-VP6-Flipped, FLV-VP6", NULL);

enum
{
    kVideoFrameStride = 2,              ///< Replay frames per encoded movie frame (the encoder grabs every second frame).
    kCompressionBufferSize = 0x100000,  ///< Movie encoder compression buffer (1 MB).
    kSerializeCheckBufferSize = 0x10000, ///< Buffer the save check serializes the replay into, one chunk at a time.
    kPhotoBitsPerPixel = 32,            ///< The down-sampled screen texture is 32-bit.
    kCoverJPEGMaxSize = 76800,          ///< Magazine cover JPEG buffer; quality drops until the photo fits.
    kCoverJPEGStartQuality = 75,        ///< First JPEG quality tried for a magazine cover.
    kCoverJPEGQualityStep = 10          ///< Quality decrement per retry.
};

/// Localized string ids of the render and upload popups.
enum
{
    kLocIdRenderProgress = 0xF967D21C,  ///< Rendering the movie: percent done.
    kLocIdUploadProgress = 0x547B47DC,  ///< Uploading: percent done (also shown at 100 when rendering finished).
    kReplayLocIdFindingServers = 0x0EDF0A76   ///< Upload popup: looking for an upload server.
};

/// Button of the exit and photo upload popups.
enum { kPopupButtonNo = 0, kPopupButtonYes = 1 };








// 0x83876D50
ReplayBackEnd::ReplayBackEnd()
: IBackEndModule(BE_MODULE_REPLAY), mIsInReplay(false), mbExtrasOpen(false), mMovieEncoder(NULL),
  mStartFrame(-1), mEndFrame(-1), mThumbnailFrame(-1), mTookThumbnail(false), mInitialStartFrame(-1),
  mPopupID(-1), mTakePhoto(false), mReplaySaveThumbnail(false), mTakenPhotoImage(),
  mTakenPhotoBufferSize(0xFFFFFFFF), mSlotSelected(0), mOpenRTWPopup(false),
  mCloseReplayPopupResult(false), mTimeControllerStart(-1), mTimeControllerEnd(-1),
  mMemCheckPassed(true), mStoreMagazinePhoto(false), mImageBuffer(), mMutex(NULL, true),
  mReplayTimeline(), mIsMainGUIEnabled(false), mPhotoBuffer(NULL)
{
}
// 0x83876EC8
/// Builds the movie cache file path (without extension) on the cache drive, when there is one.
void ReplayBackEnd::Init()
{
    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {
        rw::core::stdc::Sprintf(mCacheFilePath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), kBaseFileName);
    }
}

// 0x83876F50
void ReplayBackEnd::RenderUpdate()
{
    EA::Thread::AutoMutex lock(mMutex);

    if (mMovieEncoder != NULL)
    {
        bool bGrabThumbnail = false;
        if (!mTookThumbnail)
        {
            bGrabThumbnail = mStartFrame >= mThumbnailFrame;
        }

        if (mMovieEncoder->GrabFrame(bGrabThumbnail))
        {
            mTookThumbnail = mTookThumbnail || bGrabThumbnail;
            // Encoding a movie: one grabbed frame per kVideoFrameStride replay frames; the first
            // frame at or past the thumbnail frame is also the thumbnail.
            mStartFrame += kVideoFrameStride;


            cMsgAdvanceTime msg;
            SK8App->GetPresThreadBroadcaster().SendMsg(msg);
        }

        if (mStartFrame > mEndFrame)
        {
            mRenderReplayFinished = true;

            // Back to manual time control on the range the editor had before encoding.
            cMsgEnterManualTime msg;
            SK8App->GetPresThreadBroadcaster().SendMsg(msg);

            cMsgReplaySetStartEndFrame startendmsg(mPreEncoderStart, mPreEncoderEnd);
            SK8App->GetPresThreadBroadcaster().SendMsg(startendmsg);

            cMsgReplaySetCurrentFrame currentmsg(mPreEncoderEnd);
            SK8App->GetPresThreadBroadcaster().SendMsg(currentmsg);

            mReplayTimeline.SendTimelineToPresentation();


            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage_UploadFile *upload = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_UploadFile();
            char thumbName[256];
            char movieName[256];
            rw::core::stdc::Snprintf(thumbName, sizeof(thumbName), "%s.JPG", mCacheFilePath);


            rw::core::stdc::Snprintf(movieName, sizeof(movieName), "%s.%s", mCacheFilePath, mMovieEncoder->GetMovieFileExtension());

            upload->mUploadable = new ("MovieFileUpload") Net::FileUploadable(movieName, thumbName, Net::CT_Video, mSlotSelected);
            mOpenRTWPopup = true;
            manager.SendMessage(upload);






            mMovieEncoder->StopEncoding();
            delete mMovieEncoder; mMovieEncoder = NULL;
        }
    }

    else if (mReplaySaveThumbnail || mTakePhoto)
    {
        if (mMemCheckPassed)
        {
            mTakePhoto = false;
            // A photo or a replay save thumbnail was requested: copy the down-sampled screen into
            // the photo buffer, then store it as a magazine cover or open the photo/replay save state.

            int texWidth;
            int texHeight;
            int viewWidth;
            int viewHeight;





            Render::RenderMan::Get()->GetPostFX().GetDownSampledScreenTextureSize(&texWidth, &texHeight, &viewWidth, &viewHeight, NULL);
            renderengine::TextureHelper *dsst = static_cast<renderengine::TextureHelper *>(Render::RenderMan::Get()->GetPostFX().GetDownSampledScreenTexture());



            FreePhotoBuffer();

            mTakenPhotoBufferSize = dsst->GetLinearBufferSize(0);


            XCORE_PRINT("FE", "$$ QA - PHOTOSAVE ALLOCATION: UNCOMPRESSED PhotoSize is %dKb\n", mTakenPhotoBufferSize / 1024);

            EA::Allocator::ICoreAllocator &coreAllocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_BE);
            mPhotoBuffer = static_cast<char *>(coreAllocator.Alloc(mTakenPhotoBufferSize, "TextureBuffer", 0, 16, 0));
            XCORE_ASSERT_MSG(mPhotoBuffer != NULL, "This buffer should not be null or we are way out of memory!");


            bool imageCaptureSuceeded = true;
            if (!dsst->Extract(mPhotoBuffer, mTakenPhotoBufferSize, 0, 0))
            {
                imageCaptureSuceeded = false;
                XCORE_ASSERT_MSG(false, "Error: Extracting pixel data!\n");
            }

            if (mStoreMagazinePhoto)
            {
                mStoreMagazinePhoto = false;

                int bpp = kPhotoBitsPerPixel;
                int rowpitch = texWidth * (bpp >> 3);

                mTakenPhotoImage.width = texWidth;
                mTakenPhotoImage.height = texHeight;
                mTakenPhotoImage.rowpitch = rowpitch;
                mTakenPhotoImage.bpp = bpp;
                mTakenPhotoImage.data = mPhotoBuffer;

                mStartFrame = mTimeControllerStart;
                mEndFrame = mTimeControllerEnd;


                StorePhotoCoverageTexture();
            }
            else if (imageCaptureSuceeded)
            {

                int bpp = kPhotoBitsPerPixel;
                int rowpitch = texWidth * (bpp >> 3);

                mTakenPhotoImage.width = texWidth;
                mTakenPhotoImage.height = texHeight;
                mTakenPhotoImage.rowpitch = rowpitch;
                mTakenPhotoImage.bpp = bpp;
                mTakenPhotoImage.data = mPhotoBuffer;

                mStartFrame = mTimeControllerStart;
                mEndFrame = mTimeControllerEnd;

                bool showVirtualKeyboard = true; // both branches clear it
                if (mReplaySaveThumbnail)
                {
                    mReplaySaveThumbnail = false;

                    showVirtualKeyboard = false;
                    sBEStateInfo beInfo;
                    beInfo.mbKeepPrevious = true;
                    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_ReplaySave, beInfo);

                }
                else
                {

                    showVirtualKeyboard = false;
                    sBEStateInfo beInfo;
                    beInfo.mbKeepPrevious = true;
                    SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_PhotoSave, beInfo);
                }
            }
        }



        cMsgSetDSSTWaterMarking msg(true);
        Presentation *presentation = Presentation::Get();
        if (presentation != NULL)
        {
            presentation->GetBroadcaster().SendMsg(msg);
        }
    }
}
// 0x838776D8
/// Select callback of the replay save warning popup: nothing to do.
void ReplayBackEnd::ReplaySaveWarningPopupCallback(int screenId, int buttonIndex, void *pObject)
{
}

// 0x838776E8
/// The thumbnail frame of a range: its middle frame (at most endFrame).
int ReplayBackEnd::CalcThumbnailFrame(int startFrame, int endFrame)
{
    return eastl::min_alt(startFrame + (endFrame - startFrame) / 2, endFrame);
}

// 0x83877740
void ReplayBackEnd::SaveReplay(int startFrame, int endFrame)
{
    // Check that the range fits the replay save file (serialized chunk by chunk, kbSerializeCheck).
    bool mMemCheckPassed = true;
    // If it fits, RenderUpdate takes the thumbnail at the middle frame and opens the replay save
    // state; otherwise the not enough memory popup opens.
    EA::Allocator::ICoreAllocator &coreAllocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_FE);
    int filesize = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveReplay()->GetSaveSize();
    const int OUT_DATASIZE = kSerializeCheckBufferSize;
    char *serializeBuffer = static_cast<char *>(coreAllocator.Alloc(OUT_DATASIZE, "ReplaySaveCheck", 0, 16, 0));


    int serializedsize = 0;
    int lastserializedsize = -1;

    eastl::vector<eastl::pair<int, void *>, eastl::allocator> OutputData;
    DataSystem::Serialization::Serializer outser(SK8App->GetDataSysMan().GetDataMan(), startFrame, endFrame);


    char *outData = serializeBuffer;




    if (kbSerializeCheck)
    {
        while (lastserializedsize != 0 && mMemCheckPassed)
        {
            if (lastserializedsize == -1) lastserializedsize = 0;
            int outDataSize = OUT_DATASIZE;

            serializedsize += lastserializedsize;
            if (serializedsize >= filesize)
            {
                mMemCheckPassed = false;
            }
            else
            {
                lastserializedsize = outser.Serialize(outData, outDataSize);
                if (lastserializedsize > 0)
                {
                    OutputData.push_back(eastl::pair<int, void *>(lastserializedsize, outData));
                }
            }
        }
    }



    coreAllocator.Free(serializeBuffer, filesize);



    if (!mMemCheckPassed)
    {

        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        fe.OpenPopup(FE::eSk8FEPopup_Replay_NotEnoughMemory);
    }
    else
    {
        mReplaySaveThumbnail = true;


        mThumbnailFrame = CalcThumbnailFrame(startFrame, endFrame);
        mStartFrame = mThumbnailFrame;
        mInitialStartFrame = mThumbnailFrame;
        mEndFrame = mThumbnailFrame;

        mTimeControllerStart = startFrame;
        mTimeControllerEnd = endFrame;
    }
}
// 0x83877A08
/// Starts rendering a range to a movie on the cache drive (uploaded to slot) with a progress popup.
void ReplayBackEnd::RenderToWeb(int startFrame, int endFrame, int slot)
{
    XCORE_ASSERT(mMovieEncoder == NULL);

    EA::Thread::AutoMutex lock(mMutex);

    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {
        mSlotSelected = slot;
        mRenderReplayFinished = false;
        mPopupID = -1;




        mMovieEncoder = new (kMemCategory_BE, "BE::MovieEncoder", 0) MovieEncoder();
        MovieEncoder::Settings settings;
        settings.mMovieType = (MovieEncoder::EMovieType)(int)kVideoEncoderMovieType;
        settings.mCompressionBufferSize = kCompressionBufferSize;
        settings.mQuality = kVideoEncoderQuality;
        settings.mKBytesPerSecond = kVideoEncoderDataRate;
        settings.mFramesPerSecond = kVideoFPS;
        rw::core::stdc::Snprintf(settings.mFilename, sizeof(settings.mFilename), "%s.%s", mCacheFilePath, mMovieEncoder->GetMovieFileExtension());
        mMovieEncoder->StartEncoding(settings);






        mStartFrame = startFrame;
        mInitialStartFrame = startFrame;
        mEndFrame = endFrame;
        mThumbnailFrame = CalcThumbnailFrame(startFrame, endFrame);
        mTookThumbnail = false;

        mPreEncoderStart = mStartFrame;
        mPreEncoderEnd = mEndFrame;
        cMsgEnterEncoderTime msg(mStartFrame, mEndFrame, kVideoFrameStride);
        SK8App->GetPresThreadBroadcaster().SendMsg(msg);

        mReplayTimeline.SendTimelineToMovieEncoder();

        char formattedName[512];
        unsigned int length;

        unsigned int loc_id = kLocIdRenderProgress;

        EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
        length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, 0);

        XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        mPopupID = fe.OpenPopup(FE::eSk8FEPopup_Replay_UploadMessage, formattedName, CancelRenderUploadPopup, SetRenderToWebPercentDialogue);
    }
}
// 0x83877CF0
void ReplayBackEnd::TakePhoto(int currentFrame, bool magazinePhoto, UnlockablesBackEnd::eUNLOCK_COVERAGETYPES covergaeType)
{
    EA::Thread::AutoMutex lock(mMutex);

    mStoreMagazinePhoto = magazinePhoto;
    mCoverageType = covergaeType;

    // RenderUpdate takes the photo of currentFrame; a magazine photo also unlocks its coverage.

    if (mStoreMagazinePhoto)
    {
        UnlockablesBackEnd *unlockBackEnd = (UnlockablesBackEnd *)BackEndManager::GetInterface(BE_MODULE_UNLOCKABLES);
        unlockBackEnd->Unlock(UnlockablesBackEnd::eUNLOCK_COVERAGE, mCoverageType);
    }

    mTakePhoto = true;

    mRenderReplayFinished = false;
    mPopupID = -1;

    mStartFrame = currentFrame;
    mInitialStartFrame = currentFrame;
    mEndFrame = currentFrame;
    mThumbnailFrame = currentFrame;

    mStartFrame = mEndFrame = mThumbnailFrame;
}
// 0x83877DF0
void ReplayBackEnd::CancelRenderUploadPopup(int screenId, int buttonIndex, void *pObject)
{
    ReplayBackEnd *replayBackEnd = (ReplayBackEnd *)BackEndManager::GetInterface(BE_MODULE_REPLAY);

    // Cancel button of the render/upload popup: cancels the rendering in progress, or the upload.

    if (!replayBackEnd->GetRenderReplayFinished())
    {
        replayBackEnd->CancelMovieRendering();

        BackEndState_Replay *replay = (BackEndState_Replay *)SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_Replay);
        replay->ShowEncodingCancelledPopup();
    }
    else
    {

        Flow::StateMessage *cancel = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_CancelUpload();
        SK8App->GetFlowMan().SendMessage(cancel);
    }
}
// 0x83877EE8
void ReplayBackEnd::ClosePopup()
{
    if (mPopupID != -1)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        fe.ClosePopup(mPopupID);
        mPopupID = -1;
    }
}
// 0x83877F40
void ReplayBackEnd::CancelMovieRendering()
{
    EA::Thread::AutoMutex lock(mMutex);
    if (mMovieEncoder != NULL)
    {
        mMovieEncoder->StopEncoding();
    }
    // Back to manual time control on the range the editor had before encoding.
    delete mMovieEncoder; mMovieEncoder = NULL;

    cMsgEnterManualTime msg;
    SK8App->GetPresThreadBroadcaster().SendMsg(msg);

    cMsgReplaySetStartEndFrame startendmsg(mPreEncoderStart, mPreEncoderEnd);
    SK8App->GetPresThreadBroadcaster().SendMsg(startendmsg);

    cMsgReplaySetCurrentFrame currentmsg(mPreEncoderEnd);
    SK8App->GetPresThreadBroadcaster().SendMsg(currentmsg);

    mReplayTimeline.SendTimelineToPresentation();
}
// 0x838780A0
void ReplayBackEnd::SetRenderToWebPercentDialogue(int screenId, int buttonIndex, void *pObject)
{
    char formattedName[512];
    unsigned int length;
    unsigned int loc_id;
    int percent = -1;
    // Update callback of the render popup: rendering percentage; closes the popup once done.
    ReplayBackEnd *replayBackEnd = (ReplayBackEnd *)BackEndManager::GetInterface(BE_MODULE_REPLAY);

    if (!replayBackEnd->GetRenderReplayFinished())
    {
        loc_id = kLocIdRenderProgress;
        int frameDelta = replayBackEnd->GetEndReplayFrame() - replayBackEnd->GetInitialStartReplayFrame();
        int currentPosition = replayBackEnd->GetStartReplayFrame() - replayBackEnd->GetInitialStartReplayFrame();

        if (frameDelta != 0)
        {
            float decimalPercent = (float)currentPosition / (float)frameDelta;
            percent = (int)(decimalPercent * 100.0f);
        }
    }
    else
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        fe.ClosePopup(screenId);

        ReplayBackEnd *replayBackEnd = (ReplayBackEnd *)BackEndManager::GetInterface(BE_MODULE_REPLAY);
        replayBackEnd->SetPopupID(-1);

        loc_id = kLocIdUploadProgress;
        percent = 100;
    }

    XCORE_ASSERT_MSG(percent >= 0 && percent <= 100, "Percent should always be from 0 - 100");


    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, percent);

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.GetActivePopup()->SetDescription(formattedName);
    fe.GetActivePopup()->Refresh();

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");
}
// 0x838782E0
void ReplayBackEnd::SetUploadToWebPercentDialogue(int screenId, int buttonIndex, void *pObject)
{
    OnlineBackEnd *onlineBE = (OnlineBackEnd *)BackEndManager::GetInterface(BE_MODULE_ONLINE);
    onlineBE->SetUploadPopupText(kLocIdUploadProgress);
}
// 0x83878328
void ReplayBackEnd::StaticSetDialogueReplayOpenType(Sk8::BackEndState_Replay::eReplayType state)
{
    ReplayBackEnd *replayBackEnd = (ReplayBackEnd *)BackEndManager::GetInterface(BE_MODULE_REPLAY);
    replayBackEnd->SetDialogueReplayOpenType(state);
}
// 0x83878360
Sk8::BackEndState_Replay::eReplayType ReplayBackEnd::StaticGetDialogueReplayOpenType() {
    ReplayBackEnd *replayBackEnd = (ReplayBackEnd *)BackEndManager::GetInterface(BE_MODULE_REPLAY);
    return replayBackEnd->GetDialogueReplayOpenType();
}
// 0x83878390
void ReplayBackEnd::OpenRTWPopup()
{
    if (mOpenRTWPopup)
    {

        mOpenRTWPopup = false;

        char formattedName[512];
        unsigned int length;
        unsigned int loc_id = kReplayLocIdFindingServers;
        EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
        length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id, 0);

        XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        int PopupID = fe.OpenPopup(FE::eSk8FEPopup_Replay_UploadMessage, formattedName, CancelRenderUploadPopup, SetUploadToWebPercentDialogue);
        SetPopupID(PopupID);
    }
}

// 0x83878468
void ReplayBackEnd::OpenExitReplayConfirmation()
{

    cMsgReplaySetState stopmsg(ManualTimeController::kManualTimeControlState_Stop);
    SK8App->GetPresThreadBroadcaster().SendMsg(stopmsg);


    cMsgReplaySetManualTCInput msg(false);
    Presentation::Get()->GetBroadcaster().SendMsg(msg);

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.OpenPopup(FE::eSk8FEPopup_Replay_ExitConfirmation, this, ExitReplayConfirmationCallback);
}
// 0x83878510
void ReplayBackEnd::ExitReplayConfirmationCallback(int screenId, int buttonIndex, void *pObject)
{

    cMsgReplaySetManualTCInput msg(true);
    Presentation::Get()->GetBroadcaster().SendMsg(msg);

    switch (buttonIndex)
    {
        case kPopupButtonNo:
        {

            break;
        }
        default:
        {
            ReplayBackEnd *mThis = (ReplayBackEnd *)pObject;
            mThis->SetCloseReplayPopupResult(true);
        }
    }
}
// 0x83878598
/// Saves the taken photo to the memory card as "<type prefix>_<profile name>_<buffer>".
void ReplayBackEnd::SavePhotoFile(const char *buffer)
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_Memcard_Start_Flow();
    msg->mEntryState = EA::Memcard::MEMCARD_PHOTO_SAVE;
    msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActivePhoto();
    EA::Memcard::MemcardPhoto *photo = static_cast<EA::Memcard::MemcardPhoto *>(msg->mMemcardFile);
    photo->SetOnCompleteOpenReplayPopup();


    ProfileBackEnd *profileBackEnd = (ProfileBackEnd *)BackEndManager::GetInterface(BE_MODULE_PROFILE);
    rw::core::stdc::Snprintf(mValue, sizeof(mValue), "%s_%s_%s", EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActivePhoto()->GetSaveTypePrefix(), profileBackEnd->GetProfileName(), buffer);
    msg->mMemcardFile->SetFilename(mValue);
    manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
}
// 0x83878730
void ReplayBackEnd::SaveReplayFile(const char *buffer)
{

    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_Memcard_Start_Flow();
    msg->mEntryState = EA::Memcard::MEMCARD_REPLAY_SAVE;
    msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveReplay();


    ProfileBackEnd *profileBackEnd = (ProfileBackEnd *)BackEndManager::GetInterface(BE_MODULE_PROFILE);
    rw::core::stdc::Snprintf(mValue, sizeof(mValue), "%s_%s_%s", EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveReplay()->GetSaveTypePrefix(), profileBackEnd->GetProfileName(), buffer);
    msg->mMemcardFile->SetFilename(mValue);
    manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
}
// 0x838788B8
void ReplayBackEnd::PhotoKeyboardCallback(int screenId, const char *buffer)
{
    ReplayBackEnd *replayBackEnd = (ReplayBackEnd *)BackEndManager::GetInterface(BE_MODULE_REPLAY);
    replayBackEnd->SavePhotoFile(buffer);
}
// 0x838788F8
void ReplayBackEnd::ReplayKeyboardCallback(int screenId, const char *buffer)
{
    ReplayBackEnd *replayBackEnd = (ReplayBackEnd *)BackEndManager::GetInterface(BE_MODULE_REPLAY);
    replayBackEnd->SaveReplayFile(buffer);
}
// 0x83878938
void ReplayBackEnd::StorePhotoCoverageTexture()
{
    ProfileBackEnd *profileBackEnd = (ProfileBackEnd *)BackEndManager::GetInterface(BE_MODULE_PROFILE);

    EA::Allocator::ICoreAllocator &allocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_BE);

    mImageBuffer.size = kCoverJPEGMaxSize;
    mImageBuffer.buffer = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_BE).Alloc(mImageBuffer.size, "BE::MagazineCover", 0);

    bool writeFailed = true;
    bool bOK = true;
    for (int quality = kCoverJPEGStartQuality; quality > 0 && writeFailed; quality -= kCoverJPEGQualityStep)
    {
        bOK = JPEG::WriteJPEG(mTakenPhotoImage, allocator, quality, mImageBuffer, false);

        if (mImageBuffer.size < kCoverJPEGMaxSize)
        {
            writeFailed = false;
        }
    }
    XCORE_ASSERT(bOK);

    profileBackEnd->ProfileStorePhotoCoverageTexture(&mImageBuffer, mCoverageType);

    allocator.Free(mImageBuffer.buffer, 0);

    cMsgRenderingPhotoStorageComplete msg(true);
    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetBroadcaster().SendMsg(msg);
}
// 0x83878B08
void ReplayBackEnd::SetTimeControllerInput(bool inputEnabled)
{
    cMsgReplaySetManualTCInput msg(inputEnabled);
    Presentation::Get()->GetBroadcaster().SendMsg(msg);
}
// 0x83878B60
void ReplayBackEnd::SetCamSelectionMode(bool modeEnabled, int value, eSk8_REPLAYEFFECT_TYPES effect)
{
    cMsgReplaySetReplaySelection msg(effect, value, modeEnabled);
    Presentation::Get()->GetBroadcaster().SendMsg(msg);
}
// 0x83878BC8
void ReplayBackEnd::PhotoUploadSelectionCallback(int screenid, int buttonIndex, void *pObject)
{
    switch (buttonIndex)
    {
        case kPopupButtonYes:
        {

            BackEndState_Replay *replay = (BackEndState_Replay *)SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_Replay);
            replay->SetupPhotoToWeb();
        }
    }
}




// 0x83878C20
void ReplayBackEnd::SendMainGUIEnabled(bool enabled)
{
    cMsgReplayInMainGUIMode msg(enabled);
    Presentation::Get()->GetBroadcaster().SendMsg(msg);
    mIsMainGUIEnabled = enabled;
}
// 0x83878C80
void ReplayBackEnd::FreePhotoBuffer()
{
    EA::Allocator::ICoreAllocator &coreAllocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_BE);
    if (mPhotoBuffer != NULL)
    {
        coreAllocator.Free(mPhotoBuffer, mTakenPhotoBufferSize);
        mPhotoBuffer = NULL;
        mTakenPhotoBufferSize = 0;
    }
}
// 0x83878D18
bool ReplayBackEnd::IsReadyForPhotoSave() const
{
    if (mPhotoBuffer == NULL)
    {
        return SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetState() != FE::eSk8HUDState_PhotoSave;
    }
    return false;
}




// 0x83878D70
ReplayEditingTimeline::ReplayEditingTimeline()
{
    Init();
}
// 0x83878DD0
void ReplayEditingTimeline::Init()
{
    mTimelineLoaded = false;
    Reset();
}
// 0x83878E18
void ReplayEditingTimeline::Reset()
{
    for (eastl::list<tReplayKeyframe *, eastl::allocator>::iterator itr = mReplayKeyframeList.begin(); itr != mReplayKeyframeList.end(); )
    {
        tReplayKeyframe *element = *itr;
        itr = mReplayKeyframeList.erase(itr);
        delete element;
    }
}
// 0x83878EC8
bool ReplayEditingTimeline::AddKeyframe(int frame, const char *aptName)
{
    if ((int)mReplayKeyframeList.size() < kNumTimelineKeyframes)
    {
        tReplayKeyframe *keyframe = NULL;
        keyframe = new (kMemCategory_FE, "ReplayKeyframe", 1) tReplayKeyframe();

        keyframe->Default();
        keyframe->keyframe.mFrame = frame;

        rw::core::stdc::StringCopy(keyframe->AptInstanceName, aptName);

        eastl::list<tReplayKeyframe *, eastl::allocator>::iterator itr = GetNearestKeyframeItr(frame);


        if (mReplayKeyframeList.begin() != mReplayKeyframeList.end())
        {
            int nearestKeyframeFrame = (*itr)->keyframe.mFrame;
            int nextFrame = GetNextKeyframeFrame(frame);
            if (frame - nearestKeyframeFrame < kMinProximityMarkerCreation)
            {
                return false;
            }
            if (nextFrame - frame < kMinProximityMarkerCreation && nextFrame != -1)
            {
                return false;
            }
        }

        if (itr == mReplayKeyframeList.begin() && mReplayKeyframeList.begin() == mReplayKeyframeList.end())
            mReplayKeyframeList.push_back(keyframe);
        else if (itr != mReplayKeyframeList.end())
            mReplayKeyframeList.insert(++itr, keyframe);


        SendTimelineToPresentation();

        return true;
    }
    else
    {
        return false;
    }
}
// 0x83879170
bool ReplayEditingTimeline::DeleteNearestKeyframe(int frame)
{
    eastl::list<tReplayKeyframe *, eastl::allocator>::iterator itr = GetNearestKeyframeItr(frame);
    if (itr != mReplayKeyframeList.begin())
    {
        tReplayKeyframe *element = *itr;
        itr = mReplayKeyframeList.erase(itr);
        delete element;


        SendTimelineToPresentation();

        return true;
    }
    else
    {

        return false;
    }
}
// 0x83879258
void ReplayEditingTimeline::SetNearestKeyframe(int frame, eSk8_REPLAYMODIFIER_CAMERA camera, int effect, int speed)
{
    tReplayKeyframe *keyFrame = GetNearestKeyframe(frame);
    keyFrame->keyframe.mCamera = camera;
    keyFrame->keyframe.mEffect = effect;
    keyFrame->keyframe.mSpeed = speed;


    SendTimelineToPresentation();
}
// 0x838792E8
tReplayKeyframe *ReplayEditingTimeline::GetNearestKeyframe(int frame)
{
    return *GetNearestKeyframeItr(frame);
}
// 0x83879338
tReplayKeyframe *ReplayEditingTimeline::GetNextKeyframe(int frame, bool &end)
{
    eastl::list<tReplayKeyframe *, eastl::allocator>::iterator itr = GetNearestKeyframeItr(frame);
    ++itr;

    if (itr == mReplayKeyframeList.end())
        end = true;

    return *itr;
}
// 0x838793C8
int ReplayEditingTimeline::GetNextKeyframeFrame(int frame)
{
    eastl::list<tReplayKeyframe *, eastl::allocator>::iterator itr = GetNearestKeyframeItr(frame);
    ++itr;
    if (itr != mReplayKeyframeList.end())
        return (*itr)->keyframe.mFrame;
    else
        return -1;
}
// 0x83879458
int ReplayEditingTimeline::GetPrevKeyframeFrame(int frame)
{
    eastl::list<tReplayKeyframe *, eastl::allocator>::iterator itr = GetNearestKeyframeItr(frame);
    if (itr == mReplayKeyframeList.begin())
        return (*itr)->keyframe.mFrame;

    eastl::list<tReplayKeyframe *, eastl::allocator>::iterator prevItr = mReplayKeyframeList.begin();
    eastl::list<tReplayKeyframe *, eastl::allocator>::iterator prevItrNext = prevItr;
    for (prevItrNext++; prevItrNext != itr; prevItrNext++)
    {


        prevItr = prevItrNext;
    }

    return (*prevItr)->keyframe.mFrame;
}
// 0x83879550
int ReplayEditingTimeline::GetBeginKeyframeFrame()
{
    if (mReplayKeyframeList.begin() == mReplayKeyframeList.end())
    {
        XCORE_ASSERT(xFAIL);
    }

    eastl::list<tReplayKeyframe *, eastl::allocator>::iterator itr = mReplayKeyframeList.begin();
    return (*itr)->keyframe.mFrame;
}
// 0x838795F0
eastl::list<tReplayKeyframe *, eastl::allocator>::iterator ReplayEditingTimeline::GetNearestKeyframeItr(int frame)
{
    eastl::list<tReplayKeyframe *, eastl::allocator>::iterator itr = mReplayKeyframeList.begin();
    eastl::list<tReplayKeyframe *, eastl::allocator>::iterator nextItr = itr;

    for (; nextItr != mReplayKeyframeList.end(); ++nextItr)
    {
        if ((*nextItr)->keyframe.mFrame > frame)
        {
            return itr;

            break; // unreachable, but the binary has its jump
        }
        itr = nextItr;
    }


    return itr;
}
// 0x838796B8
void ReplayEditingTimeline::PrintReplayEditingTimelineList()
{
    XCORE_PRINT("FE", "Size is %d\n", mReplayKeyframeList.size());
    for (eastl::list<tReplayKeyframe *, eastl::allocator>::iterator itr = mReplayKeyframeList.begin(); itr != mReplayKeyframeList.end(); itr++)
    {
        XCORE_PRINT("FE", "NODE:\n\tFRAME: %d\n\tCAMERA: %d\n\tEFFECT: %d\n\tSPEED: %d\n\tNAME: %s\n\n", (*itr)->keyframe.mFrame, (*itr)->keyframe.mCamera, (*itr)->keyframe.mEffect, (*itr)->keyframe.mSpeed, (*itr)->AptInstanceName);
    }
}
// 0x838797F0
void ReplayEditingTimeline::SendTimelineToPresentation()
{
    tBasicKeyframes *mBasicKeyframes = new (kMemCategory_FE, "BasicReplayKeyframes", 1) tBasicKeyframes();

    GetBasicKeyframesForSending(mBasicKeyframes);

    if (kbSendTimelineToManual)
    {
        cMsgFETimeline msg(mBasicKeyframes);
        Presentation::Get()->GetBroadcaster().SendMsg(msg);
    }
}
// 0x838798C8
void ReplayEditingTimeline::SendTimelineToMovieEncoder()
{
    tBasicKeyframes *mBasicKeyframes = new (kMemCategory_FE, "BasicReplayKeyframes", 1) tBasicKeyframes();

    GetBasicKeyframesForSending(mBasicKeyframes);

    cMsgReceiveEncoderTimeline msg(mBasicKeyframes);
    Presentation::Get()->GetBroadcaster().SendMsg(msg);
}
// 0x83879988
void ReplayEditingTimeline::GetBasicKeyframesForSending(tBasicKeyframes *basicKeyframes)
{
    eastl::list<tReplayKeyframe *, eastl::allocator>::iterator itr = mReplayKeyframeList.begin();
    for (int index = 0; index < kNumTimelineKeyframes; index++)
    {
        if (itr != mReplayKeyframeList.end())
        {
            basicKeyframes->keyframes[index].mFrame = (*itr)->keyframe.mFrame;
            basicKeyframes->keyframes[index].mCamera = (*itr)->keyframe.mCamera;
            basicKeyframes->keyframes[index].mEffect = (*itr)->keyframe.mEffect;
            basicKeyframes->keyframes[index].mSpeed = (*itr)->keyframe.mSpeed;
            itr++;
        }
        else
        {
            basicKeyframes->keyframes[index].mFrame = -1;
        }
    }
}
// 0x83879AC0
/// Copies the keyframes of the mStartFrame..mEndFrame range (entry 0: the last one before the start).
void ReplayEditingTimeline::GetBasicKeyframes(tBasicKeyframes &basicKeyframes)
{
    int index = 0;
    eastl::list<tReplayKeyframe *, eastl::allocator>::iterator itr = mReplayKeyframeList.begin();
    bool startMissed;
    // The keyframes before mStartFrame: the last one becomes entry 0.
    for (startMissed = false; itr != mReplayKeyframeList.end() && (*itr)->keyframe.mFrame < mStartFrame; itr++)
    {

        basicKeyframes.keyframes[0].mFrame = (*itr)->keyframe.mFrame;
        basicKeyframes.keyframes[0].mCamera = (*itr)->keyframe.mCamera;
        basicKeyframes.keyframes[0].mEffect = (*itr)->keyframe.mEffect;
        basicKeyframes.keyframes[0].mSpeed = (*itr)->keyframe.mSpeed;
        startMissed = true;
    }

    if (startMissed)
        // entry 0 holds the keyframe in effect at mStartFrame
        index = 1;
    for (; index < kNumTimelineKeyframes; index++)
    {


        if (itr != mReplayKeyframeList.end())
        {
            if ((*itr)->keyframe.mFrame < mEndFrame)
            {
                basicKeyframes.keyframes[index].mFrame = (*itr)->keyframe.mFrame;
                basicKeyframes.keyframes[index].mCamera = (*itr)->keyframe.mCamera;
                basicKeyframes.keyframes[index].mEffect = (*itr)->keyframe.mEffect;
                basicKeyframes.keyframes[index].mSpeed = (*itr)->keyframe.mSpeed;
                itr++;
            }
            else
            {
                basicKeyframes.keyframes[index].mFrame = -1;
                itr++;
            }
        }
        else
        {
            basicKeyframes.keyframes[index].mFrame = -1;
        }
    }
}
// 0x83879D28
void ReplayEditingTimeline::LoadNewTimeline(tBasicKeyframes newTimeline)
{
    Reset();

    bool endReached = false;
    for (int i = 0; i < kNumTimelineKeyframes && !endReached; i++)
    {

        if (newTimeline.keyframes[i].mFrame < 0)
            endReached = true;
        else
        {
            tReplayKeyframe *keyframe = NULL;
            keyframe = new (kMemCategory_FE, "ReplayKeyframe", 1) tReplayKeyframe();

            keyframe->Default();
            keyframe->keyframe.mFrame = newTimeline.keyframes[i].mFrame;
            keyframe->keyframe.mCamera = newTimeline.keyframes[i].mCamera;
            keyframe->keyframe.mEffect = newTimeline.keyframes[i].mEffect;
            keyframe->keyframe.mSpeed = newTimeline.keyframes[i].mSpeed;
            rw::core::stdc::Sprintf(keyframe->AptInstanceName, "%s%d", "Key", i);

            mReplayKeyframeList.push_back(keyframe);
        }
    }

    mTimelineLoaded = true;
}

// 0x83879EE8
/// Played-back length of startFrame..endFrame: each keyframe stretch scaled by 100 / its speed.
int ReplayEditingTimeline::GetFootageLengthInFrames(int startFrame, int endFrame)
{
    eastl::list<tReplayKeyframe *, eastl::allocator>::iterator startItr = GetNearestKeyframeItr(startFrame);
    eastl::list<tReplayKeyframe *, eastl::allocator>::iterator endItr = GetNearestKeyframeItr(endFrame);

    if (startItr == endItr)
    {
        float speed = (*startItr)->keyframe.mSpeed / 100.0f;
        return (int)((endFrame - startFrame) * (1.0f / speed));
    }
    else
    {

        float totalTime = 0.0f;

        int currentFrame = startFrame;
        eastl::list<tReplayKeyframe *, eastl::allocator>::iterator currentItr = startItr;
        int nextFrame = GetNextKeyframeFrame((*currentItr)->keyframe.mFrame);
        float currentSpeed = (*currentItr)->keyframe.mSpeed / 100.0f;

        totalTime += (nextFrame - currentFrame) * (1.0f / currentSpeed);
        currentItr++;


        for (bool loopDone = false; !loopDone; )
        {
            currentFrame = (*currentItr)->keyframe.mFrame;
            nextFrame = GetNextKeyframeFrame((*currentItr)->keyframe.mFrame);
            currentSpeed = (*currentItr)->keyframe.mSpeed / 100.0f;

            if (nextFrame != -1 && nextFrame < endFrame)
                totalTime += (nextFrame - currentFrame) * (1.0f / currentSpeed);
            else
            {
                totalTime += (endFrame - currentFrame) * (1.0f / currentSpeed);
                loopDone = true;
            }

            if (!loopDone)
            {
                if (currentItr != endItr)
                    currentItr++;
                else if (nextFrame != -1)
                {
                    loopDone = true; // last keyframe of the range: count it up to endFrame
                    currentFrame = (*currentItr)->keyframe.mFrame;
                    nextFrame = endFrame;
                    currentSpeed = (*currentItr)->keyframe.mSpeed / 100.0f;

                    totalTime += (nextFrame - currentFrame) * (1.0f / currentSpeed);
                }
                else
                {
                    loopDone = true;
                }
            }
        }
        return (int)totalTime;
    }
}

} // namespace BE
} // namespace Sk8
