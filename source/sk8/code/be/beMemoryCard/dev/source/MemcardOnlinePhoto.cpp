// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Memcard::MemcardOnlinePhoto: saving and loading a photo downloaded from the online service.
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/beMemoryCard/dev/include/memcardonlinephoto.hpp"
#include "be/beMemoryCard/dev/include/memcardreplay.hpp"
#include "be/be_online.h"
#include "be/be_profile.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/replay/bestate_replay.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "fe/fe.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/hdcacheman.h"
#include "main/sk8appman.h"
#include "render/imageoperateman.h"
#include "render/jpeg.h"
#include "render/renderman.h"
#include "Localizer/localizer.hpp"
#include "scaffold/singletons/thexallocator.h"
#include "xcore/impl/print.h"
#include "xcore/impl/xallocator.h"

#include <string.h>
#include <xtl.h>
using namespace Sk8;

namespace EA {
namespace Memcard {

/// Online photo save constants (names reconstructed): data version, largest compressed photo (150 KB; the save is
/// its 4-byte size, then the photo), thumbnail width (height from Get169Height), JPEG qualities of the full image and
/// the thumbnail, the header's thumbnail buffer size and the Localizer label hash of the save type's display name.
enum { kOnlinePhotoVersion = 2, kOnlinePhotoMaxImageSize = 150 * 1024, kOnlinePhotoThumbWidth = 175,
       kOnlinePhotoJpegQuality = 75, kOnlinePhotoThumbJpegQuality = 70, kOnlinePhotoThumbBufferSize = 15360,
       kLocIdSaveTypeOnlinePhoto = 0xCD3EA21C };
/// Builds the save data and the platform save info.
// 0x838DF3E0
void MemcardOnlinePhoto::SaveData()
{
    InitSaveData();
    InitSaveInfo();
}
/// Save finished: marks the profile saved, tells the front end, adds the photo to the media browser and opens it.
// 0x838DF410
void MemcardOnlinePhoto::OnSaveDone(const char *entryName)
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
    profileBackEnd->AddBrowserFile(BE::ProfileBackEnd::eBrowserMode_Download_Photos,
                                   GetFilename(), GetwFilename(), profileBackEnd->GetProfileName(),
                                   0, 0, 0,
                                   LocalSysTime.wDay, LocalSysTime.wMonth, LocalSysTime.wYear);

    profileBackEnd->AddMediaStringAppendsVal(BE::ProfileBackEnd::eBrowserMode_Download_Photos);

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    if (be.GetState() == FE::eSk8HUDState_OnlinePhotoSave)
    {
        TheBackEndStateManager::Instance().PopState();
    }

    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *phone = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_OpenMediaBrowsing();
    manager.SendMessage(phone);
}
/// Loads the save data: makes the thumbnail only (mDontLoad) or writes the full photo to the cache drive and shows it.
// 0x838DF5D8
void MemcardOnlinePhoto::LoadData()
{
    if (mpDataBuffer == NULL)
    {
        XCORE_ASSERT_MSG(false, "there is no data to load");
        return;
    }

    // Versioning is switched off for online photos: files of any version are loaded.

    bool IsMemcardVersioningEnabled = false;
    if (IsMemcardVersioningEnabled)
    {
        if (reinterpret_cast<MemcardOnlinePhotoHeader *>(mpHeaderBuffer)->mVersion != kOnlinePhotoVersion)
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
        WriteFullImageToCacheDriveOnLoadHelper();
    }
}
/// Load finished: frees the buffers and tells the front end.
// 0x838DF6D8
void MemcardOnlinePhoto::OnLoadDone(const char *entryName)
{


    DeleteDataBuffers();
    XCORE_ASSERT(MemcardManager::Get()->GetFeMemcardInterface());
    MemcardManager::Get()->GetFeMemcardInterface()->OnLoadDone(entryName);
}
/// Delete finished: removes the selected photo from the downloaded photos list.
// 0x838DF758
void MemcardOnlinePhoto::OnDeleteDone(const char *entryName)
{
    DeleteDataBuffers();
    DeleteSaveInfo();

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->DeleteSetMediaIndex(BE::ProfileBackEnd::eBrowserMode_Download_Photos);
}
/// Operation failed: frees the buffers and closes the online photo save screen if it is up.
// 0x838DF7B0
void MemcardOnlinePhoto::OnFailed()
{
    DeleteDataBuffers();
    DeleteSaveInfo();

    if (!TheBackEndStateManager::Instance().IsStackEmpty() && TheBackEndStateManager::Instance().GetState() == FE::eSk8HUDState_OnlinePhotoSave)
    {
        TheBackEndStateManager::Instance().PopState();
    }
}
/// Allocates the buffers, builds the wide file name and fills the save data.
// 0x838DF810
void MemcardOnlinePhoto::InitSaveData()
{
    CreateDataBuffers();
    InitWFilename();
    GenerateSaveData();
}

// 0x838DF848
unsigned int MemcardOnlinePhoto::GetHeaderSize() const
{
    return sizeof(MemcardOnlinePhotoHeader);
}

// 0x838DF858
unsigned int MemcardOnlinePhoto::GetSaveSize() const
{
    return kOnlinePhotoMaxImageSize + sizeof(int);
}

// 0x838DF868
const char *MemcardOnlinePhoto::GetSaveTypePrefix() const
{
    return "DLPHO";
}

// 0x838DF878
int MemcardOnlinePhoto::GetSaveType()
{
    return SAVETYPE_ONLINE_PHOTO;
}

// 0x838DF888
void MemcardOnlinePhoto::SortSavables()
{
    if (mSavablesSorted) return;
    mSavablesSorted = true;
}

// 0x838DF8B0
const char *MemcardOnlinePhoto::GetSaveTypeName() const
{
    return EA::Localizer::LocalizerManager::GetPackedString(kLocIdSaveTypeOnlinePhoto, true);
}

// 0x838DF8E0
void MemcardOnlinePhoto::GenerateSaveData()
{
    // Saves the downloaded photo, writes it and a 16:9 thumbnail to the cache drive, then releases the download.
    unsigned int size = GetSaveSize();
    char *startSig = mpDataBuffer;
    char *endSig = startSig + 16;
    rw::core::stdc::MemFill8(mpDataBuffer, 0, size);

    char *curChunk = endSig;

    // The photo is written from the start of the data buffer (over the 16 bytes skipped above, as the binary does).
    char *outData = mpDataBuffer;

    BE::OnlineBackEnd *onlineBackEnd = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
    const char *photoBuffer = (const char *)onlineBackEnd->GetDownloadToSavePhoto()->GetBuffer();
    int imageBufferSize = onlineBackEnd->GetDownloadToSavePhoto()->GetBufferSize();
    XCORE_PRINT("FE", "ImBufsize IS:%d", imageBufferSize);
    XCORE_ASSERT_MSG(imageBufferSize < kOnlinePhotoMaxImageSize, "How can the uploaded version be larger???, upload was larger then save size bad bad");




    xcore::Allocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard);


    rw::core::stdc::MemCopy(outData, &imageBufferSize, sizeof(imageBufferSize));
    outData += sizeof(imageBufferSize);

    rw::core::stdc::MemCopy(outData, photoBuffer, imageBufferSize);
    outData += imageBufferSize;

    JPEG::tImageData image;



    xcore::Allocator *coreAllocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard);


    image.data = NULL;
    JPEG::ReadJPEG(photoBuffer, imageBufferSize, image, *coreAllocator, true);
    XCORE_ASSERT_MSG(image.data != NULL, "ReadJPEG image.data buffer is NULL");

    reinterpret_cast<MemcardOnlinePhotoHeader *>(mpHeaderBuffer)->mBinaryDataSize = curChunk - mpDataBuffer;
    reinterpret_cast<MemcardOnlinePhotoHeader *>(mpHeaderBuffer)->mVersion = kOnlinePhotoVersion;
    PopulateHeaderGameData();

    char jpgFile[256] = "";
    eastl::string nonPrefixName(GetFilename());
    strcpy(jpgFile, nonPrefixName.c_str());
    strcat(jpgFile, ".JPG");

    char jpgFileThumb[256] = "";
    strcpy(jpgFileThumb, nonPrefixName.c_str());
    strcat(jpgFileThumb, "THUMB.JPG");


    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {
        char mCacheFilePath[256];
        rw::core::stdc::Sprintf(mCacheFilePath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgFile);
        JPEG::WriteJPEG(mCacheFilePath, image, *allocator, kOnlinePhotoJpegQuality);

        JPEG::tImageData thumbImage;
        thumbImage.width = kOnlinePhotoThumbWidth;
        thumbImage.height = Get169Height(thumbImage.width);
        thumbImage.rowpitch = thumbImage.width * (image.bpp >> 3);
        thumbImage.bpp = image.bpp;
        thumbImage.data = allocator->Alloc(thumbImage.width * thumbImage.height * 4, "thumb", 0);


        XCORE_ASSERT(Render::RenderMan::Get()->GetImageOperateMan()->ResizeJPEG( image, thumbImage ));

        char mCacheFileThumbPath[256];
        rw::core::stdc::Sprintf(mCacheFileThumbPath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgFileThumb);
        JPEG::WriteJPEG(mCacheFileThumbPath, thumbImage, *allocator, kOnlinePhotoThumbJpegQuality);

        allocator->Free(thumbImage.data, thumbImage.width * thumbImage.height * 4);
    }

    allocator->Free(image.data, 0);

    // The downloaded photo is saved: let the online back end free it.
    onlineBackEnd->GetDownloadToSavePhoto()->ReleaseBuffer();
}
/// Fills the header: decodes the downloaded photo, shrinks it to a 16:9 thumbnail and stores it as a JPEG.
// 0x838DFDC8
void MemcardOnlinePhoto::PopulateHeaderGameData()
{


    BE::OnlineBackEnd *onlineBackEnd = (BE::OnlineBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE);
    const char *photoBuffer = (const char *)onlineBackEnd->GetDownloadToSavePhoto()->GetBuffer();
    int imageBufferSize = onlineBackEnd->GetDownloadToSavePhoto()->GetBufferSize();

    JPEG::tImageData image;



    xcore::Allocator *coreAllocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard);


    image.data = NULL;
    JPEG::ReadJPEG(photoBuffer, imageBufferSize, image, *coreAllocator, true);
    XCORE_ASSERT_MSG(image.data != NULL, "ReadJPEG image.data buffer is NULL");




    JPEG::tImageBuffer imageBuffer;

    xcore::Allocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_BE);

    JPEG::tImageData thumbImage;
    thumbImage.width = kOnlinePhotoThumbWidth;
    thumbImage.height = Get169Height(thumbImage.width);
    thumbImage.rowpitch = thumbImage.width * (image.bpp >> 3);
    thumbImage.bpp = image.bpp;
    thumbImage.data = allocator->Alloc(thumbImage.width * thumbImage.height * 4, "thumb", 0);


    XCORE_ASSERT(Render::RenderMan::Get()->GetImageOperateMan()->ResizeJPEG( image, thumbImage ));
    coreAllocator->Free(image.data, 0);
    image.data = NULL;

    imageBuffer.size = kOnlinePhotoThumbBufferSize;
    imageBuffer.buffer = TheXAllocator::Get().GetCoreAllocator(kMemCategory_BE).Alloc(kOnlinePhotoThumbBufferSize, "BE::MagazineCover", 0);

    bool bOK = JPEG::WriteJPEG(thumbImage, *allocator, kOnlinePhotoThumbJpegQuality, imageBuffer, false);
    XCORE_ASSERT(bOK);

    allocator->Free(thumbImage.data, thumbImage.width * thumbImage.height * 4);

    XCORE_PRINT("FE", "REFERENCE - IMAGE THUMB SIZE WAS %d\n", imageBuffer.size);
    XCORE_ASSERT_MSG(static_cast<int>(imageBuffer.size) <= kOnlinePhotoThumbBufferSize, "IMAGE BUFFER SIZE WAS %d and IMAGE SIZE ALLOCATED WAS %d. !!!BUFFER NOT BIG ENOUGH!!!\n", imageBuffer.size, kOnlinePhotoThumbBufferSize);


    reinterpret_cast<MemcardOnlinePhotoHeader *>(mpHeaderBuffer)->mCompressedThumbnailSize = imageBuffer.size;
    rw::core::stdc::MemCopy(reinterpret_cast<MemcardOnlinePhotoHeader *>(mpHeaderBuffer)->mCompressedThumbnail, imageBuffer.buffer, imageBuffer.size);

    allocator->Free(imageBuffer.buffer, 0);
}
/// Load of the thumbnail only: decodes the header's thumbnail and writes it to the cache drive as <file name>THUMB.JPG.
// 0x838E0138
void MemcardOnlinePhoto::CreateThumbnailOnLoadHelper()
{
    // The thumbnail is decoded with the BE allocator but freed with the memory card one (binary behaviour, kept).


    xcore::Allocator *coreAllocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard);


    eastl::string nonPrefixName(GetFilename());

    unsigned int thumbsize = reinterpret_cast<MemcardOnlinePhotoHeader *>(mpHeaderBuffer)->mCompressedThumbnailSize;
    xcore::Allocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_BE);

    JPEG::tImageData thumbImage;

    thumbImage.data = NULL;
    JPEG::ReadJPEG(reinterpret_cast<MemcardOnlinePhotoHeader *>(mpHeaderBuffer)->mCompressedThumbnail, thumbsize, thumbImage, *allocator, true);
    XCORE_ASSERT_MSG(thumbImage.data != NULL, "ReadJPEG thumbImage.data buffer is NULL");

    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {


        char jpgFileThumb[256] = "";
        strcpy(jpgFileThumb, nonPrefixName.c_str());
        strcat(jpgFileThumb, "THUMB.JPG");
        char mCacheFileThumbPath[256];
        rw::core::stdc::Sprintf(mCacheFileThumbPath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgFileThumb);
        JPEG::WriteJPEG(mCacheFileThumbPath, thumbImage, *coreAllocator, kOnlinePhotoThumbJpegQuality);
    }

    coreAllocator->Free(thumbImage.data, thumbImage.width * thumbImage.height * 4);
}

// 0x838E0328
void MemcardOnlinePhoto::WriteFullImageToCacheDriveOnLoadHelper()
{
    // Decodes the saved photo, writes it to the cache drive, shows it and opens the replay state's photo viewer.


    xcore::Allocator *coreAllocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard);


    eastl::string nonPrefixName(GetFilename());

    JPEG::tImageBuffer imageBuffer;
    imageBuffer.size = kOnlinePhotoMaxImageSize;
    imageBuffer.buffer = TheXAllocator::Get().GetCoreAllocator(kMemCategory_BE).Alloc(kOnlinePhotoMaxImageSize, "FullCompressedPhoto", 0);


    char *inData = mpDataBuffer;

    rw::core::stdc::MemCopy(&imageBuffer.size, inData, sizeof(imageBuffer.size));
    inData += sizeof(imageBuffer.size);

    rw::core::stdc::MemCopy(imageBuffer.buffer, inData, imageBuffer.size);
    inData += imageBuffer.size;

    char jpgFile[256] = "";
    strcpy(jpgFile, nonPrefixName.c_str());
    strcat(jpgFile, ".JPG");


    xcore::Allocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_BE);
    JPEG::tImageData fullImage;

    fullImage.data = NULL;
    JPEG::ReadJPEG((const char *)imageBuffer.buffer, imageBuffer.size, fullImage, *allocator, true);
    XCORE_ASSERT_MSG(fullImage.data != NULL, "ReadJPEG imageBuffer.data buffer is NULL");

    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {

        char mCacheFilePath[256];
        rw::core::stdc::Sprintf(mCacheFilePath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgFile);

        JPEG::WriteJPEG(mCacheFilePath, fullImage, *coreAllocator, kOnlinePhotoJpegQuality);
    }

    // Show the photo full screen (640x360) in the front end's picture.
    FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
    fePic->Reset();


    fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyPhotosJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromImage(&fullImage, 640.0f, 360.0f));

    fePic->Setup(1);

    allocator->Free(fullImage.data, fullImage.width * fullImage.height * 4);
    allocator->Free(imageBuffer.buffer, imageBuffer.size);

    BackEndState_Replay *replay = (BackEndState_Replay *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay);
    if (TheBackEndStateManager::Instance().GetState() != FE::eSk8HUDState_Replay)
    {
        sBEStateInfo beInfo;
        beInfo.mbKeepPrevious = true; // the current state stays loaded under the replay state

        replay->SetReplayBar(BackEndState_Replay::eReplayType_SAVED_ONLINE_PHOTO);

        TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_Replay, beInfo);
    }

    replay->UnlockPhotoSwitching();
}

} // namespace Memcard
} // namespace EA
