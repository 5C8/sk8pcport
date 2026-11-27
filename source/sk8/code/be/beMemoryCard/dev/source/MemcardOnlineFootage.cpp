// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Memcard::MemcardOnlineFootage: saving and loading a video downloaded from the online service.
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/beMemoryCard/dev/include/memcardonlinefootage.hpp"
#include "be/beMemoryCard/dev/include/memcardreplay.hpp"
#include "be/beMemoryCard/dev/include/fememcardinterface.hpp"
#include "be/be_online.h"
#include "be/be_profile.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "be/bestates/sidekick/bestate_sidekickvideo.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/hdcacheman.h"
#include "main/sk8appman.h"
#include "render/imageoperateman.h"
#include "render/jpeg.h"
#include "render/renderman.h"
#include "Localizer/localizer.hpp"
#include "rw/core/stdc/string.h"
#include "scaffold/singletons/thexallocator.h"
#include "xcore/impl/print.h"
#include "xcore/impl/xallocator.h"

#include <string.h>
#include <xtl.h>

using namespace Sk8;

namespace EA {
namespace Memcard {

/// Online footage save constants (names reconstructed): data version (LoadData skips other versions), save size
/// (4-byte video size, then the video: 10 MB), thumbnail width (height from Get169Height), JPEG quality, the header's
/// thumbnail buffer size and the Localizer label hash of the save type's display name.
enum { kOnlineFootageVersion = 2, kOnlineFootageSaveSize = 10 * 1024 * 1024, kOnlineFootageThumbWidth = 175,
       kOnlineFootageJpegQuality = 70, kOnlineFootageThumbBufferSize = 15360, kLocIdSaveTypeOnlineFootage = 0x25FD23D7 };


/// Builds the save data and the platform save info.
// 0x838E06D0
void MemcardOnlineFootage::SaveData()
{
    InitSaveData();
    InitSaveInfo();
}
/// Save finished: marks the profile saved, tells the front end, adds the video to the media browser and opens it.
// 0x838E0700
void MemcardOnlineFootage::OnSaveDone(const char *entryName)
{
    if (MemcardManager::Get() != NULL)
    {
        MemcardManager::Get()->SetProfileSavedStatus(1);
    }

    DeleteDataBuffers();
    DeleteSaveInfo();
    XCORE_ASSERT(MemcardManager::Get()->GetFeMemcardInterface());
    MemcardManager::Get()->GetFeMemcardInterface()->OnSaveDone(entryName);

    BE::ProfileBackEnd *profileBackEnd = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);

    // The browser entry is dated today.
    SYSTEMTIME LocalSysTime;
    GetLocalTime(&LocalSysTime);
    profileBackEnd->AddBrowserFile(BE::ProfileBackEnd::eBrowserMode_Download_Replays,
                                   GetFilename(), GetwFilename(), profileBackEnd->GetProfileName(),
                                   0, 0, 0,
                                   LocalSysTime.wDay, LocalSysTime.wMonth, LocalSysTime.wYear);

    profileBackEnd->AddMediaStringAppendsVal(BE::ProfileBackEnd::eBrowserMode_Download_Replays);

    TheBackEndStateManager::Instance().PopState();
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *phone = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_OpenMediaBrowsing();
    manager.SendMessage(phone);
}
/// Loads the save data: makes the thumbnail only (mDontLoad) or hands the video to the sidekick video state.
// 0x838E08B0
void MemcardOnlineFootage::LoadData()
{
    if (mpDataBuffer == NULL)
    {
        XCORE_ASSERT_MSG(false, "there is no data to load");
        return;
    }

    // Files of an older save version are not loaded.

    int IsMemcardVersioningEnabled = 1;
    if (IsMemcardVersioningEnabled)
    {
        if (reinterpret_cast<MemcardOnlineFootageHeader *>(mpHeaderBuffer)->mVersion != kOnlineFootageVersion)
        {
            XCORE_PRINT("FE", "WARNING: Memcard file is out of date and is not being loaded!\n");
            return;
        }
    }

    if (mDontLoad)
    {
        CreateThumbnailOnLoadHelper();
    }
    else
    {
        LoadMediaDataOnLoadHelper();
    }
}
/// Load finished: tells the front end and, unless only the thumbnail was wanted, plays the loaded video.
// 0x838E09B0
void MemcardOnlineFootage::OnLoadDone(const char *entryName)
{


    DeleteDataBuffers();
    XCORE_ASSERT(MemcardManager::Get()->GetFeMemcardInterface());
    MemcardManager::Get()->GetFeMemcardInterface()->OnLoadDone(entryName);

    if (!mDontLoad)
    {
        // Open the sidekick video state over the current one, which stays loaded but hidden.
        sBEStateInfo beInfo;
        beInfo.mbKeepPrevious = true;
        beInfo.mbKeepPreviousVisible = false;
        TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_SidekickVideo, beInfo);

        BackEndState_SidekickVideo *be_skv = (BackEndState_SidekickVideo *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_SidekickVideo);
        be_skv->SetUseLoadedVideo(true);
    }
}

/// Delete finished: removes the selected video from the downloaded replays list.
// 0x838E0AA8
void MemcardOnlineFootage::OnDeleteDone(const char *entryName)
{
    DeleteDataBuffers();
    DeleteSaveInfo();

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->DeleteSetMediaIndex(BE::ProfileBackEnd::eBrowserMode_Download_Replays);
}
/// Operation failed: frees the buffers and closes the photo save screen if it is up.
// 0x838E0B00
void MemcardOnlineFootage::OnFailed()
{
    DeleteDataBuffers();
    DeleteSaveInfo();

    if (TheBackEndStateManager::Instance().GetHUDState() == FE::eSk8HUDState_PhotoSave)
    {
        TheBackEndStateManager::Instance().PopState();
    }
}
/// Allocates the buffers, builds the wide file name and fills the save data.
// 0x838E0B48
void MemcardOnlineFootage::InitSaveData()
{
    CreateDataBuffers();
    InitWFilename();
    GenerateSaveData();
}

// 0x838E0B80
unsigned int MemcardOnlineFootage::GetHeaderSize() const
{
    return sizeof(MemcardOnlineFootageHeader);
}

// 0x838E0B90
unsigned int MemcardOnlineFootage::GetSaveSize() const
{
    return kOnlineFootageSaveSize;
}

// 0x838E0BA0
const char *MemcardOnlineFootage::GetSaveTypePrefix() const
{
    return "DLRLY";
}

// 0x838E0BB0
int MemcardOnlineFootage::GetSaveType()
{
    return SAVETYPE_ONLINE_FOOTAGE;
}

// 0x838E0BC0
void MemcardOnlineFootage::SortSavables()
{
    if (mSavablesSorted) return;
    mSavablesSorted = true;
}

// 0x838E0BE8
const char *MemcardOnlineFootage::GetSaveTypeName() const
{
    return EA::Localizer::LocalizerManager::GetPackedString(kLocIdSaveTypeOnlineFootage, true);
}
/// Fills the save data with the downloaded video (its size, then its bytes) and the header.
// 0x838E0C18
void MemcardOnlineFootage::GenerateSaveData()
{
    unsigned int size = GetSaveSize();
    char *startSig = mpDataBuffer;
    char *endSig = startSig + 16;
    rw::core::stdc::MemFill8(mpDataBuffer, 0, size);

    char *curChunk = endSig;


    reinterpret_cast<MemcardOnlineFootageHeader *>(mpHeaderBuffer)->mBinaryDataSize = curChunk - mpDataBuffer;
    reinterpret_cast<MemcardOnlineFootageHeader *>(mpHeaderBuffer)->mVersion = kOnlineFootageVersion;

    // The video is written from the start of the data buffer (over the 16 bytes skipped above, as the binary does).
    char *outData = mpDataBuffer;

    BE::OnlineBackEnd *onlineBackEnd = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
    void *videoBuffer = onlineBackEnd->GetDownloadedVideo()->GetBuffer();
    int videoBufferSize = onlineBackEnd->GetDownloadedVideo()->GetBufferSize();

    XCORE_PRINT("FE", "ImBufsize IS:%d", videoBufferSize);
    XCORE_ASSERT_MSG(videoBufferSize < kOnlineFootageSaveSize, "How can the uploaded version be larger???, upload VIDEO was larger then save size bad bad");



    rw::core::stdc::MemCopy(outData, &videoBufferSize, sizeof(videoBufferSize));
    outData += sizeof(videoBufferSize);

    rw::core::stdc::MemCopy(outData, videoBuffer, videoBufferSize);
    outData += videoBufferSize;

    PopulateHeaderGameData();
}

// 0x838E0DC8
void MemcardOnlineFootage::PopulateHeaderGameData()
{
    // Shrinks the sidekick's video thumbnail to 16:9, writes it to the cache drive and into the header.

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
    unsigned int imageBufferSize = be_sk->GetVideoThumbnailSize();
    const char *photoBuffer = (const char *)be_sk->GetVideoThumbnail();

    JPEG::tImageData image;



    xcore::Allocator *coreAllocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard);


    JPEG::ReadJPEG(photoBuffer, imageBufferSize, image, *coreAllocator, true);



    JPEG::tImageBuffer imageBuffer;

    xcore::Allocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_BE);

    JPEG::tImageData thumbImage;
    thumbImage.width = kOnlineFootageThumbWidth;
    thumbImage.height = Get169Height(thumbImage.width);
    thumbImage.rowpitch = thumbImage.width * (image.bpp >> 3);
    thumbImage.bpp = image.bpp;
    thumbImage.data = allocator->Alloc(thumbImage.width * thumbImage.height * 4, "thumb", 0);


    XCORE_ASSERT(Render::RenderMan::Get()->GetImageOperateMan()->ResizeJPEG( image, thumbImage ));
    coreAllocator->Free(image.data, 0);
    image.data = NULL;

    imageBuffer.size = kOnlineFootageThumbBufferSize;
    imageBuffer.buffer = TheXAllocator::Get().GetCoreAllocator(kMemCategory_BE).Alloc(kOnlineFootageThumbBufferSize, "BE::MagazineCover", 0);

    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {
        bool bOK = JPEG::WriteJPEG(thumbImage, *allocator, kOnlineFootageJpegQuality, imageBuffer, false);
        XCORE_ASSERT(bOK);
    }

    // Keep a copy of the thumbnail on the cache drive as <file name>THUMB.JPG.
    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {
        eastl::string nonPrefixName(GetFilename());
        char jpgFileThumb[256] = "";
        strcpy(jpgFileThumb, nonPrefixName.c_str());
        strcat(jpgFileThumb, "THUMB.JPG");
        char mCacheFileThumbPath[256];
        rw::core::stdc::Sprintf(mCacheFileThumbPath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgFileThumb);
        JPEG::WriteJPEG(mCacheFileThumbPath, thumbImage, *allocator, kOnlineFootageJpegQuality);

    }
    allocator->Free(thumbImage.data, thumbImage.width * thumbImage.height * 4);
    thumbImage.data = NULL;

    XCORE_PRINT("FE", "REFERENCE - IMAGE THUMB SIZE WAS %d\n", imageBuffer.size);
    XCORE_ASSERT_MSG(static_cast<int>(imageBuffer.size) <= kOnlineFootageThumbBufferSize, "IMAGE BUFFER SIZE WAS %d and IMAGE SIZE ALLOCATED WAS %d. !!!BUFFER NOT BIG ENOUGH!!!\n", imageBuffer.size, kOnlineFootageThumbBufferSize);


    reinterpret_cast<MemcardOnlineFootageHeader *>(mpHeaderBuffer)->mCompressedThumbnailSize = imageBuffer.size;
    rw::core::stdc::MemCopy(reinterpret_cast<MemcardOnlineFootageHeader *>(mpHeaderBuffer)->mCompressedThumbnail, imageBuffer.buffer, imageBuffer.size);

    allocator->Free(imageBuffer.buffer, 0);
    be_sk->DeleteVideoThumbnailFromSidekick();
}
/// Load of the thumbnail only: decodes the header's thumbnail and writes it to the cache drive as <file name>THUMB.JPG.
// 0x838E1200
void MemcardOnlineFootage::CreateThumbnailOnLoadHelper()
{
    // The thumbnail is decoded with the BE allocator but freed with the memory card one (binary behaviour, kept).


    xcore::Allocator *coreAllocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard);


    eastl::string nonPrefixName(GetFilename());

    unsigned int thumbsize = reinterpret_cast<MemcardOnlineFootageHeader *>(mpHeaderBuffer)->mCompressedThumbnailSize;
    xcore::Allocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_BE);
    JPEG::tImageData thumbImage;
    JPEG::ReadJPEG(reinterpret_cast<MemcardOnlineFootageHeader *>(mpHeaderBuffer)->mCompressedThumbnail, thumbsize, thumbImage, *allocator, true);

    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {

        char jpgFileThumb[256] = "";
        strcpy(jpgFileThumb, nonPrefixName.c_str());
        strcat(jpgFileThumb, "THUMB.JPG");
        char mCacheFileThumbPath[256];
        rw::core::stdc::Sprintf(mCacheFileThumbPath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgFileThumb);
        JPEG::WriteJPEG(mCacheFileThumbPath, thumbImage, *coreAllocator, kOnlineFootageJpegQuality);
    }

    coreAllocator->Free(thumbImage.data, thumbImage.width * thumbImage.height * 4);
}
/// Full load: copies the saved video (its size, then its bytes) into a new buffer for the sidekick video state.
// 0x838E13B8
void MemcardOnlineFootage::LoadMediaDataOnLoadHelper()
{




    xcore::Allocator *coreAllocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard);


    BackEndState_SidekickVideo *be_skv = (BackEndState_SidekickVideo *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_SidekickVideo);
    void *videoBuffer = be_skv->GetLoadedVideoPtr();
    XCORE_ASSERT_MSG(videoBuffer == NULL, "THIS SHOULD BE NULL OR WE ARE FORGETTING TO FREE THIS?");

    unsigned int videoBufferSize = 0;

    char *inData = mpDataBuffer;

    rw::core::stdc::MemCopy(&videoBufferSize, inData, sizeof(videoBufferSize));
    inData += sizeof(videoBufferSize);

    be_skv->SetLoadedVideoPtrBufferSize(videoBufferSize);
    // Only the local videoBuffer is set below: the state is never given the buffer (binary behaviour, kept).

    void *buffer = coreAllocator->Alloc(videoBufferSize, "TextureBuffer", 0, 16, 0);
    rw::core::stdc::MemCopy(buffer, inData, videoBufferSize);
    videoBuffer = buffer;
    inData += videoBufferSize;
}

} // namespace Memcard
} // namespace EA
