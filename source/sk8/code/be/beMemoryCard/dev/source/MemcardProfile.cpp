// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Memcard::MemcardProfile: saving and loading the player profile (every registered IMemcardSavable's chunk).
#include "be/beMemoryCard/dev/include/memcardprofile.hpp"
#include "be/beMemoryCard/dev/include/digitalsig.h"
#include "be/beMemoryCard/dev/include/imemcardsavable.hpp"
#include "be/beMemoryCard/dev/include/memcardchunk.hpp"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/beMemoryCard/dev/include/sk8memcardinterface.hpp"
#include "be/be_profile.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/main/bestate_mainmenu.h"
#include "Localizer/localizer.hpp"
#include "xcore/impl/print.h"
#include <stdio.h>

namespace EA {
namespace Memcard {
eastl::vector<IMemcardSavable *,eastl::allocator> MemcardProfile::sSavables;

// 0x838DBEA8
void MemcardProfile::SaveData()
{
    InitSaveData();
    InitSaveInfo();
}
/// Save finished: marks the profile saved, tells the front end and ends a profile change in the main menu.
// 0x838DBED8
void MemcardProfile::OnSaveDone(const char *entryName)
{
    if (MemcardManager::Get() != NULL)
    {
        MemcardManager::Get()->SetProfileSavedStatus(1);
    }
    DeleteDataBuffers();
    DeleteSaveInfo();

    XCORE_ASSERT(MemcardManager::Get()->GetFeMemcardInterface());
    MemcardManager::Get()->GetFeMemcardInterface()->OnSaveDone(entryName);

    Sk8::BackEndState_MainMenu *be_mm = static_cast<Sk8::BackEndState_MainMenu *>(
        Sk8::TheBackEndStateManager::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_MainMenu));
    if (be_mm->IsProfileChanging())
    {
        be_mm->ProfileChanged();
    }
}

enum { kProfileVersion = 2, kProfileFilenamePrefixLength = 6 }; ///< Header version LoadData accepts; length of "ALIAS_".
// 0x838DBFA8
void MemcardProfile::LoadData()
{
    Sk8IFEMemcard::Get()->GetCurrentlyActiveProfile()->ResetToDefault();
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    profileBackEnd->ResetProfile();

    MemcardManager::Get()->SetProfileLoaded(0);
    MemcardManager::Get()->SetProfileSavedStatus(0);

    if (mpDataBuffer == NULL)
    {
        XCORE_ASSERT_MSG(false, "there is no data to load");
        return;
    }

    unsigned int size = GetSaveSize();
    char *endOfBuffer = mpDataBuffer + size;
    MemcardChunk *curChunk = reinterpret_cast<MemcardChunk *>(mpDataBuffer + sizeof(DigitalSig));

    SortSavables();

    if (mDontLoad) // the file was read for its header only
    {
        return;
    }

    // Files of an older save version or another data version are not loaded.
    int IsMemcardVersioningEnabled = 1;
    if (IsMemcardVersioningEnabled)
    {
        if (reinterpret_cast<MemcardProfileHeader *>(mpHeaderBuffer)->mVersion != kProfileVersion)
        {

            XCORE_PRINT("FE", "WARNING: Memcard file is out of date and is not being loaded!\n");
            return;
        }

        if (reinterpret_cast<MemcardProfileHeader *>(mpHeaderBuffer)->mDataVersion != MemcardManager::Get()->GetFeMemcardInterface()->GetDataVersionNumber())
        {
            XCORE_PRINT("FE", "WARNING: The version changed so the memcard file is not being loaded!\n");
            return;
        }
    }

    char *endOfBinaryData = mpDataBuffer + reinterpret_cast<MemcardProfileHeader *>(mpHeaderBuffer)->mBinaryDataSize;

    XCORE_ASSERT(endOfBinaryData <= endOfBuffer);

    // Step into the root chunk.
    curChunk = reinterpret_cast<MemcardChunk *>(curChunk->GetData());

    IMemcardSavable **pointIter = sSavables.begin();

    // The first chunk holds the memory card save version (read through the first savable).
    int dataVersion = (*pointIter)->LoadMemcardSaveVersion(curChunk, endOfBuffer);
    curChunk = curChunk->GetNext();

    if (dataVersion == MemcardManager::Get()->GetMemcardManagerSaveVersion())
    {
        for (; pointIter != sSavables.end(); ++pointIter)
        {
            // The savable's name hash as text (formatted, never used).
            char curSavableNameHash[32];
            sprintf(curSavableNameHash, "%u", (*pointIter)->GetNameHash());
            if ((*pointIter)->CanLoadData(curChunk))
            {
                (*pointIter)->LoadFromBuffer(curChunk, endOfBuffer);
            }
            curChunk = curChunk->GetNext();
        }
    }
    else
    {
        for (; pointIter != sSavables.end(); ++pointIter)
        {
            (*pointIter)->DefaultData();
        }
        profileBackEnd->SetProfileName(mpFilename + kProfileFilenamePrefixLength);
    }

    MemcardManager::Get()->SetProfileLoaded(1);
    MemcardManager::Get()->SetProfileSavedStatus(1);
}













/// Load finished: tells the front end and ends the profile change in the main menu.
// 0x838DC338
void MemcardProfile::OnLoadDone(const char *entryName)
{
    DeleteDataBuffers();
    XCORE_ASSERT(MemcardManager::Get()->GetFeMemcardInterface());
    MemcardManager::Get()->GetFeMemcardInterface()->OnLoadDone(entryName);

    Sk8::BackEndState_MainMenu *be_mm = static_cast<Sk8::BackEndState_MainMenu *>(
        Sk8::TheBackEndStateManager::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_MainMenu));
    be_mm->ProfileChanged();
}

/// Delete finished: forgets the active profile when it was the deleted entry.
// 0x838DC3D0
void MemcardProfile::OnDeleteDone(const char *entryName)
{
    if (MemcardManager::Get()->IsCurrentActiveProfile(entryName))
    {
        MemcardManager::Get()->DeleteCurrentActiveProfile();
    }
}

/// Save or load failed: ends a profile change in the main menu and frees the buffers.
// 0x838DC448
void MemcardProfile::OnFailed()
{
    Sk8::BackEndState_MainMenu *be_mm = static_cast<Sk8::BackEndState_MainMenu *>(
        Sk8::TheBackEndStateManager::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_MainMenu));
    if (be_mm->IsProfileChanging())
    {
        be_mm->ProfileChanged();
    }

    DeleteDataBuffers();
    DeleteSaveInfo();
}

/// Allocates the buffers, names the file after the profile and writes the save data.
// 0x838DC4A8
void MemcardProfile::InitSaveData()
{
    CreateDataBuffers();

    InitFilename(MemcardManager::Get()->GetFeMemcardInterface()->GetProfileName());

    GenerateSaveData();
}

/// Save size (4 MB) and the Localizer label hash of the save type's display name (names reconstructed).
enum { kProfileSaveSize = 4 * 1024 * 1024, kLocIdSaveTypeProfile = 0xAE07B73F };

// 0x838DC508
unsigned int MemcardProfile::GetHeaderSize() const
{
    return sizeof(MemcardProfileHeader);
}

// 0x838DC518
unsigned int MemcardProfile::GetSaveSize() const
{
    return kProfileSaveSize;
}

// 0x838DC528
const char *MemcardProfile::GetSaveTypePrefix() const
{
    return "ALIAS";
}

// 0x838DC538
int MemcardProfile::GetSaveType()
{
    return SAVETYPE_PROFILE;
}

/// Accepts every loaded file: the digital signature is copied out but not checked.
// 0x838DC548
RealmcIface::DataStatus MemcardProfile::CheckLoadedData(const char *data)
{
    if (data != NULL)
    {
        DigitalSig loadedSig;
        rw::core::stdc::MemCopy(&loadedSig, data, sizeof(DigitalSig));
    }

    return RealmcIface::DATA_OK;
}

/// The savables need no sorting: only the flag is set.
// 0x838DC598
void MemcardProfile::SortSavables()
{
    if (mSavablesSorted) return;
    mSavablesSorted = true;
}

// 0x838DC5C0
const char *MemcardProfile::GetSaveTypeName() const
{
    return EA::Localizer::LocalizerManager::GetPackedString(kLocIdSaveTypeProfile, true);
}

/// Writes the save data: the (zeroed) signature, then a root chunk holding the save version chunk and one chunk
/// per savable; the header gets the data offset, version and profile details.
// 0x838DC5F0
void MemcardProfile::GenerateSaveData()
{
    unsigned int size = GetSaveSize();
    char *startSig = mpDataBuffer;
    char *endSig = startSig + sizeof(DigitalSig);
    char *endOfBuffer = mpDataBuffer + size;
    rw::core::stdc::MemFill8(mpDataBuffer, 0, size);

    MemcardChunk *curChunk = reinterpret_cast<MemcardChunk *>(endSig);

    reinterpret_cast<MemcardProfileHeader *>(mpHeaderBuffer)->mBinaryDataSize = reinterpret_cast<char *>(curChunk) - mpDataBuffer;
    reinterpret_cast<MemcardProfileHeader *>(mpHeaderBuffer)->mVersion = kProfileVersion;
    PopulateHeaderGameData();

    MemcardChunk *pStartOfSaveData = curChunk;
    pStartOfSaveData->SetID("MEMCARD_ROOT");
    pStartOfSaveData->SetIsNestedChunk(true);
    curChunk = reinterpret_cast<MemcardChunk *>(curChunk->GetData());

    // The first savable also writes the memory card save version chunk.
    IMemcardSavable **pointIter = sSavables.begin();
    for (curChunk = (*pointIter)->SaveMemcardSaveVersion(curChunk, endOfBuffer);
         pointIter != sSavables.end(); ++pointIter)
    {
        curChunk = (*pointIter)->SaveToBuffer(curChunk, endOfBuffer);
    }

    // The root chunk's size: everything after its own chunk header.
    pStartOfSaveData->SetSize(reinterpret_cast<char *>(curChunk) - reinterpret_cast<char *>(pStartOfSaveData) - sizeof(MemcardChunk));
}

/// Fills the profile header: data version, profile name and the hero / anti-hero path values (fixed at 50 and 25).
// 0x838DC760
void MemcardProfile::PopulateHeaderGameData()
{
    reinterpret_cast<MemcardProfileHeader *>(mpHeaderBuffer)->mDataVersion = MemcardManager::Get()->GetFeMemcardInterface()->GetDataVersionNumber();

    const char *profileName = MemcardManager::Get()->GetFeMemcardInterface()->GetProfileName();
    rw::core::stdc::StringCopy(reinterpret_cast<MemcardProfileHeader *>(mpHeaderBuffer)->mProfileName, profileName);

    reinterpret_cast<MemcardProfileHeader *>(mpHeaderBuffer)->mHeroPath = 50.0f;
    reinterpret_cast<MemcardProfileHeader *>(mpHeaderBuffer)->mAntiHeroPath = 25.0f;
}












/**
  \brief Registers a savable with the profile; its name hash must be unique.
  \param pSavable  The savable.
*/
// 0x838DC820
void MemcardProfile::AddSavable(IMemcardSavable *pSavable)
{
    IMemcardSavable **pointIter;

    XCORE_ASSERT(pSavable != 0);
    for (pointIter = sSavables.begin();
         pointIter != sSavables.end(); ++pointIter)
    {


        XCORE_ASSERT(pSavable != 0);
        XCORE_ASSERT_MSG(pSavable->GetNameHash() != (*pointIter)->GetNameHash(), "ERROR: IMemcardSavable already exists with the same name hash!\n");
    }

    sSavables.push_back(pSavable);
}

/// Resets every savable to its default data.
// 0x838DC928
void MemcardProfile::ResetToDefault()
{
    IMemcardSavable **pointIter;

    for (pointIter = sSavables.begin();
         pointIter != sSavables.end(); ++pointIter)
    {
        (*pointIter)->DefaultData();
    }
}

} // namespace Memcard
} // namespace EA
