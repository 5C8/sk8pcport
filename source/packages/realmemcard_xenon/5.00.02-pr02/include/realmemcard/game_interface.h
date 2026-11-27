// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealMemcard (Xbox 360) game callbacks: IGameInterface, which the game implements to receive task
/// results and messages, and the result types it is handed.

#ifndef REALMEMCARD_GAME_INTERFACE_H
#define REALMEMCARD_GAME_INTERFACE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "interface.h"

namespace RealmcIface {

// The types are in the original order (PDB lines: TimeInfo 92-94, SaveCheckInfo 156,
// IGameInterface 205), so IGameInterface sees SaveCheckInfo declared.

/// Creation, last modification and last access times of a memory card entry.
struct TimeInfo
{
    DateTime created;
    DateTime lastModified;
    DateTime lastAccessed;

    // 0x83A5F918
    TimeInfo(DateTime created, DateTime modified, DateTime accessed)
    : created(created),
      lastModified(modified),
      lastAccessed(accessed)
    {
    }

    // 0x831F6540
    TimeInfo(const TimeInfo &other)
    : created(other.created),
      lastModified(other.lastModified),
      lastAccessed(other.lastAccessed)
    {
    }

    // 0x831F65B0
    TimeInfo &operator=(const TimeInfo &rhs)
    {
        created = rhs.created;
        lastModified = rhs.lastModified;
        lastAccessed = rhs.lastAccessed;
        return *this;
    }
};

/// One memory card entry as FindEntries reports it to IGameInterface::FoundEntry: its name, whether the user created it,
/// the content name, the card status, its size in blocks, its user data size and its time.
/// (Its members are defined in memcard_interface.cpp. It lives here, not in a private header: no PDB module lists a
/// memcard_interface.h, and the game reads its members with only this header and interface.h included.)
struct EntryInfo
{
    char entryName[32];
    bool isUserCreator;
    EntryContentName contentData;
    CardStatus status;
    unsigned int entryBlocks;
    unsigned int userDataSize;
    TimeInfo time;

    EntryInfo(const EntryInfo &other);

    EntryInfo(const char *name, const EntryContentName &contentName, bool isCreator, CardStatus status, unsigned int blocks, unsigned int dataSize, const TimeInfo &time);

    EntryInfo &operator=(const EntryInfo &rhs);
};

/// Outcome of one save request of a save check (IGameInterface::SaveCheckDone): task result, card
/// status, the request checked, its index among the requests and the file size it needs.
struct SaveCheckInfo
{
    TaskResult result;
    CardStatus status;
    SaveReq saveReq;
    int index;
    int fileSize;

    // 0x83A5AF48
    SaveCheckInfo(TaskResult _result, CardStatus _status, SaveReq _saveReq, int _index, int _fileSize)
    : result(_result),
      status(_status),
      saveReq(_saveReq),
      index(_index),
      fileSize(_fileSize)
    {
    }

    ~SaveCheckInfo();
};

/// Callbacks the game implements: RealMemcard reports messages to show, task results (bootup check,
/// save check, save, load, delete, entry search, card check) and card events through it, and asks it
/// for the data to save and whether loaded data is valid.
class IGameInterface
{
public:
    // 0x838F12A8
    virtual ~IGameInterface()
    {
    }

    virtual void ShowMessage(const wchar_t *, unsigned int, const wchar_t **) = 0;

    virtual void ClearMessage() = 0;

    virtual void BootupCheckDone(const BootupCheckResults &) = 0;

    virtual void SaveCheckDone(TaskResult, CardStatus, unsigned int, unsigned int, const SaveCheckInfo *const *, int) = 0;

    virtual void SaveDone(TaskResult, CardStatus, const char *) = 0;

    virtual TaskStatus SaveReady(const char *, int, DataType, DataBuffer &) = 0;

    virtual void SetAutosaveDone(TaskResult, CardStatus, AutosaveState) = 0;

    virtual void CardRemoved() = 0;

    virtual TaskStatus LoadReady(const char *, int, DataType, unsigned int, DataBuffer &) = 0;

    virtual DataStatus CheckLoadedData(const char *, const DataBuffer &, const DataBuffer &) = 0;

    virtual void LoadDone(TaskResult, CardStatus, const LoadEntryInfo &) = 0;

    virtual void DeleteDone(TaskResult, CardStatus, const char *) = 0;

    virtual void ClearEntries() = 0;

    virtual void FoundEntry(const EntryInfo &) = 0;

    virtual void FindEntriesDone(TaskResult, CardStatus) = 0;

    virtual void CardChecked(TaskResult, CardStatus, const CardInfo &) = 0;

    virtual void SetActiveCardDone(TaskResult, CardStatus) = 0;
};

} // namespace RealmcIface

#endif // REALMEMCARD_GAME_INTERFACE_H
