// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Memcard::IMemcardFile: file names, data buffers and platform save info of a memory card save file.
#include "be/beMemoryCard/dev/include/imemcardfile.hpp"
#include "be/beMemoryCard/dev/include/fememcardinterface.hpp"
#include "be/beMemoryCard/dev/include/memorycardhelper.hpp"
#include "Localizer/localizer.hpp"
#include "rw/core/stdc/string.h"
#include "xcore/impl/print.h"

namespace EA {
namespace Memcard {

/// Localized string ids of the display name parts (Localizer label hashes): the separator, then one per save type.
enum { kLocIdSaveNameSeperator = 0x82FDB8B6, kLocIdSaveNameProfile = 0xF4C8CE77, kLocIdSaveNameReplay = 0x1AAE8793,
       kLocIdSaveNamePhoto = 0xBADAF8F0, kLocIdSaveNameOnlinePhoto = 0x9DE6FC54, kLocIdSaveNameOnlineFootage = 0x9E53EB01 };

// 0x838E2DD8
IMemcardFile::~IMemcardFile()
{
    DeleteSaveInfo();
}

// 0x838E2E10
IMemcardFile::IMemcardFile()
    : mpHeaderBuffer(NULL), mpUnalignedDataBuffer(NULL), mpDataBuffer(NULL), mpSaveInfo(NULL), mSavablesSorted(true),
      mSaveSlot(0), mDontLoad(false), mAllocator(NULL)
{
    rw::core::stdc::MemFill8(mpFilename, 0, sizeof(mpFilename));
    rw::core::stdc::MemFill8(mpwFilename, 0, sizeof(mpwFilename));
}



// 0x838E2ED0
void IMemcardFile::CreateDataBuffers()
{
    DeleteDataBuffers();

    mAllocator = TheXAllocator::Get().AcquireLargeContainerAllocator();
    if (mAllocator == NULL)
    {
        XCORE_PRINT("FE", "Error: Can't aquire memory container!\n");
        XCORE_ASSERT(false);
    }

    // Room to align the data buffer up to the next 16-byte boundary.
    unsigned int sizeofSaveBuffer = GetSaveSize() + 15;

    mpUnalignedDataBuffer = static_cast<char *>(mAllocator->Alloc(sizeofSaveBuffer, "Memcard SaveBuffer", EA::Allocator::MEM_PERM, 16, 0));
    mpDataBuffer = mpUnalignedDataBuffer;

    if (reinterpret_cast<uint32_t>(mpDataBuffer) % 16 != 0)
    {
        mpDataBuffer = reinterpret_cast<char *>((reinterpret_cast<uint32_t>(mpDataBuffer) & ~0xF) + 16);

        XCORE_ASSERT(((reinterpret_cast<uint32_t> (mpDataBuffer)) & 0xF) == 0);
    }

    mpHeaderBuffer = static_cast<char *>(mAllocator->Alloc(GetHeaderSize(), "MemcardProfile::mpHeaderBuffer", EA::Allocator::MEM_PERM, 16, 0));
}

/// Frees the data and header buffers and gives the large container allocator back.
// 0x838E30A0
void IMemcardFile::DeleteDataBuffers()
{
    if (mAllocator != NULL)
    {
        if (mpUnalignedDataBuffer != NULL)
        {
            mAllocator->Free(mpUnalignedDataBuffer, 0);
            mpUnalignedDataBuffer = NULL;
        }
        if (mpHeaderBuffer != NULL)
        {
            mAllocator->Free(mpHeaderBuffer, 0);
            mpHeaderBuffer = NULL;
        }
        mpDataBuffer = NULL;

        TheXAllocator::Get().ReleaseLargeContainerAllocator();
        mAllocator = NULL;
    }
}

/// Frees the save info and its icon data.
// 0x838E3188
void IMemcardFile::DeleteSaveInfo()
{
    DeleteSaveInfo(mpSaveInfo);
    MEMCARD_SAFE_DELETE(mpSaveInfo);
    mpSaveInfo = NULL;
}

/// Frees the icon data of a save info (may be NULL); the save info itself stays.
// 0x838E31F0
void IMemcardFile::DeleteSaveInfo(RealmcIface::SaveInfo *&info)
{
    if (info != NULL)
    {
        // The static icon data was allocated through the game's memory card allocator.
        Sk8::UserMemcardFree(info->GetStaticIconData().buffer);
    }
}

/// Checks loaded data sizes against this save type's header and save sizes.
// 0x838E3238
bool IMemcardFile::GetDataOk(int headerSize, int bodySize)
{
    if (GetHeaderSize() == headerSize && GetSaveSize() == bodySize)
        return true;
    else
        return false;
}

/// Sets an empty file name and the display name "EMPTY".
// 0x838E32B8
void IMemcardFile::InitEmptyFilename()
{
    rw::core::stdc::MemFill8(mpFilename, 0, sizeof(mpFilename));
    rw::core::stdc::StringCat(mpFilename, "");

    rw::core::stdc::MemFill8(mpwFilename, 0, sizeof(mpwFilename));
    EA::Localizer::LocalizerManager::PackedToUCS2(reinterpret_cast<unsigned short *>(mpwFilename), rw::core::stdc::StringLength(mpFilename) + 6, "EMPTY");
}

/// Builds the file name (save prefix, save type prefix, separator, name) and its display name.






// 0x838E3348
void IMemcardFile::InitFilename(const char *filename)
{
    XCORE_ASSERT_MSG(filename != NULL, "Bad file name... must not be null!");

    rw::core::stdc::MemFill8(mpFilename, 0, sizeof(mpFilename));
    rw::core::stdc::StringCat(mpFilename, GetSavePrefix());
    rw::core::stdc::StringCat(mpFilename, GetSaveTypePrefix());
    rw::core::stdc::StringCat(mpFilename, GetSavePrefixSeperator());
    rw::core::stdc::StringCat(mpFilename, filename);
    InitWFilename();
}

/// Builds the display name: file name without prefix, localized separator, localized save type name.
// 0x838E3448
void IMemcardFile::InitWFilename()
{
    char formattedSeperator[8];
    unsigned int loc_id;
    unsigned int finalDisplayLength;
    int saveType = GetSaveType();

    switch (saveType)
    {
        case SAVETYPE_PROFILE:
            loc_id = kLocIdSaveNameProfile;
            break;
        case SAVETYPE_REPLAY:
            loc_id = kLocIdSaveNameReplay;
            break;
        case SAVETYPE_PHOTO:
            loc_id = kLocIdSaveNamePhoto;
            break;
        case SAVETYPE_ONLINE_PHOTO:
            loc_id = kLocIdSaveNameOnlinePhoto;
            break;
        case SAVETYPE_ONLINE_FOOTAGE:
            loc_id = kLocIdSaveNameOnlineFootage;
            break;
        default:
            XCORE_ASSERT(xFAIL);
            loc_id = kLocIdSaveNameProfile;
            break;
    }
    char formattedName[64];
    unsigned int seperatorLength, length;
    char finalDisplayName[128];
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(true);
    seperatorLength = EA::Localizer::LocalizerManager::FormatString(formattedSeperator, kLocIdSaveNameSeperator);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    XCORE_ASSERT_MSG(seperatorLength <= 7, "This overall text must be less then 8 chars to fit for memcard");

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(true);
    length = EA::Localizer::LocalizerManager::FormatString(formattedName, loc_id);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);

    XCORE_ASSERT_MSG(length <= 63, "This overall text must be less then 64 chars to fit for memcard");

    // The first character of each formatted text is skipped.
    finalDisplayLength = rw::core::stdc::StringLength(mpFilename) + seperatorLength + length + 1;
    rw::core::stdc::Snprintf(finalDisplayName, finalDisplayLength, "%s%s%s", GetNonPrefixFilename(), formattedSeperator + 1, formattedName + 1);

    rw::core::stdc::MemFill8(mpwFilename, 0, sizeof(mpwFilename));
    EA::Localizer::LocalizerManager::PackedToUCS2(reinterpret_cast<unsigned short *>(mpwFilename), finalDisplayLength, finalDisplayName);
}

// 0x838E3688
const wchar_t *IMemcardFile::GetUnicodeSaveTypeName() const
{
    return mpwSaveTypeName;
}

/// Length of the file name prefix: save prefix, save type prefix and separator.
// 0x838E3698
int IMemcardFile::GetFilenamePrefixLength()
{
    int len = rw::core::stdc::StringLength(GetSavePrefix());
    len += rw::core::stdc::StringLength(GetSaveTypePrefix());
    len += rw::core::stdc::StringLength(GetSavePrefixSeperator());

    return len;
}

// 0x838E3730
const char *IMemcardFile::GetNonPrefixFilename()
{
    return &mpFilename[GetFilenamePrefixLength()];
}

/// Sets the UCS-2 save type name from GetSaveTypeName().
// 0x838E3770
void IMemcardFile::InitWSaveTypeName()
{
    rw::core::stdc::MemFill8(mpwSaveTypeName, 0, sizeof(mpwSaveTypeName));
    const char *saveTypeName = GetSaveTypeName();
    EA::Localizer::LocalizerManager::PackedToUCS2(reinterpret_cast<unsigned short *>(mpwSaveTypeName), sizeof(mpwSaveTypeName) / sizeof(mpwSaveTypeName[0]), saveTypeName);
}

/// Makes a new save info for this file; the caller owns it.
// 0x838E37D8
RealmcIface::SaveInfo *IMemcardFile::GetCopyOfSaveInfo()
{
    RealmcIface::SaveInfo *copyOfSaveInfo = NULL;

    InitX360SaveInfo(copyOfSaveInfo);

    return copyOfSaveInfo;
}

/// Makes this file's save info.







// 0x838E3820
void IMemcardFile::InitSaveInfo()
{
    XCORE_ASSERT_MSG(mpSaveInfo == NULL, "Please delete save info before creating it!");

    InitX360SaveInfo(mpSaveInfo);
}

/**
  \brief PS3 save info (empty in the Xbox 360 build).
  \param info  Save info to make.
*/
// 0x838E38A0
void IMemcardFile::InitPS3SaveInfo(RealmcIface::SaveInfo *&info)
{
    // The PS3 code was compiled out of this build.
}

/**
  \brief Makes a save info named by the display name, with no static icon data.
  \param info  Receives the new save info.
*/
// 0x838E38B0
void IMemcardFile::InitX360SaveInfo(RealmcIface::SaveInfo *&info)
{
    RealmcIface::EntryContentName name(GetwFilename());
    RealmcIface::DataBuffer emptyBuffer(0, NULL);

    info = new (kMemCategory_Memcard, "MemcardManager::mpSaveInfo", EA::Allocator::MEM_PERM) RealmcIface::SaveInfo(name, emptyBuffer, 0);
}

// 0x838E3958
void IMemcardFile::SetFilename(const char *filename)
{
    unsigned int strlen = rw::core::stdc::StringLength(filename);

    rw::core::stdc::MemFill8(mpFilename, 0, sizeof(mpFilename));
    rw::core::stdc::MemCopy(mpFilename, filename, strlen);
}

/**
  \brief Copies a display name (the first 30 characters).
  \param wFilename  Display name.
*/
// 0x838E39B0
void IMemcardFile::SetwFilename(wchar_t *wFilename)
{
    const int finalDisplayLength = 30;

    rw::core::stdc::MemFill8(mpwFilename, 0, sizeof(mpwFilename));
    rw::core::stdc::MemCopy(mpwFilename, wFilename, finalDisplayLength * sizeof(wchar_t));
}

// 0x838E3A08
void IMemcardFile::OnBootflowLoadFailed()
{
    DeleteDataBuffers();
    DeleteSaveInfo();
}

} // namespace Memcard
} // namespace EA
