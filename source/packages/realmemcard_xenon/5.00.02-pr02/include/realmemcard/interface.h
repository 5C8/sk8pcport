// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealMemcard (Xbox 360) public interface: MemcardInterface, the memory card system the game drives,
/// and the parameter, result and status types it takes and reports.

#ifndef REALMEMCARD_INTERFACE_H
#define REALMEMCARD_INTERFACE_H
#if defined _MSC_VER
    #pragma once
#endif
#include "realmemcard_core/core_assert.h"
#include <xtl.h>
#include <xbox.h>
namespace Realmc {
struct SystemInterface;
} // namespace Realmc
namespace RealmcIface {
class IGameInterface;
struct ContentStringFilter;

/// Autosave on or off (MemcardInterface::SetAutosave).
enum AutosaveState
{
    AUTOSAVE_DISABLE = 0,
    AUTOSAVE_ENABLE = 1,
};

/// Memory device to use: any device, or none chosen yet.
enum CardId
{
    CARD_ANY = 0,
    CARD_UNKNOWN = -1,
};

/// State of a memory device or save entry, reported with the task results.
enum CardStatus
{
    STATUS_OK = 0,
    STATUS_CARD_ERROR = 1,
    STATUS_ENTRY_CORRUPTED = 2,
    STATUS_ENTRY_NOT_FOUND = 3,
    STATUS_INSUFFICIENT_SPACE = 4,
    STATUS_USER_NOT_SIGNED = 5,
    STATUS_CARD_CHANGED = 6,
    STATUS_NO_CARD = 7,
    STATUS_CARD_REMOVED = 8,
    STATUS_UNKNOWN = -1,
};

/// Whether loaded data is intact.
enum DataStatus
{
    DATA_OK = 0,
    DATA_CORRUPT = 1,
};

/// The header or the body part of a save entry.
enum DataType
{
    DATA_HEADER = 0,
    DATA_BODY = 1,
};

/// Flags for the device selector UI (GameInfo default, MemcardInterface::SetActiveCard).
enum DeviceSelectorFlag
{
    DEVICE_SELECTOR_DEFAULT = 0,
    DEVICE_SELECTOR_MANAGESTORAGE = 256,
    DEVICE_SELECTOR_FORCE_SHOW_UI = 512,
};

/// Open modes and flags of a save file.
enum FileOpenMode
{
    FOM_UNKNOWN = 0,
    FOM_READ = 1,
    FOM_WRITE = 2,
    FOM_READ_WRITE = 3,
    FOM_CREATE = 512,
    FOM_NO_PROFILE_TRANSFER = 1024,
};

/// Memory card tasks as bits (MemcardInterface::Update returns the task in progress).
enum MemcardTask
{
    TASK_NONE = 0,
    TASK_CHECKCARD = 1,
    TASK_BOOTUPCHECK = 2,
    TASK_SAVECHECK = 4,
    TASK_SAVE = 8,
    TASK_LOAD = 16,
    TASK_DELETE = 32,
    TASK_FINDENTRIES = 64,
    TASK_SETAUTOSAVE = 128,
    TASK_SET_ACTIVE_CARD = 512,
};

/// Abstract predicate on a content string (operator()): the game passes one to MemcardInterface::FindEntries and the
/// enumeration task keeps it (EnumTask::mContentFilter). Its destructor is the first function memcard_interface.cpp
/// defines (line 20), ahead of the DataBuffer, GameInfo, ... members of this header.
struct ContentStringFilter
{
    virtual bool operator()(const char *) const = 0;

    virtual ~ContentStringFilter();
};

/// A caller-owned buffer: pointer and length, both zero or both set (the constructors assert it).
struct DataBuffer
{
    char *buffer;
    unsigned int length;
    // 0x831F63E0: DataBuffer(unsigned int, char *), 0x831F6480: DataBuffer(const DataBuffer &); on the lines their asserts report.
    DataBuffer(unsigned int len, char *buf) : buffer(buf), length(len) { EA_ASSERT((length > 0 && buffer != NULL) || (length == 0 && buffer == NULL)); }
    DataBuffer(const DataBuffer &other) : buffer(other.buffer), length(other.length) { EA_ASSERT((length > 0 && buffer != NULL) || (length == 0 && buffer == NULL)); }

    DataBuffer &operator=(const DataBuffer &rhs);
};

/// Game title, corrupt-save icon and default device selector flags given to MemcardInterface::CreateInstance.
class GameInfo
{
    wchar_t gameTitle[33];
    DataBuffer m_CorruptIconData;
    DeviceSelectorFlag m_defaultDelectorContentFlag;

public:
    GameInfo(const wchar_t *gameTitle, const DataBuffer &corruptIcon, DeviceSelectorFlag flag);

    GameInfo(const wchar_t *gameTitle);

    // 0x83A547C0
    const wchar_t *GetGameTitle() const
    {
        return gameTitle;
    }

    // 0x83A547C8
    const DataBuffer &GetCorruptIcon() const
    {
        return m_CorruptIconData;
    }

    void SetCorruptIcon(const DataBuffer &corruptIcon);

    void SetDefaultDeviceSelectorFlag(DeviceSelectorFlag flag);

    // 0x83A547D0
    DeviceSelectorFlag GetDefaultDeviceSelectorFlag() const
    {
        return m_defaultDelectorContentFlag;
    }
};

/// Display name (up to 128 wide characters) of a save entry's content package.
class EntryContentName
{
    wchar_t title[128];

public:
    EntryContentName(const EntryContentName &other);

    EntryContentName(const wchar_t *title);

    EntryContentName &operator=(const EntryContentName &other);

    // 0x831F6530
    const wchar_t *GetTitle() const
    {
        return title;
    }

    void SetTitle(const wchar_t *title);
};

/// An entry to load: its name and content name, and the header and body buffers to fill.
class LoadEntryInfo
{
    char entryName[32];
    EntryContentName contentData;
    DataBuffer headerBuffer;
    DataBuffer bodyBuffer;

public:
    LoadEntryInfo(const LoadEntryInfo &other);

    LoadEntryInfo(const char *name, const EntryContentName &contentData, const DataBuffer &header, const DataBuffer &body);

    LoadEntryInfo &operator=(const LoadEntryInfo &rhs);

    // 0x838F1470
    const char *GetEntryName() const
    {
        return entryName;
    }

    const EntryContentName &GetEntryContentName() const;

    // 0x83A5C4F8
    EntryContentName &GetEntryContentName()
    {
        return contentData;
    }

    const DataBuffer &GetHeaderBuffer() const;

    // 0x83A5C500
    DataBuffer &GetHeaderBuffer()
    {
        return headerBuffer;
    }

    const DataBuffer &GetBodyBuffer() const;

    // 0x83A5C508
    DataBuffer &GetBodyBuffer()
    {
        return bodyBuffer;
    }
};

/// Content name, static icon and flags of an entry to save.
class SaveInfo
{
    EntryContentName contentData;
    DataBuffer staticIconData;
    unsigned int saveFlags;

public:
    SaveInfo(const SaveInfo &other);

    SaveInfo(const EntryContentName &contentData, const DataBuffer &staticIconData, unsigned int flags);

    SaveInfo &operator=(const SaveInfo &rhs);

    // 0x83A5D858
    const EntryContentName &GetEntryContentName() const
    {
        return contentData;
    }

    // 0x838F22D8
    const DataBuffer &GetStaticIconData() const
    {
        return staticIconData;
    }

    unsigned int GetSaveFlags() const;
};

/// Which title's content a save, load or delete uses: the game's default title or the alternate one.
enum TitleType
{
    TITLE_DEFAULT = 0,
    TITLE_ALTERNATE = 1,
};

/// Title selection (TitleType) passed with each save, load, delete and check.
class TitleInfo
{
    TitleType titleType;

public:
    TitleInfo(const TitleInfo &other);

    TitleInfo(TitleType titleType);

    TitleInfo &operator=(const TitleInfo &rhs);

    static const TitleInfo &Empty();

    // 0x831F6538
    TitleType GetTitleType() const
    {
        return titleType;
    }
};

/// One file of a save check: entry name, save info, header and body sizes, and title.
class SaveReq
{
    char entryName[32];
    SaveInfo saveInfo;
    unsigned int userHeaderBytes;
    unsigned int userBodyBytes;
    TitleInfo titleInfo;

public:
    SaveReq(const SaveReq &other);

    SaveReq(const char *name, const SaveInfo &saveInfo, unsigned int userHeaderBytes, unsigned int userBodyBytes, const TitleInfo &titleInfo);

    ~SaveReq();

    SaveReq &operator=(const SaveReq &rhs);

    // 0x83A5AF10
    const char *GetEntryName() const
    {
        return entryName;
    }

    // 0x838F1480
    const SaveInfo &GetSaveInfo() const
    {
        return saveInfo;
    }

    // 0x83A5AF18
    unsigned int GetUserHeaderBytes() const
    {
        return userHeaderBytes;
    }

    // 0x83A5AF20
    unsigned int GetUserBodyBytes() const
    {
        return userBodyBytes;
    }

    // 0x83A5AF28
    const TitleInfo &GetTitleInfo() const
    {
        return titleInfo;
    }
};

/// Parameters of a save check (MemcardInterface::SaveCheck, SetAutosave): the files that must fit, plus
/// extra bytes.
class SaveCheckParams
{
    int numFiles;
    SaveReq **filesToCheck;
    unsigned __int64 extraBytes;

public:
    SaveCheckParams(const SaveCheckParams &other);

    SaveCheckParams(int numFiles, SaveReq **filesToCheck);

    ~SaveCheckParams();

    SaveCheckParams &operator=(const SaveCheckParams &rhs);

    // 0x83A5AF30
    int GetNumFiles() const
    {
        return numFiles;
    }

    // 0x83A5AF38
    const SaveReq *const *const GetFilesToCheck() const
    {
        return filesToCheck;
    }

    // 0x83A5AF40
    unsigned __int64 GetExtraBytes() const
    {
        return extraBytes;
    }

    void SetExtraBytes(unsigned __int64);
};

/// Parameters of MemcardInterface::BootupCheck: a save check and the files to load automatically.
class BootupCheckParams
{
    SaveCheckParams saveCheckParams;
    int numFiles;
    LoadEntryInfo **filesAutoload;
    TitleInfo titleInfo;

public:
    BootupCheckParams(const BootupCheckParams &other);

    BootupCheckParams(const SaveCheckParams &saveCheckParams, int numFiles, LoadEntryInfo **filesAutoload, const TitleInfo &titleInfo);

    BootupCheckParams &operator=(const BootupCheckParams &rhs);

    ~BootupCheckParams();

    // 0x83A5AA40
    const SaveCheckParams &GetSaveCheckParams() const
    {
        return saveCheckParams;
    }

    // 0x83A5AA48
    int GetNumFiles() const
    {
        return numFiles;
    }

    const LoadEntryInfo *const *const GetFilesAutoload() const;

    // 0x83A5AA50
    const TitleInfo &GetTitleInfo() const
    {
        return titleInfo;
    }

    LoadEntryInfo &GetLoadInfo(int i);
};

/// Results of a bootup check (no data).
struct BootupCheckResults
{
};

/// Status, type, name and free and total space of a memory device.
struct CardInfo
{
    enum DeviceType
    {
        HDD = 0,
        MU = 1,
    };

    CardStatus status;
    CardInfo::DeviceType deviceType;
    wchar_t *deviceFriendlyName;
    unsigned int freeSpace;
    unsigned int totalSpace;
};

/// Calendar date and time of a save entry (the layout of SYSTEMTIME).
struct DateTime
{
    unsigned short year;
    unsigned short month;
    unsigned short dayOfWeek;
    unsigned short day;
    unsigned short hour;
    unsigned short minute;
    unsigned short second;
    unsigned short milliseconds;
};

/// Open file handle and content data of a save package; FileInfoEx adds the enumeration handle and
/// find data.
struct FileInfo
{
    void *fhandle;
    _XCONTENT_DATA xContentData;
};

struct FileInfoEx : public FileInfo
{
    void *fEnumHandle;
    bool isUserCreator;
    _WIN32_FIND_DATAA findData;
};

/// Results of the low-level card operations.
enum ICardResult
{
    CR_SUCCESS = 0,
    CR_ERROR = 1,
    CR_NOCARD = 2,
    CR_CANNOTMOUNT = 3,
    CR_CANNOTMOUNT_ALTERNATE = 4,
    CR_UNFORMATTED = 5,
    CR_DISKFULL = 6,
    CR_CORRUPTCARD = 7,
    CR_CORRUPTFILE = 8,
    CR_NOFILE = 9,
    CR_ACCESS_BEYOND_EOF = 10,
    CR_FOUNDENTRY = 11,
    CR_NOENTRY = 12,
    CR_USER_NOT_SIGNED_IN = 13,
    CR_NO_DEVICE = 14,
    CR_WAITING = 15,
};

/// Option the player chose in a memory card message (MemcardInterface::MessageDone).
enum MessageChoices
{
    CHOICE_NONE = 0,
    CHOICE_OPTION1 = 1,
    CHOICE_OPTION2 = 2,
    CHOICE_OPTION3 = 3,
    CHOICE_OPTION4 = 4,
};

/// Memory card message ids, as bits so that MemcardInterface::SetMessageState can take several.
enum MessageIds
{
    ID_CHECKINGFORCARD = 1,
    ID_NOCARD = 2,
    ID_BADCARD = 4,
    ID_FILENOTFOUND = 8,
    ID_SAVE_READY = 256,
    ID_SAVE_WARNING = 512,
    ID_SAVE_COMPLETE = 1024,
    ID_SAVE_FAILED = 2048,
    ID_LOAD_READY = 4096,
    ID_LOAD_WARNING = 8192,
    ID_LOAD_COMPLETE = 16384,
    ID_LOAD_FAILED = 32768,
    ID_DELETE_READY = 65536,
    ID_DELETE_WARNING = 131072,
    ID_DELETE_COMPLETE = 262144,
    ID_DELETE_FAILED = 524288,
};

/// Show, hide or force memory card messages (MemcardInterface::SetMessageState).
enum MessageState
{
    MESSAGE_SHOW = 0,
    MESSAGE_HIDE = 1,
    MESSAGE_FORCE = 2,
};

/// Card monitoring on or off (MemcardInterface::SetMonitor).
enum MonitorState
{
    MONITOR_OFF = 0,
    MONITOR_ON = 1,
};

/// Save and load flags.
enum OperationFlags
{
    FLAG_NONE = 0,
    FLAG_AUTOSAVE = 1,
    FLAG_AUTOLOAD = 1,
    FLAG_SAVECHECK_ONLY = 4,
    FLAG_LOADCHECK_ONLY = 8,
};

/// Result of a finished memory card task.
enum TaskResult
{
    RESULT_SUCCESS = 0,
    RESULT_FAILED = 1,
    RESULT_CANCELLED = 2,
    RESULT_RETRY = 3,
    RESULT_UNKNOWN = 4,
};

/// Whether a task continues, was cancelled or is done.
enum TaskStatus
{
    TASK_CONTINUE = 0,
    TASK_CANCEL = 1,
    TASK_DONE = 2,
};

/// The memory card system the game drives: CreateInstance makes it (MemcardInterfaceImpl), the task
/// calls start a check, save, load, delete or search, and the results come back through IGameInterface.
class MemcardInterface
{
public:
    virtual ~MemcardInterface();

    static MemcardInterface *CreateInstance(Realmc::SystemInterface *iSystem, IGameInterface *iGame, const GameInfo &gameInfo);

    virtual void Shutdown() = 0;

    virtual MemcardTask Update(unsigned int elapsedTime) = 0;

    virtual bool IsResettable() = 0;

    virtual void SetSignedUserIndex(int userInd) = 0;

    virtual void MessageDone(MessageChoices choice) = 0;

    virtual void SetMessageState(MessageState state, unsigned int message) = 0;

    virtual void CheckCard(CardId cardId) = 0;

    virtual void SetActiveCard(CardId cardId, bool displaySelectorNow, DeviceSelectorFlag selectorFlag) = 0;

    virtual void BootupCheck(const BootupCheckParams &parameters) = 0;

    virtual void SaveCheck(const SaveCheckParams &saveCheckData) = 0;

    virtual void Save(const char *entryName, const DataBuffer &header, const DataBuffer &body, const SaveInfo &saveInfo, const TitleInfo &titleInfo) = 0;

    virtual void ChunkSave(const char *entryName, unsigned int totalDataSize, const SaveInfo &saveInfo, const TitleInfo &titleInfo) = 0;

    virtual void SetAutosave(AutosaveState autosave, const SaveCheckParams &saveCheckData) = 0;

    virtual void SetMonitor(MonitorState state) = 0;

    virtual void Load(LoadEntryInfo &loadInfo, unsigned int loadFlags, const TitleInfo &titleInfo) = 0;

    virtual void Delete(const char *entryName, const EntryContentName &contentName, const TitleInfo &titleInfo) = 0;

    virtual void FindEntries(const char *entryName, bool fast, const TitleInfo &titleInfo, ContentStringFilter *contentFilter) = 0;

protected:
    MemcardInterface();
};

/// Entry name pattern that matches every entry (MemcardInterface::FindEntries); defined in memcard_interface.cpp.
extern const char *ALL_ENTRIES;

} // namespace RealmcIface

#endif // REALMEMCARD_INTERFACE_H
