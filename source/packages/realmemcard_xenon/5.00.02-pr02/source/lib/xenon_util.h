// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::XenonUtil: Xbox 360 storage device helpers of the RealMemCard memory card interface
/// (device state, device selector, file access, enumeration, size conversions).

#ifndef SOURCE_LIB_XENON_UTIL_H
#define SOURCE_LIB_XENON_UTIL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"
#include "realmemcard/interface.h"
#include "realmemcard_core/message.h"

#include <winbase.h>
#include <xbox.h>

namespace RealmcIface {

/// Storage device (memory unit) data: the XDEVICE_DATA of the device and of its previous state, so a
/// change of device can be detected.
struct CardData
{
    _XDEVICE_DATA deviceData;
private:
    _XDEVICE_DATA m_previousDeviceData;

public:
    CardData(unsigned int d);

    CardData();

    CardData &operator=(const CardData &other);

    bool operator==(const CardData &other);

    static const CardData &Empty();

    CardData PreviousState() const;
};

/// Storage device state of one user (MemcardInterfaceImpl keeps one per controller, 224 bytes): the
/// selected device's data, content flags, device selector progress, the overlapped operation in
/// flight and the open content count. signedUserInd is the user whose state is current (-1 until a
/// user signs in); totalSizeToSave is the byte count the save check computed for the next save.
/// Its default constructor and copy assignment are compiler-generated (PDB attr 0x103).
struct XenonMemcardState
{
    bool stop;
    ICardResult cardResult;
    static int signedUserInd;
    CardData activeCardData;
    unsigned long dwContentFlags;
    unsigned long dwDefaultContentFlags;
    bool deviceWasSelectedOnce;
    bool deviceAttemptSelected;
    void *sysEventHandle;
    _XOVERLAPPED overlapped;
    int openContentCount;
    bool autoSave;
    static unsigned __int64 totalSizeToSave;
};

/// Xbox 360 side of the RealMemCard memory card interface, built on the XContent device APIs: device
/// state and device selector UI, file open, close, read, write, delete and enumeration, thumbnails,
/// and size conversions (4096 byte clusters).
class XenonUtil
{
    static const char *CONTENT_ROOT;

public:
    static void InitState(XenonMemcardState &state, unsigned long contentFlags);

    static void CloseState(XenonMemcardState &state);

    static ICardResult CheckState(XenonMemcardState &state);

    static ICardResult CardExists(CardData &cardData);

    static ICardResult CheckCardChanged(XenonMemcardState &state);

    static CardStatus CardResultToCardStatus(ICardResult cr, const XenonMemcardState &state);

    static ICardResult DeviceSelectorShow(XenonMemcardState &state, unsigned __int64 size, TitleType titleType);

    static ICardResult UpdateDeviceInfo(XenonMemcardState &state);

    static ICardResult OpenFile(XenonMemcardState &state, const eastl::basic_string<char,RealmcCore::allocator> &fileName, const eastl::basic_string<wchar_t,RealmcCore::allocator> &fileDisplayName, unsigned int fmode, TitleType titleType, FileInfo &fileInfo);

    static ICardResult CloseFile(XenonMemcardState &state, const FileInfo &fileInfo, const DataBuffer &staticIconData);

    static ICardResult WriteFile(void *fhandle, void *pBuffer, unsigned int bufferSize, unsigned int *numBytesWritten);

    static ICardResult ReadFile(void *fhandle, void *pBuffer, unsigned int bufferSize, unsigned int *numBytesRead);

    static ICardResult Delete(XenonMemcardState &state, const eastl::basic_string<char,RealmcCore::allocator> &fileName, const eastl::basic_string<wchar_t,RealmcCore::allocator> &fileDisplayName, TitleType titleType);

    static ICardResult FindFirstEntry(XenonMemcardState &state, TitleType titleType, FileInfo &fileInfo);

    static ICardResult FindNextEntry(FileInfo &fileInfo);

    static ICardResult CloseEnum(FileInfo &fileInfo);

    static ICardResult SetThumbnail(XenonMemcardState &state, const FileInfo &fileInfo, const DataBuffer &iconData);

    static ICardResult FindFirstFileA(XenonMemcardState &state, const eastl::basic_string<char,RealmcCore::allocator> &fileName, TitleType titleType, FileInfoEx &fileInfoEx);

    static ICardResult FindNextFileA(XenonMemcardState &state, FileInfoEx &fileInfoEx);

    static ICardResult FindFileClose(XenonMemcardState &state, FileInfoEx &fileInfoEx);

    static ICardResult FindEntryByFileName(XenonMemcardState &state, TitleType titleType, const eastl::basic_string<char,RealmcCore::allocator> &name, FileInfo &fileInfo);

    static ICardResult GetEntrySize(XenonMemcardState &state, TitleType titleType, const eastl::basic_string<char,RealmcCore::allocator> &name, unsigned int *fileSize, FileInfo &fileInfo);

    static DateTime FileTimeToDateTime(const _FILETIME &fileTime);

    static unsigned int GetClusterSize(const CardData &cardData);

    static unsigned int GetClusters(const CardData &cardData, __int64 byteSize);

    static __int64 UserSizeToFileSize(const CardData &cardData, unsigned int userSize);

    static void CheckName(const char *str);

private:
    static ICardResult DeviceSelectorUpdate(XenonMemcardState &state, unsigned long &deviceID);

    XenonUtil();
};

} // namespace RealmcIface

#endif // SOURCE_LIB_XENON_UTIL_H
