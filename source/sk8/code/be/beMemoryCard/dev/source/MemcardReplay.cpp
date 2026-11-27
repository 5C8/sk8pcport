// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Memcard::MemcardReplay: saving and loading a recorded replay (data, thumbnail and timeline keyframes).
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/beMemoryCard/dev/include/memcardreplay.hpp"
#include "be/be_profile.h"
#include "be/be_replay.h"
#include "be/be_stats.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/replay/bestate_replay.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "be/bestates/sidekick/mediasave/bestate_replaysave.h"
#include "dataman/dataman.h"
#include "main/flow/flowman.h"
#include "main/flow/flowmessages.h"
#include "main/hdcacheman.h"
#include "main/simpres/datasysman.h"
#include "main/sk8appman.h"
#include "recipes/characterrecipeloader.h"
#include "render/imageoperateman.h"
#include "render/jpeg.h"
#include "render/renderman.h"
#include "Util/ByteStream.h"
#include "Localizer/localizer.hpp"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/singletons/thexallocator.h"
#include "xcore/impl/print.h"
#include <string.h>
#include <xtl.h>
using namespace Sk8;

namespace {
/// Height of a 16:9 image width pixels wide.
inline unsigned int Get169Height(unsigned int width)
{
    return 9 * width / 16;
}

cVarBoolRef kbSerializeReplay("FE", "kbSerializeReplay", "REPLAY - Serialize and save replays", true, NULL);
cVarBoolRef kbDeserializeReplay("FE", "kbDeserializeReplay", "REPLAY - Deserialize and load replays", true, NULL);
}

namespace EA {
namespace Memcard {

/// Replay save constants (names reconstructed): data version, save size, serialization block, thumbnail and JPEG quality search,
/// cache drive scratch buffer and thumbnail quality on load, Localizer label hash of the save type's display name.
enum { kReplayVersion = 2, kReplaySaveSize = 10 * 1024 * 1024, kReplaySerializeBlockSize = 64 * 1024,
       kReplayThumbWidth = 175, kReplayJpegQuality = 75, kReplayJpegQualityStep = 10, kReplayThumbBufferSize = 15360,
       kReplayCacheScratchSize = 150 * 1024, kReplayLoadThumbJpegQuality = 70, kLocIdSaveTypeReplay = 0x2FCF775B };

// 0x838DC9A8
void MemcardReplay::SaveData()
{
    InitSaveData();
    InitSaveInfo();
}
/// Save finished: tells the front end, adds the replay to the media browser and stats, closes the save screen.
// 0x838DC9D8
void MemcardReplay::OnSaveDone(const char *entryName)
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
    profileBackEnd->AddBrowserFile(BE::ProfileBackEnd::eBrowserMode_Replays,
                                   GetFilename(), GetwFilename(), profileBackEnd->GetProfileName(),
                                   0, 0, 0,
                                   LocalSysTime.wDay, LocalSysTime.wMonth, LocalSysTime.wYear);

    profileBackEnd->AddMediaStringAppendsVal(BE::ProfileBackEnd::eBrowserMode_Replays);

    BE::StatsBackEnd *statsBackEnd = (BE::StatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS);
    statsBackEnd->UpdateStats(BE::StatsBackEnd::eStatistic_Replay_Saved, 1.0f, false);

    BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
    replayBackEnd->FreePhotoBuffer();

    TheBackEndStateManager::Instance().PopState();
}
/// Loads the save data: makes the thumbnail only (mDontLoad) or loads the replay itself.
// 0x838DCB40
void MemcardReplay::LoadData()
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
        if (reinterpret_cast<MemcardReplayHeader *>(mpHeaderBuffer)->mVersion != kReplayVersion)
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
/// Load finished: frees the buffers and tells the front end.
// 0x838DCC40
void MemcardReplay::OnLoadDone(const char *entryName)
{


    DeleteDataBuffers();
    XCORE_ASSERT(MemcardManager::Get()->GetFeMemcardInterface());
    MemcardManager::Get()->GetFeMemcardInterface()->OnLoadDone(entryName);
}
/// Delete finished: removes the selected replay from the replays list.
// 0x838DCCC0
void MemcardReplay::OnDeleteDone(const char *entryName)
{
    DeleteDataBuffers();
    DeleteSaveInfo();

    StateManagerBackEnd &be = TheBackEndStateManager::Instance();
    BackEndState_Sidekick *be_sk = (BackEndState_Sidekick *)be.GetBackEndState(FE::eSk8HUDState_Sidekick);
    be_sk->DeleteSetMediaIndex(BE::ProfileBackEnd::eBrowserMode_Replays);
}
/// Operation failed: frees the buffers and cancels the replay save screen if it is up.
// 0x838DCD18
void MemcardReplay::OnFailed()
{
    DeleteDataBuffers();
    DeleteSaveInfo();

    if (TheBackEndStateManager::Instance().GetState() == FE::eSk8HUDState_ReplaySave)
    {
        BackEndState_ReplaySave *be_rs = (BackEndState_ReplaySave *)TheBackEndStateManager::Instance().GetActiveState();
        be_rs->ExecuteCancel();
    }
}
/// Allocates the buffers, builds the wide file name and fills the save data.
// 0x838DCD80
void MemcardReplay::InitSaveData()
{
    CreateDataBuffers();
    InitWFilename();
    GenerateSaveData();
}

// 0x838DCDB8
unsigned int MemcardReplay::GetHeaderSize() const
{
    return sizeof(MemcardReplayHeader);
}

// 0x838DCDC8
unsigned int MemcardReplay::GetSaveSize() const
{
    return kReplaySaveSize;
}

// 0x838DCDD8
const char *MemcardReplay::GetSaveTypePrefix() const
{
    return "REPLY";
}

// 0x838DCDE8
int MemcardReplay::GetSaveType()
{
    return SAVETYPE_REPLAY;
}

// 0x838DCDF8
void MemcardReplay::SortSavables()
{
    if (mSavablesSorted) return;
    mSavablesSorted = true;
}

// 0x838DCE20
const char *MemcardReplay::GetSaveTypeName() const
{
    return EA::Localizer::LocalizerManager::GetPackedString(kLocIdSaveTypeReplay, true);
}

// 0x838DCE50
void MemcardReplay::GenerateSaveData()
{
    // The save data: the replay's start position, the character recipes, then the replay serialized in blocks.
    unsigned int size = GetSaveSize();
    char *startSig = mpDataBuffer;
    char *endSig = startSig + 16;
    rw::core::stdc::MemFill8(mpDataBuffer, 0, size);

    char *curChunk = endSig;

    int serializedsize = 0;
    int lastserializedsize = -1;

    eastl::vector<eastl::pair<int, void *> > OutputData;


    BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
    BackEndState_Replay *replay = (BackEndState_Replay *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay);

    DataSystem::Serialization::Serializer outser(SK8App->GetDataSysMan().GetDataMan(), replayBackEnd->GetStartReplayFrame(), replayBackEnd->GetEndReplayFrame());


    char *outData = mpDataBuffer;


    xcore::Allocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard);
    void *recipeData = NULL;
    unsigned int recipeDataSize = 0;
    Schema::CharacterRecipeLoader::SaveRecipes(&recipeData, &recipeDataSize, allocator);

    ByteStream bs;
    bs.Attach(outData, size);

    // The replay starts from the player's initial position.
    rw::math::vpu::Vector3 positionVec = replay->GetInitialReplayPlayerPosition();
    bs.Write<float>(positionVec.GetX());
    bs.Write<float>(positionVec.GetY());
    bs.Write<float>(positionVec.GetZ());

    // The recipes: their size, then their bytes.
    bs.Write(recipeDataSize);


    bs.WriteBytes(static_cast<const char *>(recipeData), recipeDataSize);


    outData += bs.GetPos();
    serializedsize += bs.GetPos();


    if (recipeData != NULL)
    {
        allocator->Free(recipeData, 0);
    }

    if (kbSerializeReplay)
    {
        // Until nothing is left; a replay larger than the save asserts forever (binary behaviour, kept).
        while (lastserializedsize != 0)
        {
            if (serializedsize >= static_cast<int>(GetSaveSize()))
            {
                XCORE_ASSERT_MSG(serializedsize < static_cast<int>(GetSaveSize()), "REPLAY IS LARGER THAN BUFFER :(");
            }
            else
            {
                int outDataSize = kReplaySerializeBlockSize;
                lastserializedsize = outser.Serialize(outData, outDataSize);
                if (lastserializedsize > 0)
                {
                    OutputData.push_back(eastl::pair<int, void *>(lastserializedsize, outData));
                    outData += lastserializedsize;
                    serializedsize += lastserializedsize;
                }
            }
        }
    }

    XCORE_PRINT("FE", "*\tSerialization %d buffers used %d bytes total\n", OutputData.size(), serializedsize);


    reinterpret_cast<MemcardReplayHeader *>(mpHeaderBuffer)->mBinaryDataSize = curChunk - mpDataBuffer;
    reinterpret_cast<MemcardReplayHeader *>(mpHeaderBuffer)->mVersion = kReplayVersion;

    PopulateHeaderGameData();
}

// 0x838DD218
void MemcardReplay::PopulateHeaderGameData()
{
    // The timeline keyframes and a 16:9 JPEG thumbnail of the replay's photo (also put on the cache drive).
    BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
    BE::ReplayEditingTimeline *replayTimeline = replayBackEnd->GetReplayTimeline();

    BE::tBasicKeyframes basicKeyframes;
    replayTimeline->GetBasicKeyframes(basicKeyframes);
    reinterpret_cast<MemcardReplayHeader *>(mpHeaderBuffer)->mBasicKeyframeUnopt = basicKeyframes;

    JPEG::tImageData image = replayBackEnd->GetPhotoImageData();

    xcore::Allocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_BE);

    JPEG::tImageData thumbImage;
    thumbImage.width = kReplayThumbWidth;
    thumbImage.height = Get169Height(thumbImage.width);
    thumbImage.rowpitch = thumbImage.width * (image.bpp >> 3);
    thumbImage.bpp = image.bpp;
    thumbImage.data = allocator->Alloc(thumbImage.width * thumbImage.height * 4, "thumb", 0);


    XCORE_ASSERT(Render::RenderMan::Get()->GetImageOperateMan()->ResizeJPEG( image, thumbImage ));


    JPEG::tImageBuffer imageBuffer;
    imageBuffer.size = kReplayThumbBufferSize;
    imageBuffer.buffer = TheXAllocator::Get().GetCoreAllocator(kMemCategory_BE).Alloc(kReplayThumbBufferSize, "BE::MagazineCover", 0);

    // Find the highest quality (in steps of 10) whose JPEG fits the header. The step is taken once more after the
    // thumbnail fits, so the quality used below is one step lower than the one that fitted (binary behaviour, kept).
    int quality = kReplayJpegQuality;
    JPEG::tImageBuffer ScratchBuffer;
    bool writeFailed = true;
    bool bOK = true;
    ScratchBuffer.size = kReplayThumbBufferSize;
    ScratchBuffer.buffer = allocator->Alloc(kReplayThumbBufferSize, "MEMCARD::FULLPHOTO", 0);
    for (; quality > 0 && writeFailed; quality -= kReplayJpegQualityStep)
    {
        bOK = JPEG::WriteJPEG(thumbImage, *allocator, quality, ScratchBuffer, false);

        if (ScratchBuffer.size < kReplayThumbBufferSize)
        {
            writeFailed = false;
        }
    }
    XCORE_ASSERT(bOK);
    allocator->Free(ScratchBuffer.buffer, kReplayThumbBufferSize);


    bOK = JPEG::WriteJPEG(thumbImage, *allocator, quality, imageBuffer, false);
    XCORE_ASSERT(bOK);


    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {

        eastl::string nonPrefixName(GetFilename());
        char jpgFileThumb[256] = "";
        strcpy(jpgFileThumb, nonPrefixName.c_str());
        strcat(jpgFileThumb, "THUMB.JPG");
        char mCacheFileThumbPath[256];
        rw::core::stdc::Sprintf(mCacheFileThumbPath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgFileThumb);

        // The same quality search again; its scratch buffer is allocated with kReplayCacheScratchSize bytes but
        // given as kReplayThumbBufferSize (binary behaviour, kept).
        quality = kReplayJpegQuality;
        ScratchBuffer.size = kReplayThumbBufferSize;
        ScratchBuffer.buffer = allocator->Alloc(kReplayCacheScratchSize, "MEMCARD::FULLPHOTO", 0);
        writeFailed = true;
        bOK = true;
        for (; quality > 0 && writeFailed; quality -= kReplayJpegQualityStep)
        {
            bOK = JPEG::WriteJPEG(thumbImage, *allocator, quality, ScratchBuffer, false);

            if (ScratchBuffer.size < kReplayThumbBufferSize)
            {
                writeFailed = false;
            }
        }
        XCORE_ASSERT(bOK);
        allocator->Free(ScratchBuffer.buffer, kReplayCacheScratchSize);

        JPEG::WriteJPEG(mCacheFileThumbPath, thumbImage, *allocator, quality);


        XCORE_PRINT("FE", "REFERENCE - IMAGE THUMB SIZE WAS %d\n", imageBuffer.size);
        XCORE_ASSERT_MSG(static_cast<int>(imageBuffer.size) < kReplayThumbBufferSize, "IMAGE BUFFER SIZE WAS %d and IMAGE SIZE ALLOCATED WAS %d. !!!BUFFER NOT BIG ENOUGH!!!\n", imageBuffer.size, kReplayThumbBufferSize);
    }


    allocator->Free(thumbImage.data, thumbImage.width * thumbImage.height * 4);


    reinterpret_cast<MemcardReplayHeader *>(mpHeaderBuffer)->mCompressedThumbnailSize = imageBuffer.size;
    rw::core::stdc::MemCopy(reinterpret_cast<MemcardReplayHeader *>(mpHeaderBuffer)->mCompressedThumbnail, imageBuffer.buffer, imageBuffer.size);


    allocator->Free(imageBuffer.buffer, 0);
}
/// Load of the thumbnail only: decodes the header's thumbnail and writes it to the cache drive as <file name>THUMB.JPG.
// 0x838DD7E0
void MemcardReplay::CreateThumbnailOnLoadHelper()
{
    // The thumbnail is decoded with the BE allocator but freed with the memory card one (binary behaviour, kept).


    xcore::Allocator *coreAllocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Memcard);


    unsigned int thumbsize = reinterpret_cast<MemcardReplayHeader *>(mpHeaderBuffer)->mCompressedThumbnailSize;
    xcore::Allocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_BE);

    JPEG::tImageData thumbImage;
    JPEG::ReadJPEG(reinterpret_cast<MemcardReplayHeader *>(mpHeaderBuffer)->mCompressedThumbnail, thumbsize, thumbImage, *allocator, true);


    if (SK8App->GetHDCacheMan().IsCacheDriveAvailable())
    {

        eastl::string nonPrefixName(GetFilename());

        char jpgFileThumb[256] = "";
        strcpy(jpgFileThumb, nonPrefixName.c_str());
        strcat(jpgFileThumb, "THUMB.JPG");

        char mCacheFileThumbPath[256];
        rw::core::stdc::Sprintf(mCacheFileThumbPath, "%s%s", SK8App->GetHDCacheMan().GetCacheHardDrivePath(), jpgFileThumb);
        JPEG::WriteJPEG(mCacheFileThumbPath, thumbImage, *coreAllocator, kReplayLoadThumbJpegQuality);
    }


    coreAllocator->Free(thumbImage.data, thumbImage.width * thumbImage.height * 4);
}

// 0x838DD998
void MemcardReplay::LoadMediaDataOnLoadHelper()
{
    BE::ReplayBackEnd *replayBackEnd = (BE::ReplayBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_REPLAY);
    BE::ReplayEditingTimeline *replayTimeline = replayBackEnd->GetReplayTimeline();
    replayTimeline->LoadNewTimeline(reinterpret_cast<MemcardReplayHeader *>(mpHeaderBuffer)->mBasicKeyframeUnopt);

    unsigned int saveSize = GetSaveSize();
    // The start position and the recipes go into an enter-replay message.

    Flow::StateMessage_EnterReplay *msg = new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_EnterReplay();


    ByteStream bs;
    bs.Attach(mpDataBuffer, saveSize);

    bs.Read<float>(msg->mPosX);
    bs.Read<float>(msg->mPosY);
    bs.Read<float>(msg->mPosZ);



    unsigned int recipeDataSize = 0;
    bs.Read<unsigned int>(recipeDataSize);

    if (recipeDataSize != 0)
    {
        Schema::CharacterRecipeLoader::LoadRecipes(bs.GetCurrentDataPtr(), recipeDataSize, msg->mRecipesToLoad);
        bs.SetPos(bs.GetPos() + recipeDataSize);
    }

    saveSize -= bs.GetPos();
    char *inBuffer = mpDataBuffer + bs.GetPos();

    Flow::Manager &manager = SK8App->GetFlowMan();
    if (mLoadData)
    {
        // The replay data is deserialized; the enter-replay message is then neither sent nor freed (binary behaviour, kept).
        if (kbDeserializeReplay)
        {
            DataSystem::Serialization::Deserializer inser(SK8App->GetDataSysMan().GetDataMan());
            int totalSizeRead = 0;
            int dataread = 0;

            do
            {
                dataread = inser.Deserialize(inBuffer + totalSizeRead, saveSize - totalSizeRead);
                totalSizeRead += dataread;
            }
            while (dataread > 0);
        }
        manager.SendMessage(new (kMemCategory_BE, "FlowMessage", 0) Flow::StateMessage_ReplayDataLoaded());
    }
    else
    {
        manager.SendMessage(msg);
    }
}

} // namespace Memcard
} // namespace EA
