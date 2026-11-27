// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::FileUploadable and SidekickFileUploadable: uploads of a file (replay video or photo)
/// with its thumbnail, reporting the upload's progress and result through the back end's popups.

#include "netuploadable.h"

#include "be/be_online.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/replay/bestate_replay.h"
#include "fe/fe.h"
#include "xcore/impl/fileloader.h"
#include "rw/core/filesys/directory.h"

#include <string.h>

namespace Sk8 {
namespace Net {

typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > TheFileLoader;

// (Each function body starts on its line of the original file (#line), so the asserts report the
// binary's lines.)

/**
  \brief Loads the thumbnail file.
  \param data       Takes the thumbnail (from allocator).
  \param dataSize   Takes its size.
  \param allocator  The allocator of the thumbnail.
  \return           Whether a non-empty thumbnail was loaded.
*/
// 0x82CDCAF0
bool FileUploadable::GetThumbnailData(void **data, unsigned int *dataSize, xcore::Allocator &allocator)
#line 30
{
    *data = TheFileLoader::Get().SyncLoad(mThumbnailFilename.c_str(), dataSize, EA::Allocator::MEM_PERM, 16, &allocator);
    return *data != NULL && *dataSize != 0;
}

/**
  \brief The extension of the file (after its last '.').
*/
// 0x82CD1C18
const char *FileUploadable::GetContentExtension() const
#line 38
{
    const char *extension = strrchr(mFilename.c_str(), '.');
    XCORE_ASSERT(extension != NULL);
    return extension + 1;
}

/**
  \brief Opens the file (blocking) and gets its size.
  \return  Whether it opened.
*/
// 0x82CD1C88
bool FileUploadable::Open()
#line 47
{
    rw::core::filesys::AsyncOp asyncop;
    asyncop.Open(mFilename.c_str(), rw::core::filesys::AsyncOp::FOPEN_READONLY, NULL, NULL, 0);

    mHandle = asyncop.GetResultHandle();
    if (mHandle == NULL)
        return false;

    mFileSize = static_cast<unsigned int>(rw::core::filesys::GetSize(mHandle));
    return true;
}

/**
  \brief Reads part of the open file (blocking).
  \param offset  Where to read from.
  \param size    How many bytes.
  \param dest    Takes them.
  \return        Whether all of them were read.
*/
// 0x82CC7F98
bool FileUploadable::Read(unsigned int offset, unsigned int size, void *dest)
#line 66
{
    XCORE_ASSERT(mHandle != NULL);

    rw::core::filesys::AsyncOp asyncop;
    asyncop.Read(mHandle, dest, offset, size, NULL, NULL, 0);
    asyncop.Wait();

    return asyncop.GetStatus() == rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE && static_cast<unsigned int>(asyncop.GetResultSize()) == size;
}

/**
  \brief Closes the file and shows the upload's result in the replay back end state; after
         anything but an error, the render (or photo) to web flow is set up again (not in the
         downloadable demo).
  \param resultCode  How the upload ended.
*/
// 0x82CE3080
void FileUploadable::Close(UploadResult resultCode)
#line 78
{
    if (mHandle != NULL)
    {
        rw::core::filesys::AsyncOp asyncop;
        asyncop.Close(mHandle, NULL, NULL, 0);
        asyncop.Wait();
        mHandle = NULL;
    }

    BackEndState_Replay *replay = static_cast<BackEndState_Replay *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay));
    switch (resultCode)
    {
        case UR_SUCCESS:
            replay->CloseRTWPopup();
            replay->ShowUploadingDonePopup();
            break;

        case UR_CANCEL:
            replay->ShowUploadingCancelledPopup();
            break;

        case UR_NO_SERVER:
            replay->CloseRTWPopup();
            break;

        case UR_ERROR:
            replay->CloseRTWPopup();
            replay->ShowUploadingErrorPopup();
            return;
    }

    if (replay->GetLastUploadWasReplay())
    {
        if (!kbEnableDownloadableDEMO)
            replay->SetupRenderToWeb();
    }
    else if (!kbEnableDownloadableDEMO)
    {
        replay->SetupPhotoToWeb();
    }
}

/**
  \brief Opens the replay state's upload popup when the upload starts and gives the state to the
         online back end.
  \param state  The upload's stage.
  \param param  Its parameter.
*/
// 0x82CE3210
void FileUploadable::UploadStateChanged(UploadState state, int param)
#line 133
{
    if (state == US_FINDING_SERVERS)
        static_cast<BackEndState_Replay *>(TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_Replay))->OpenRTWPopup();

    static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE))->SetUploadStatus(state, param);
}

/**
  \brief Closes the file and shows the upload's result in the online back end's popups.
  \param resultCode  How the upload ended.
*/
// 0x82CC8098
void SidekickFileUploadable::Close(UploadResult resultCode)
#line 147
{
    // (SidekickFileUploadable's own mHandle, which hides FileUploadable's)
    if (mHandle != NULL)
    {
        rw::core::filesys::AsyncOp asyncop;
        asyncop.Close(mHandle, NULL, NULL, 0);
        asyncop.Wait();
        mHandle = NULL;
    }

    BE::OnlineBackEnd *online = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
    switch (resultCode)
    {
        case UR_SUCCESS:
            online->ClosePopup();
            break;

        case UR_CANCEL:
            online->ShowUploadingCancelledPopup();
            break;

        case UR_NO_SERVER:
        case UR_ERROR:
            online->ClosePopup();
            online->ShowUploadingErrorPopup();
            break;
    }
}

} // namespace Net
} // namespace Sk8
