// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Members of the public memory card types: game info, entry names, save and load requests, check parameters.

#include "realmemcard/game_interface.h"
#include "memcard_interface_impl.h"
#include <deque>
#include <string.h>

// Longest game title (wide characters) and entry name the types keep; longer ones assert.
enum { MAX_GAMETITLE_LENGTH = 32, MAX_FILENAME_LENGTH = 31 };
namespace RealmcIface {

/// Entry name pattern that matches every entry (FindEntries).
const char *ALL_ENTRIES = "*";

// 0x831F6620
ContentStringFilter::~ContentStringFilter()
{
}

// 0x831F6678
DataBuffer &DataBuffer::operator=(const DataBuffer &rhs)
{
    buffer = rhs.buffer;
    length = rhs.length;
    return *this;
}

/**
  \brief Game info without a corrupt-save icon, with the default device selector; \p _gameTitle is copied.
*/
// 0x831F6690
GameInfo::GameInfo(const wchar_t *_gameTitle)
    : m_CorruptIconData(0, NULL), m_defaultDelectorContentFlag(DEVICE_SELECTOR_DEFAULT)
{
    EA_ASSERT(_gameTitle != NULL);
    EA_ASSERT(wcslen(_gameTitle) <= MAX_GAMETITLE_LENGTH);

    memcpy(gameTitle, _gameTitle, sizeof(gameTitle));
    gameTitle[MAX_GAMETITLE_LENGTH] = 0;
}
// 0x831F6770
GameInfo::GameInfo(const wchar_t *_gameTitle, const DataBuffer &corruptIcon, DeviceSelectorFlag flag)
    : m_CorruptIconData(corruptIcon), m_defaultDelectorContentFlag(flag)
{
    EA_ASSERT(_gameTitle != NULL);
    EA_ASSERT(wcslen(_gameTitle) <= MAX_GAMETITLE_LENGTH);

    memcpy(gameTitle, _gameTitle, sizeof(gameTitle));
    gameTitle[MAX_GAMETITLE_LENGTH] = 0;
}

// 0x831F6858
void GameInfo::SetCorruptIcon(const DataBuffer &corruptIcon)
{
    m_CorruptIconData = corruptIcon;
}
// 0x831F6870
void GameInfo::SetDefaultDeviceSelectorFlag(DeviceSelectorFlag flag)
{
    if (flag == DEVICE_SELECTOR_FORCE_SHOW_UI)
    {
        m_defaultDelectorContentFlag = DEVICE_SELECTOR_FORCE_SHOW_UI;
    }
    else
    {
        m_defaultDelectorContentFlag = DEVICE_SELECTOR_DEFAULT;
    }
}

/**
  \brief An entry to load.
  \param name          Entry name, at most MAX_FILENAME_LENGTH characters.
  \param _contentData  Display name of the entry's content.
  \param header        Caller's buffer for the user header; \p body the one for the user body.
*/
// 0x831F7910
LoadEntryInfo::LoadEntryInfo(const char *name, const EntryContentName &_contentData, const DataBuffer &header,
                             const DataBuffer &body)
    : contentData(_contentData), headerBuffer(header), bodyBuffer(body)
{
    EA_ASSERT(name != NULL);
    EA_ASSERT(strlen(name) <= MAX_FILENAME_LENGTH);

    memcpy(entryName, name, sizeof(entryName));
    // (memcpy reads the buffer's full size from name; the terminator ends the string.)
    entryName[MAX_FILENAME_LENGTH] = 0;
}

/// Copies all of \p other.
// 0x831F7A48
LoadEntryInfo::LoadEntryInfo(const LoadEntryInfo &other)
    : contentData(other.contentData), headerBuffer(other.headerBuffer), bodyBuffer(other.bodyBuffer)
{
    memcpy(entryName, other.entryName, sizeof(entryName));
    entryName[MAX_FILENAME_LENGTH] = 0;
}

// 0x831F7AD8
LoadEntryInfo &LoadEntryInfo::operator=(const LoadEntryInfo &rhs)
{
    contentData = rhs.contentData;
    headerBuffer = rhs.headerBuffer;
    bodyBuffer = rhs.bodyBuffer;
    memcpy(entryName, rhs.entryName, sizeof(entryName));
    entryName[MAX_FILENAME_LENGTH] = 0;
    return *this;
}

/**
  \brief A content name: a copy of \p _title (SetTitle). The copy constructor and the assignment copy
         the other name the same way.
  \param _title  Title to copy, or NULL for an empty title.
*/
// 0x831F6B08
EntryContentName::EntryContentName(const wchar_t *_title)
{
    SetTitle(_title);
}
// 0x831F6B58
EntryContentName::EntryContentName(const EntryContentName &other)
{
    SetTitle(other.title);
}
// 0x831F6BA8
EntryContentName &EntryContentName::operator=(const EntryContentName &other)
{
    if (this != &other)
    {
        SetTitle(other.title);
    }
    return *this;
}

/// \brief Copies \p _title (the whole 128-character buffer, then terminated); NULL clears the title.
// 0x831F6888
void EntryContentName::SetTitle(const wchar_t *_title)
{
    if (_title != NULL)
    {
        memcpy(title, _title, sizeof(title));
        title[127] = 0;
    }
    else
    {
        memset(title, 0, sizeof(title));
    }
}

/**
  \brief Content name, static icon and save flags of an entry to save.
  \param _contentData     Display name of the content.
  \param _staticIconData  Icon shown for the save; \p flags are the save flags.
*/
// 0x831F6C00
SaveInfo::SaveInfo(const EntryContentName &_contentData, const DataBuffer &_staticIconData, unsigned int flags)
    : contentData(_contentData), staticIconData(_staticIconData), saveFlags(flags)
{
}

/// Copies all of \p other.
// 0x831F6C58
SaveInfo::SaveInfo(const SaveInfo &other)
    : contentData(other.contentData), staticIconData(other.staticIconData), saveFlags(other.saveFlags)
{
}
// 0x831F6CC8
SaveInfo &SaveInfo::operator=(const SaveInfo &rhs)
{
    contentData = rhs.contentData;
    staticIconData = rhs.staticIconData;
    saveFlags = rhs.saveFlags;
    return *this;
}

/**
  \brief Selects the game's default title or its alternate one.
*/
// 0x831F68E8
TitleInfo::TitleInfo(TitleType _titleType)
    : titleType(_titleType)
{
}
// 0x831F68F0
TitleInfo::TitleInfo(const TitleInfo &other)
    : titleType(other.titleType)
{
}
/// \brief The shared TitleInfo of the default title.
// 0x831F6900
const TitleInfo &TitleInfo::Empty()
{
    static TitleInfo empty(TITLE_DEFAULT);
    return empty;
}
// 0x831F6930
TitleInfo &TitleInfo::operator=(const TitleInfo &rhs)
{
    titleType = rhs.titleType;
    return *this;
}

/**
  \brief One file of a save check; \p name has at most MAX_FILENAME_LENGTH characters.
  \param _saveInfo  Content name, icon and flags of the save.
  \param _userHeaderBytes, _userBodyBytes, _titleInfo  Sizes of the user header and body, and the title.
*/
// 0x831F6D48
SaveReq::SaveReq(const char *name, const SaveInfo &_saveInfo, unsigned int _userHeaderBytes, unsigned int _userBodyBytes, const TitleInfo &_titleInfo)
    : saveInfo(_saveInfo), userHeaderBytes(_userHeaderBytes), userBodyBytes(_userBodyBytes), titleInfo(_titleInfo)
{
    EA_ASSERT(name != NULL);
    EA_ASSERT(strlen(name) <= MAX_FILENAME_LENGTH);

    memcpy(entryName, name, sizeof(entryName));

    entryName[MAX_FILENAME_LENGTH] = 0;
}

/// Copies all of \p other.
// 0x831F6E98
SaveReq::SaveReq(const SaveReq &other)
    : saveInfo(other.saveInfo), userHeaderBytes(other.userHeaderBytes), userBodyBytes(other.userBodyBytes), titleInfo(other.titleInfo)
{
    memcpy(entryName, other.entryName, sizeof(entryName));
    entryName[MAX_FILENAME_LENGTH] = 0;
}

// 0x831F6940
SaveReq::~SaveReq()
{
}
// 0x831F6F40
SaveReq &SaveReq::operator=(const SaveReq &rhs)
{
    saveInfo = rhs.saveInfo;
    userHeaderBytes = rhs.userHeaderBytes;
    userBodyBytes = rhs.userBodyBytes;
    titleInfo = rhs.titleInfo;
    memcpy(entryName, rhs.entryName, sizeof(entryName));
    entryName[MAX_FILENAME_LENGTH] = 0;
    return *this;
}

/**
  \brief Save check parameters: copies of the \p _numFiles requests in \p _filesToCheck, and no extra
         bytes (SetExtraBytes adds them).
  \param _numFiles      Number of requests; 0 with a NULL \p _filesToCheck.
  \param _filesToCheck  The requests to copy (the copies are made in the library's memory).
  \note The destructor frees the copies.
*/
// 0x831F6FC8
SaveCheckParams::SaveCheckParams(int _numFiles, SaveReq **_filesToCheck)
    : numFiles(_numFiles), filesToCheck(NULL), extraBytes(0)
{
    EA_ASSERT((_numFiles > 0 && _filesToCheck) || (_numFiles == 0 && _filesToCheck == NULL));

    if (numFiles != 0)
    {
        filesToCheck = (SaveReq **)RealmcCore::AllocateMem("SaveReq array", numFiles * sizeof(SaveReq *));
    }

    for (int i = 0; i < numFiles; ++i)
    {
        EA_ASSERT(_filesToCheck[i]);
        // Placement new (null-checked) on the library's memory.
        filesToCheck[i] = new (RealmcCore::AllocateMem("SaveReq", sizeof(SaveReq))) SaveReq(*_filesToCheck[i]);
    }
}

/// Copies \p other, with copies of its requests.
// 0x831F7118
SaveCheckParams::SaveCheckParams(const SaveCheckParams &other)
    : numFiles(other.numFiles), filesToCheck(NULL), extraBytes(other.extraBytes)
{
    EA_ASSERT((other.numFiles > 0 && other.filesToCheck) || (other.numFiles == 0 && other.filesToCheck == NULL));

    if (numFiles != 0)
    {
        filesToCheck = (SaveReq **)RealmcCore::AllocateMem("SaveReq array", numFiles * sizeof(SaveReq *));
        EA_ASSERT(filesToCheck != NULL);
    }

    for (int i = 0; i < numFiles; ++i)
    {

        filesToCheck[i] = new (RealmcCore::AllocateMem("SaveReq", sizeof(SaveReq))) SaveReq(*other.filesToCheck[i]);
    }
}
// 0x831F7278
SaveCheckParams::~SaveCheckParams()
{
    // SaveReq's destructor is empty: the copies are only freed.
    for (int i = 0; i < numFiles; ++i)
    {
        RealmcCore::FreeMemSize(filesToCheck[i], sizeof(SaveReq));
    }
    if (filesToCheck != NULL)
        RealmcCore::FreeMemSize(filesToCheck, numFiles * sizeof(SaveReq *));
}
// 0x831F72E0
SaveCheckParams &SaveCheckParams::operator=(const SaveCheckParams &rhs)
{
    if (this != &rhs)
    {
        for (int i = 0; i < numFiles; ++i)
            RealmcCore::FreeMemSize(filesToCheck[i], sizeof(SaveReq));
        if (filesToCheck != NULL)
            RealmcCore::FreeMemSize(filesToCheck, numFiles * sizeof(SaveReq *));

        // Then copy rhs as the copy constructor does.
        numFiles = rhs.numFiles;
        EA_ASSERT((rhs.numFiles > 0 && rhs.filesToCheck) || (rhs.numFiles == 0 && rhs.filesToCheck == NULL));
        extraBytes = rhs.extraBytes;

        if (numFiles != 0)
        {
            filesToCheck = (SaveReq **)RealmcCore::AllocateMem("SaveReq array", numFiles * sizeof(SaveReq *));
            EA_ASSERT(filesToCheck != NULL);
        }
        // With no files, filesToCheck keeps the freed array's address.
        for (int i = 0; i < numFiles; ++i)
        {

            filesToCheck[i] = new (RealmcCore::AllocateMem("SaveReq", sizeof(SaveReq))) SaveReq(*rhs.filesToCheck[i]);
        }
    }
    return *this;
}

/**
  \brief Bootup check parameters: \p _saveCheckParams and copies of the \p _numFiles entries in
         \p _filesAutoload to load automatically, for the title \p _titleInfo.
  \param _numFiles  Number of entries; 0 with a NULL \p _filesAutoload.
  \note The destructor frees the copies.
*/
// 0x831F7B78
BootupCheckParams::BootupCheckParams(const SaveCheckParams &_saveCheckParams, int _numFiles, LoadEntryInfo **_filesAutoload, const TitleInfo &_titleInfo)
    : saveCheckParams(_saveCheckParams), numFiles(_numFiles), filesAutoload(NULL), titleInfo(_titleInfo)
{
    EA_ASSERT((_numFiles > 0 && _filesAutoload) || (_numFiles == 0 && _filesAutoload == NULL));

    if (numFiles != 0)
    {
        filesAutoload = (LoadEntryInfo **)RealmcCore::AllocateMem("LoadEntryInfo array", numFiles * sizeof(LoadEntryInfo *));
    }

    for (int i = 0; i < numFiles; ++i)
    {
        EA_ASSERT(_filesAutoload[i]);

        filesAutoload[i] = new (RealmcCore::AllocateMem("LoadEntryInfo", sizeof(LoadEntryInfo))) LoadEntryInfo(*_filesAutoload[i]);
    }
}
/**
  \brief Copies \p other, with copies of its entries to load.
*/
// 0x831F7CD8
BootupCheckParams::BootupCheckParams(const BootupCheckParams &other)
    : saveCheckParams(other.saveCheckParams), numFiles(other.numFiles), filesAutoload(NULL), titleInfo(other.titleInfo)
{
    EA_ASSERT((other.numFiles > 0 && other.filesAutoload) || (other.numFiles == 0 && other.filesAutoload == NULL));

    if (numFiles != 0)
    {
        filesAutoload = (LoadEntryInfo **)RealmcCore::AllocateMem("LoadEntryInfo array", numFiles * sizeof(LoadEntryInfo *));
        EA_ASSERT(filesAutoload != NULL);
    }

    for (int i = 0; i < numFiles; ++i)
    {

        filesAutoload[i] = new (RealmcCore::AllocateMem("LoadEntryInfo", sizeof(LoadEntryInfo))) LoadEntryInfo(*other.filesAutoload[i]);
    }
}
// 0x831F7490
BootupCheckParams::~BootupCheckParams()
{
    for (int i = 0; i < numFiles; ++i)
    {
        RealmcCore::FreeMemSize(filesAutoload[i], sizeof(LoadEntryInfo));
    }
    if (filesAutoload != NULL)
        RealmcCore::FreeMemSize(filesAutoload, numFiles * sizeof(LoadEntryInfo *));
}
// 0x831F7E40
BootupCheckParams &BootupCheckParams::operator=(const BootupCheckParams &rhs)
{
    if (this != &rhs)
    {
        for (int i = 0; i < numFiles; ++i)
        {
            RealmcCore::FreeMemSize(filesAutoload[i], sizeof(LoadEntryInfo));
        }
        if (filesAutoload != NULL)
            RealmcCore::FreeMemSize(filesAutoload, numFiles * sizeof(LoadEntryInfo *));

        saveCheckParams = rhs.saveCheckParams;
        numFiles = rhs.numFiles;
        titleInfo = rhs.titleInfo;

        EA_ASSERT((rhs.numFiles > 0 && rhs.filesAutoload) || (rhs.numFiles == 0 && rhs.filesAutoload == NULL));

        if (numFiles != 0)
        {
            filesAutoload = (LoadEntryInfo **)RealmcCore::AllocateMem("LoadEntryInfo array", numFiles * sizeof(LoadEntryInfo *));
            EA_ASSERT(filesAutoload != NULL);
        }
        // With no files, filesAutoload keeps the freed array's address.
        for (int i = 0; i < numFiles; ++i)
        {

            filesAutoload[i] = new (RealmcCore::AllocateMem("LoadEntryInfo", sizeof(LoadEntryInfo))) LoadEntryInfo(*rhs.filesAutoload[i]);
        }
    }
    return *this;
}
// 0x831F6988
LoadEntryInfo &BootupCheckParams::GetLoadInfo(int i)
{
    EA_ASSERT(i >= 0 && i < numFiles);
    EA_ASSERT(filesAutoload != NULL);
    EA_ASSERT(filesAutoload[i] != NULL);

    return *filesAutoload[i];
}

/**
  \brief One entry the enumeration found; the enumeration task hands it to the game
         (IGameInterface::FoundEntry).
  \param name         Entry name, at most MAX_FILENAME_LENGTH characters.
  \param contentName  Display name of the entry's content.
  \param isCreator    Whether the signed-in user created the entry.
  \param _status      Card status of the entry.
  \param blocks       Size of the entry in blocks.
  \param dataSize     Size of the user data.
  \param _time        Creation, modification and access times.
*/
// 0x831F7548
EntryInfo::EntryInfo(const char *name, const EntryContentName &contentName, bool isCreator, CardStatus _status,
                     unsigned int blocks, unsigned int dataSize, const TimeInfo &_time)
    : isUserCreator(isCreator), contentData(contentName), status(_status), entryBlocks(blocks), userDataSize(dataSize), time(_time)
{
    EA_ASSERT(name != NULL);
    EA_ASSERT(strlen(name) <= MAX_FILENAME_LENGTH);

    memcpy(entryName, name, sizeof(entryName));

    entryName[MAX_FILENAME_LENGTH] = 0;
}

/**
  \brief Copies all of \p other.
  \param other  The entry to copy.
*/
// 0x831F76F8
EntryInfo::EntryInfo(const EntryInfo &other)
    : isUserCreator(other.isUserCreator), contentData(other.contentData), status(other.status), entryBlocks(other.entryBlocks),
      userDataSize(other.userDataSize), time(other.time)
{
    memcpy(entryName, other.entryName, sizeof(entryName));
    entryName[MAX_FILENAME_LENGTH] = 0;
}

// 0x831F7800
EntryInfo &EntryInfo::operator=(const EntryInfo &rhs)
{
    contentData = rhs.contentData;
    isUserCreator = rhs.isUserCreator;
    status = rhs.status;
    entryBlocks = rhs.entryBlocks;
    userDataSize = rhs.userDataSize;
    time = rhs.time;
    memcpy(entryName, rhs.entryName, sizeof(entryName));
    entryName[MAX_FILENAME_LENGTH] = 0;
    return *this;
}

/**
  \brief The interface's destructor and constructor have nothing to do: MemcardInterface::CreateInstance
         (memcard_interface_impl.cpp) makes the implementation, MemcardInterfaceImpl, which the game
         deletes through this interface.
*/
// 0x831F6AA0
MemcardInterface::~MemcardInterface()
{
}
// 0x831F6AF8
MemcardInterface::MemcardInterface()
{
}

} // namespace RealmcIface

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The code without a source line of memcard_interface.cpp.obj, the unit of
// packages/realmemcard_xenon/5.00.02-pr02/source/lib/memcard_interface.cpp (which holds the unit's
// source). Nothing to write here: the PDB attributes only compiler output to it, the scalar/vector
// deleting destructors of ContentStringFilter (0x831F6630), SaveReq (0x831F6948) and
// MemcardInterface (0x831F6AB0).
