// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Memcard::MemcardPhoto: saving and loading a photo taken in the game.
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/beMemoryCard/dev/include/memcardphoto.hpp"
#include "be/beMemoryCard/dev/include/memcardreplay.hpp"
#include "be/be_profile.h"
#include "be/be_replay.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/replay/bestate_replay.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "be/bestates/sidekick/mediasave/bestate_photosave.h"
#include "be/missions/be_missionmanager.h"
#include "fe/fe.h"
#include "main/hdcacheman.h"
#include "main/sk8appman.h"
#include "net/NetUtil.h"
#include "render/imageoperateman.h"
#include "render/jpeg.h"
#include "render/renderman.h"
#include "Localizer/localizer.hpp"
#include "scaffold/singletons/thexallocator.h"
#include "xcore/impl/print.h"
#include <string.h>
#include <xtl.h>
using namespace Sk8;

namespace EA {
namespace Memcard {

/// Photo save constants (names reconstructed): data version, largest compressed photo (150 KB; the save is its
/// 4-byte size, then the photo), first JPEG quality and the step it is lowered by until the photo fits, thumbnail
/// width (height from Get169Height), thumbnail JPEG quality and the header's thumbnail buffer size, and the
/// Localizer label hash of the save type's display name.
enum { kPhotoVersion = 2, kPhotoMaxImageSize = 150 * 1024, kPhotoJpegQuality = 75, kPhotoJpegQualityStep = 10,
       kPhotoThumbWidth = 175, kPhotoThumbJpegQuality = 70, kPhotoThumbBufferSize = 15360,
       kLocIdSaveTypePhoto = 0xA4390FB8 };
/// Builds the save data and the platform save info.
// 0x838DDCB8
void MemcardPhoto::SaveData()
{
    InitSaveData();
    InitSaveInfo();
}

// 0x838DDCE8
void MemcardPhoto::OnSaveDone(const char *entryName)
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
    profileBackEnd->AddBrowserFile(BE::ProfileBackEnd::eBrowserMode_Photos,
                                   GetFilename(), GetwFilename(), profileBackEnd->GetProfileName(),
                                   0, 0, 0,
                                   LocalSysTime.wDay, LocalSysTime.wMonth, LocalSysTime.wYear);

    profileBackEnd->AddMediaStringAppendsVal(BE::ProfileBackEnd::eBrowserMode_Photos);

    if (mOnCompleteOpenReplayPopup)
    {
        if (!Net::IsInOnlineGame() && BE::MissionBackEndManager::GetActiveMissionType() != Challenge::eChallengeTypes_Photo && SK8App->GetHDCacheMan().IsCacheDriveAvailable())
        {
            FE::FrontEndManager *fe = &SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
            fe->OpenPopup(FE::eSk8FEPopup_Replay_PhotoUploadSelection, BE::ReplayBackEnd::PhotoUploadSelectionCallback, NULL);
        }
    }
    mOnCompleteOpenReplayPopup = false;

    BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
    replayBackEnd->FreePhotoBuffer();

    TheBackEndStateManager::Instance().PopState();
}

// 0x838DDEA0
void MemcardPhoto::LoadData()
{
    if (mpDataBuffer == NULL)
    {
        XCORE_ASSERT_MSG(false, "there is no data to load");
        return;
    }

    // Versioning is switched off for photos: files of any version are loaded.

    bool IsMemcardVersioningEnabled = false;
    if (IsMemcardVersioningEnabled)
    {
        if (reinterpret_cast<MemcardPhotoHeader *>(mpHeaderBuffer)->mVersion != kPhotoVersion)
        {
            XCORE_PRINT("FE", "WARNING: Memcard file is out of date and is not being loaded!\n");
            return;
        }
    }

    if (mDontLoad)
    {
        CreateThumbnailOnLoadHelper();
        WriteFullImageToHardDrive();
    }
    else
    {
        CreateFullImageOnLoadHelper();
    }
}
/// Load finished: frees the buffers and tells the front end.
// 0x838DDFA8
void MemcardPhoto::OnLoadDone(const char *entryName)
{


    DeleteDataBuffers();
    XCORE_ASSERT(MemcardManager::Get()->GetFeMemcardInterface());
    MemcardManager::Get()->GetFeMemcardInterface()->OnLoadDone(entryName);
}
/// Delete finished: removes the selected photo from the photos list.
// 0x838DE028
void MemcardPhoto::OnDeleteDone(const char *entryName)
{
    DeleteDataBuffers();
    DeleteSaveInfo();

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->DeleteSetMediaIndex(BE::ProfileBackEnd::eBrowserMode_Photos);
}

// 0x838DE080
void MemcardPhoto::OnFailed()
{
    DeleteDataBuffers();
    DeleteSaveInfo();

    BackEndState_Replay *replay = (BackEndState_Replay *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay);
    replay->UnlockPhotoSwitching();

    // Cancel the photo save screen if it is up.


    if (TheBackEndStateManager::Instance().GetState() == FE::eSk8HUDState_PhotoSave)
    {
        BackEndState_PhotoSave *be_ps = (BackEndState_PhotoSave *)TheBackEndStateManager::Instance().GetActiveState();
        be_ps->ExecuteCancel();
    }
}
/// Allocates the buffers, builds the wide file name and fills the save data.
// 0x838DE100
void MemcardPhoto::InitSaveData()
{
    CreateDataBuffers();
    InitWFilename();
    GenerateSaveData();
}

// 0x838DE138
unsigned int MemcardPhoto::GetHeaderSize() const
{
    return sizeof(MemcardPhotoHeader);
}

// 0x838DE148
unsigned int MemcardPhoto::GetSaveSize() const
{
    return kPhotoMaxImageSize + sizeof(int);
}

// 0x838DE158
const char *MemcardPhoto::GetSaveTypePrefix() const
{
    return "PHOTO";
}

// 0x838DE168
int MemcardPhoto::GetSaveType()
{
    return SAVETYPE_PHOTO;
}

// 0x838DE178
void MemcardPhoto::SortSavables()
{
    if (mSavablesSorted) return;
    mSavablesSorted = true;
}

// 0x838DE1A0
const char *MemcardPhoto::GetSaveTypeName() const
{
    return EA::Localizer::LocalizerManager::GetPackedString(kLocIdSaveTypePhoto, true);
}

// 0x838DE1D0
void MemcardPhoto::GenerateSaveData()
{
    unsigned int size = GetSaveSize();
    char *startSig = mpDataBuffer;
    char *endSig = startSig + 16;
    rw::core::stdc::MemFill8(mpDataBuffer, 0, size);

    char *curChunk = endSig;




    xcore::Allocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard);

    // The photo is written from the start of the data buffer (over the 16 bytes skipped above, as the binary does).

    char *outData = mpDataBuffer;

    BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
    JPEG::tImageData image = replayBackEnd->GetPhotoImageData();
    JPEG::tImageBuffer imageBuffer;

    imageBuffer.size = kPhotoMaxImageSize;
    imageBuffer.buffer = TheXAllocator::Get().GetCoreAllocator(kMemCategory_FE).Alloc(kPhotoMaxImageSize, "FullCompressedPhoto", 0);

    // Find the highest quality (in steps of 10) whose JPEG fits the save. The step is taken once more after the
    // photo fits, so the quality used below is one step lower than the one that fitted (binary behaviour, kept).
    int quality = kPhotoJpegQuality;
    JPEG::tImageBuffer ScratchBuffer;
    ScratchBuffer.size = kPhotoMaxImageSize;
    ScratchBuffer.buffer = allocator->Alloc(kPhotoMaxImageSize, "MEMCARD::FULLPHOTO", 0);
    bool writeFailed = true, bOK;
    for (bOK = true;
         quality > 0 && writeFailed; quality -= kPhotoJpegQualityStep)
    {
        bOK = JPEG::WriteJPEG(image, *allocator, quality, ScratchBuffer, false);

        if (ScratchBuffer.size < kPhotoMaxImageSize)
        {
            writeFailed = false;
        }
    }
    XCORE_ASSERT(bOK);
    allocator->Free(ScratchBuffer.buffer, kPhotoMaxImageSize);


    bOK = JPEG::WriteJPEG(image, *allocator, quality, imageBuffer, false);
    XCORE_ASSERT_MSG(static_cast<int>(imageBuffer.size) < kPhotoMaxImageSize, "IMAGE BUFFER SIZE WAS %d and IMAGE SIZE ALLOCATED WAS %d. !!!BUFFER NOT BIG ENOUGH!!!\n", imageBuffer.size, kPhotoMaxImageSize);
    XCORE_PRINT("FE", "REFERENCE - IMAGE FULL SIZE WAS %d\n", imageBuffer.size);
    XCORE_ASSERT(bOK);

    rw::core::stdc::MemCopy(outData, &imageBuffer.size, sizeof(imageBuffer.size));
    outData += sizeof(imageBuffer.size);

    rw::core::stdc::MemCopy(outData, imageBuffer.buffer, imageBuffer.size);
    outData += imageBuffer.size;


    reinterpret_cast<MemcardPhotoHeader *>(mpHeaderBuffer)->mBinaryDataSize = curChunk - mpDataBuffer;
    reinterpret_cast<MemcardPhotoHeader *>(mpHeaderBuffer)->mVersion = kPhotoVersion;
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

        // The same quality search again for the cache drive copy.
        quality = kPhotoJpegQuality;
        ScratchBuffer.size = kPhotoMaxImageSize;
        ScratchBuffer.buffer = allocator->Alloc(kPhotoMaxImageSize, "MEMCARD::FULLPHOTO", 0);
        writeFailed = true;
        for (bOK = true;
             quality > 0 && writeFailed; quality -= kPhotoJpegQualityStep)
        {
            bOK = JPEG::WriteJPEG(image, *allocator, quality, ScratchBuffer, false);

            if (ScratchBuffer.size < kPhotoMaxImageSize)
            {
                writeFailed = false;
            }
        }
        XCORE_ASSERT(bOK);
        allocator->Free(ScratchBuffer.buffer, kPhotoMaxImageSize);


        JPEG::WriteJPEG(mCacheFilePath, image, *allocator, quality);

        JPEG::tImageData thumbImage;
        thumbImage.width = kPhotoThumbWidth;
        thumbImage.height = Get169Height(thumbImage.width);
        thumbImage.rowpitch = thumbImage.width * (image.bpp >> 3);
        thumbImage.bpp = image.bpp;
        thumbImage.data = allocator->Alloc(thumbImage.width * thumbImage.height * 4, "thumb", 0);


        XCORE_ASSERT(Render::RenderMan::Get()->GetImageOperateMan()->ResizeJPEG( image, thumbImage ));

        char mCacheFileThumbPath[256];
        rw::core::stdc::Sprintf(mCacheFileThumbPath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgFileThumb);
        // A quality search for the thumbnail, but it compresses the full image and its result is not used: the
        // thumbnail is written at the fixed thumbnail quality (binary behaviour, kept).
        quality = kPhotoJpegQuality;
        ScratchBuffer.size = kPhotoThumbBufferSize;
        ScratchBuffer.buffer = allocator->Alloc(kPhotoThumbBufferSize, "MEMCARD::FULLPHOTO", 0);
        writeFailed = true;
        for (bOK = true;
             quality > 0 && writeFailed; quality -= kPhotoJpegQualityStep)
        {
            bOK = JPEG::WriteJPEG(image, *allocator, quality, ScratchBuffer, false);

            if (ScratchBuffer.size < kPhotoThumbBufferSize)
            {
                writeFailed = false;
            }
        }
        XCORE_ASSERT(bOK);
        allocator->Free(ScratchBuffer.buffer, kPhotoThumbBufferSize);


        JPEG::WriteJPEG(mCacheFileThumbPath, thumbImage, *allocator, kPhotoThumbJpegQuality);

        allocator->Free(thumbImage.data, thumbImage.width * thumbImage.height * 4);
    }

    allocator->Free(imageBuffer.buffer, imageBuffer.size); // FE category buffer, freed through the memory card allocator (binary behaviour)
}

// 0x838DE9A0
void MemcardPhoto::PopulateHeaderGameData()
{
    // Shrinks the replay's photo to a 16:9 thumbnail and stores it in the header as a JPEG.
    BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
    JPEG::tImageData image = replayBackEnd->GetPhotoImageData();
    JPEG::tImageBuffer imageBuffer;

    xcore::Allocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_FE);

    JPEG::tImageData thumbImage;
    thumbImage.width = kPhotoThumbWidth;
    thumbImage.height = Get169Height(thumbImage.width);
    thumbImage.rowpitch = thumbImage.width * (image.bpp >> 3);
    thumbImage.bpp = image.bpp;
    thumbImage.data = allocator->Alloc(thumbImage.width * thumbImage.height * 4, "thumb", 0);


    XCORE_ASSERT(Render::RenderMan::Get()->GetImageOperateMan()->ResizeJPEG( image, thumbImage ));
    imageBuffer.size = kPhotoThumbBufferSize;
    imageBuffer.buffer = TheXAllocator::Get().GetCoreAllocator(kMemCategory_FE).Alloc(kPhotoThumbBufferSize, "BE::MagazineCover", 0);

    bool bOK = JPEG::WriteJPEG(thumbImage, *allocator, kPhotoThumbJpegQuality, imageBuffer, false);
    XCORE_ASSERT(bOK);

    allocator->Free(thumbImage.data, thumbImage.width * thumbImage.height * 4);

    XCORE_PRINT("FE", "REFERENCE - IMAGE THUMB SIZE WAS %d\n", imageBuffer.size);
    XCORE_ASSERT_MSG(static_cast<int>(imageBuffer.size) < kPhotoThumbBufferSize, "IMAGE BUFFER SIZE WAS %d and IMAGE SIZE ALLOCATED WAS %d. !!!BUFFER NOT BIG ENOUGH!!!\n", imageBuffer.size, kPhotoThumbBufferSize);


    reinterpret_cast<MemcardPhotoHeader *>(mpHeaderBuffer)->mCompressedThumbnailSize = imageBuffer.size;
    rw::core::stdc::MemCopy(reinterpret_cast<MemcardPhotoHeader *>(mpHeaderBuffer)->mCompressedThumbnail, imageBuffer.buffer, imageBuffer.size);

    allocator->Free(imageBuffer.buffer, imageBuffer.size);
}


/// Load of the thumbnail: decodes the header's thumbnail and writes it to the cache drive as <file name>THUMB.JPG.
// 0x838DEC40
void MemcardPhoto::CreateThumbnailOnLoadHelper()
{
    // The thumbnail is decoded with the FE allocator, written with the memory card one.


    xcore::Allocator *coreAllocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard);


    xcore::Allocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_FE);


    JPEG::tImageBuffer imageBuffer;
    imageBuffer.size = reinterpret_cast<MemcardPhotoHeader *>(mpHeaderBuffer)->mCompressedThumbnailSize;
    imageBuffer.buffer = reinterpret_cast<MemcardPhotoHeader *>(mpHeaderBuffer)->mCompressedThumbnail;


    JPEG::tImageData thumbImage;
    JPEG::ReadJPEG((const char *)imageBuffer.buffer, imageBuffer.size, thumbImage, *allocator, true);



    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {
        eastl::string nonPrefixName(GetFilename());


        char jpgFileThumb[256] = "";
        strcpy(jpgFileThumb, nonPrefixName.c_str());
        strcat(jpgFileThumb, "THUMB.JPG");
        char mCacheFileThumbPath[256];
        rw::core::stdc::Sprintf(mCacheFileThumbPath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgFileThumb);
        JPEG::WriteJPEG(mCacheFileThumbPath, thumbImage, *coreAllocator, kPhotoThumbJpegQuality);
    }


    allocator->Free(thumbImage.data, thumbImage.width * thumbImage.height * 4);
}
/// Load of the full photo for the cache drive: decodes the saved photo and writes it there as <file name>.JPG.
// 0x838DEE08
void MemcardPhoto::WriteFullImageToHardDrive()
{



    xcore::Allocator *coreAllocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard);




    JPEG::tImageBuffer imageBuffer;
    imageBuffer.size = kPhotoMaxImageSize;
    imageBuffer.buffer = TheXAllocator::Get().GetCoreAllocator(kMemCategory_FE).Alloc(kPhotoMaxImageSize, "FullCompressedPhoto", 0);


    char *inData = mpDataBuffer;


    rw::core::stdc::MemCopy(&imageBuffer.size, inData, sizeof(imageBuffer.size));
    inData += sizeof(imageBuffer.size);

    rw::core::stdc::MemCopy(imageBuffer.buffer, inData, imageBuffer.size);
    inData += imageBuffer.size;


    xcore::Allocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_FE);
    JPEG::tImageData fullImage;
    JPEG::ReadJPEG((const char *)imageBuffer.buffer, imageBuffer.size, fullImage, *allocator, true);


    allocator->Free(imageBuffer.buffer, imageBuffer.size);


    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {

        eastl::string nonPrefixName(GetFilename());
        char jpgFile[256] = "";
        strcpy(jpgFile, nonPrefixName.c_str());
        strcat(jpgFile, ".JPG");


        char mCacheFilePath[256];
        rw::core::stdc::Sprintf(mCacheFilePath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgFile);

        JPEG::WriteJPEG(mCacheFilePath, fullImage, *coreAllocator, kPhotoJpegQuality);
    }


    allocator->Free(fullImage.data, fullImage.width * fullImage.height * 4);
}
/// Full load: decodes the saved photo, writes it to the cache drive as <file name>.JPG, shows it in the front end's
/// picture and opens the replay state's saved photo viewer on it.
// 0x838DF070
void MemcardPhoto::CreateFullImageOnLoadHelper()
{



    xcore::Allocator *coreAllocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard);




    JPEG::tImageBuffer imageBuffer;
    imageBuffer.size = kPhotoMaxImageSize;
    imageBuffer.buffer = TheXAllocator::Get().GetCoreAllocator(kMemCategory_FE).Alloc(kPhotoMaxImageSize, "FullCompressedPhoto", 0);


    char *inData = mpDataBuffer;


    rw::core::stdc::MemCopy(&imageBuffer.size, inData, sizeof(imageBuffer.size));
    inData += sizeof(imageBuffer.size);

    rw::core::stdc::MemCopy(imageBuffer.buffer, inData, imageBuffer.size);
    inData += imageBuffer.size;


    xcore::Allocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_FE);
    JPEG::tImageData fullImage;
    JPEG::ReadJPEG((const char *)imageBuffer.buffer, imageBuffer.size, fullImage, *allocator, true);


    allocator->Free(imageBuffer.buffer, imageBuffer.size);


    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {

        eastl::string nonPrefixName(GetFilename());
        char jpgFile[256] = "";
        strcpy(jpgFile, nonPrefixName.c_str());
        strcat(jpgFile, ".JPG");


        char mCacheFilePath[256];
        rw::core::stdc::Sprintf(mCacheFilePath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgFile);

        JPEG::WriteJPEG(mCacheFilePath, fullImage, *coreAllocator, kPhotoJpegQuality);
    }

    // Show the photo full screen (640x360) in the front end's picture.
    FE::FrontEndPicture *fePic = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetPicture();
    fePic->Reset();


    fePic->AddPicture(new (kMemCategory_FE, "FEMediaBrowserMyPhotosJPEGTexture", 0) FE::FEMediaBrowserJPEGTextureFromImage(&fullImage, 640.0f, 360.0f));



    fePic->Setup(1);


    allocator->Free(fullImage.data, fullImage.width * fullImage.height * 4);




    BackEndState_Replay *replay = (BackEndState_Replay *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay);
    if (TheBackEndStateManager::Instance().GetState() != FE::eSk8HUDState_Replay)
    {
        sBEStateInfo beInfo;
        beInfo.mbKeepPrevious = true; // the current state stays loaded under the replay state

        replay->SetReplayBar(BackEndState_Replay::eReplayType_MYMEDIA_MYSAVEDPHOTO);

        TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_Replay, beInfo);
    }

    replay->UnlockPhotoSwitching();
}

} // namespace Memcard
} // namespace EA
