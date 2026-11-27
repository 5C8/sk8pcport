// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Memcard::XenonMemcardManager: the Xbox 360 memory card manager (active storage device, boot check, load, delete).
#include "be/beMemoryCard/dev/include/xenonmemcardmanager.hpp"
#include "be/beMemoryCard/dev/include/fememcardinterface.hpp"
#include "be/beMemoryCard/dev/include/imemcardfile.hpp"
#include "be/beMemoryCard/dev/include/memorycardhelper.hpp"
#include "xcore/impl/memory.h"

namespace EA {
namespace Memcard {

XenonMemcardManager *XenonMemcardManager::spInstance;

// 0x838E3D08
MemcardManager *MemcardManager::CreateInstance()
{
    return new (kMemCategory_Memcard, "MemcardManager::XenonMemcardManager", EA::Allocator::MEM_PERM) XenonMemcardManager();
}


// 0x838E3D70
XenonMemcardManager::XenonMemcardManager()
    : mActiveCard(RealmcIface::CARD_ANY), mpSaveReqs(NULL)
{
    spInstance = this;
}
// 0x838E3DD8
XenonMemcardManager::~XenonMemcardManager()
{
    spInstance = NULL;
}
// 0x838E3E20
void XenonMemcardManager::BootupCheck()
{
    InitEntryNamePatterns();

    RealmcIface::SaveReq **filesToCheck = CreateSaveReqs();
    RealmcIface::SaveCheckParams saveCheck(mpFeInterface->GetNumSaveTypes(), filesToCheck);


    // No files are loaded automatically.
    mpBootupParams = new (kMemCategory_Memcard, "MEMCARD: mpBootupParams", EA::Allocator::MEM_PERM) RealmcIface::BootupCheckParams(saveCheck, 0, NULL, RealmcIface::TitleInfo::Empty());

    // The save requests are no longer needed.
    int NumOfFiles = mpFeInterface->GetNumSaveTypes();
    for (int i = 0; i < NumOfFiles; ++i)
    {
        MEMCARD_SAFE_DELETE(filesToCheck[i]);
    }
    MEMCARD_SAFE_DELETE_ARRAY(filesToCheck);

    mpIMemcard->BootupCheck(*mpBootupParams);
}
// 0x838E4030
RealmcIface::GameInfo *XenonMemcardManager::CreateGameInfo()
{
    return new (kMemCategory_Memcard, "MEMCARD: GameInfo", EA::Allocator::MEM_PERM) RealmcIface::GameInfo(mpGameTitle);
}
// 0x838E40A8
void XenonMemcardManager::CheckCard(RealmcIface::CardId id)
{
    MemcardManager::CheckCard(mActiveCard);
}
// 0x838E40E0
void XenonMemcardManager::Load(IMemcardFile *memFile)
{
    mCurFile = memFile;
    RealmcIface::EntryContentName ecName(mCurFile->GetwFilename());


    mCurFile->CreateDataBuffers();

    RealmcIface::DataBuffer header(memFile->GetHeaderSize(), mCurFile->GetHeaderBuffer());
    RealmcIface::DataBuffer body(memFile->GetSaveSize(), mCurFile->GetDataBuffer());

    RealmcIface::LoadEntryInfo toLoad(mCurFile->GetFilename(), ecName, header, body);



    // realmemcard_xenon stores the load flags without reading them.
    if ((memFile->GetSaveType() == SAVETYPE_REPLAY || memFile->GetSaveType() == SAVETYPE_PHOTO || memFile->GetSaveType() == SAVETYPE_ONLINE_PHOTO || memFile->GetSaveType() == SAVETYPE_ONLINE_FOOTAGE) && memFile->GetDontLoad())
    {
        mpIMemcard->SetMessageState(RealmcIface::MESSAGE_HIDE, RealmcIface::ID_LOAD_WARNING);
        mpIMemcard->Load(toLoad, 1, RealmcIface::TitleInfo::Empty());
    }
    else
    {
        mpIMemcard->SetMessageState(RealmcIface::MESSAGE_SHOW, RealmcIface::ID_LOAD_WARNING);
        mpIMemcard->Load(toLoad, 0, RealmcIface::TitleInfo::Empty());
    }

}
// 0x838E4318
void XenonMemcardManager::Delete(IMemcardFile *memFile)
{
    mCurFile = memFile;
    if (mCurFile != NULL)
    {
        mpIMemcard->Delete(mCurFile->GetFilename(), RealmcIface::EntryContentName(mCurFile->GetwFilename()), RealmcIface::TitleInfo::Empty());
    }
}
// 0x838E43C8
void XenonMemcardManager::DeleteDone(RealmcIface::TaskResult result, RealmcIface::CardStatus err, const char *entryName)
{
    if (err == RealmcIface::STATUS_OK && result == RealmcIface::RESULT_SUCCESS)
    {
        if (mCurFile != NULL)
        {
            mCurFile->OnDeleteDone(entryName);
        }
        else
        {
            XCORE_ASSERT_MSG(mCurFile != NULL, "No file specified for this operation");
        }

        XCORE_ASSERT(mpFeInterface);
        mpFeInterface->OnDeleteDone(entryName);
    }
    else
    {
        mpFeInterface->OnFailed(result, err);
    }
}
// 0x838E4500
void XenonMemcardManager::FindAllEntries(IMemcardFile *memFile)
{
    mpTitleInfo = new (kMemCategory_Memcard, "XenonMemcardManager::TitleInfo", EA::Allocator::MEM_PERM) RealmcIface::TitleInfo(RealmcIface::TITLE_DEFAULT);
    MemcardManager::FindAllEntries(memFile);
}
// 0x838E4588
void XenonMemcardManager::SetAutosave(RealmcIface::AutosaveState state)
{
    XCORE_ASSERT(mpIMemcard);

    RealmcIface::SaveCheckParams saveCheck(0, NULL);
    mpIMemcard->SetAutosave(state, saveCheck);
}
// 0x838E4618
void XenonMemcardManager::SetActiveCard(RealmcIface::CardId cardId)
{
    mActiveCard = cardId;
    MemcardManager::SetActiveCard(cardId);
}
// 0x838E4658
void XenonMemcardManager::CardChecked(const RealmcIface::CardInfo *info)
{
    if (info->status != RealmcIface::STATUS_OK)
    {
        SetActiveCard(RealmcIface::CARD_ANY);
    }

    XCORE_ASSERT(mpFeInterface);
    mpFeInterface->OnCardChecked(info);
}
// 0x838E46F8
void XenonMemcardManager::CardRemoved()
{
    mActiveCard = RealmcIface::CARD_ANY;
    MemcardManager::CardRemoved();
}
// 0x838E4730
bool XenonMemcardManager::IsCurrentActiveProfile(const char *entryName) const
{

    return MemcardManager::IsCurrentActiveProfile(entryName);
}
// 0x838E4760
void XenonMemcardManager::InitEntryNamePatterns()
{
    int numFileTypes = mpFeInterface->GetNumSaveTypes();
    IMemcardFile *file = NULL;
    for (int i = 0; i < numFileTypes; ++i)
    {
        file = mpFeInterface->GetIMemcardFile(i);
        file->InitFilename(MemcardManager::GetFilterForAllEntries());
    }
}

} // namespace Memcard
} // namespace EA
