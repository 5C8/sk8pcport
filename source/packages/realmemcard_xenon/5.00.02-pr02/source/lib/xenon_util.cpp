// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::XenonUtil: the Xbox 360 storage device and XContent file layer of the memory card interface
/// (blank runs keep each assert on the line its __LINE__ has in the binary).
#include "xenon_util.h"
#include <string.h>
namespace RealmcIface {
/** \brief An empty card: no device (id 0), no previous device. */
// 0x83A56C58
CardData::CardData()
{
    memset(&deviceData, 0, sizeof(deviceData));
    deviceData.DeviceID = 0;
    memset(&m_previousDeviceData, 0, sizeof(m_previousDeviceData));
    m_previousDeviceData.DeviceID = 0;
}
/** \brief The card of device \p d (the other device data cleared), no previous device. */
// 0x83A56CA0
CardData::CardData(unsigned int d)
{
    memset(&deviceData, 0, sizeof(deviceData));
    deviceData.DeviceID = d;
    memset(&m_previousDeviceData, 0, sizeof(m_previousDeviceData));
    m_previousDeviceData.DeviceID = 0;
}
/** \brief Take the device data of \p other, keeping the current device as the previous one when the device changes. */
// 0x83A56CE8
CardData &CardData::operator=(const CardData &other)
{
    if (deviceData.DeviceID != other.deviceData.DeviceID)
        m_previousDeviceData = deviceData;

    deviceData = other.deviceData;
    return *this;
}

/** \brief The shared empty card (no device). */
// 0x83A56D48
const CardData &CardData::Empty()
{
    static CardData empty;
    return empty;
}
/** \brief A copy of this card holding the previous device as its device. */
// 0x83A56DB8
CardData CardData::PreviousState() const
{
    CardData previous(*this);
    previous.deviceData = m_previousDeviceData;
    return previous;
}
/** \brief Whether both cards are the same device. */
// 0x83A56E20
bool CardData::operator==(const CardData &other)
{
    return deviceData.DeviceID == other.deviceData.DeviceID;
}
// XContent root name the save packages are mounted under (paths "rmcsave:" + backslash + file name).
const char *XenonUtil::CONTENT_ROOT = "rmcsave";
int XenonMemcardState::signedUserInd = -1;
unsigned __int64 XenonMemcardState::totalSizeToSave;
/** \brief Reset a user's device state (no device, no user, the game's default DeviceSelectorFlag); listen to system notifications. */
// 0x83A56E38
void XenonUtil::InitState(XenonMemcardState &state, unsigned long contentFlags)
{
    state.stop = false;
    state.cardResult = CR_SUCCESS;
    state.signedUserInd = -1;
    state.dwDefaultContentFlags = XCONTENTFLAG_NONE;
    state.dwContentFlags = XCONTENTFLAG_NONE;
    // Device selector open/close (XN_SYS_UI) and storage device changes come as system notifications.
    state.sysEventHandle = XNotifyCreateListener(XNOTIFY_SYSTEM);
    state.activeCardData = CardData::Empty();
    state.openContentCount = 0;
    state.deviceWasSelectedOnce = false;
    state.deviceAttemptSelected = false;
    state.totalSizeToSave = 0;
    state.autoSave = false;
    memset(&state.overlapped, 0, sizeof(state.overlapped));
    switch (contentFlags) // DeviceSelectorFlag values are the XContent flags of the same name
    {
    case DEVICE_SELECTOR_MANAGESTORAGE:
        state.dwDefaultContentFlags = XCONTENTFLAG_MANAGESTORAGE;
        break;
    case DEVICE_SELECTOR_FORCE_SHOW_UI:
        state.dwDefaultContentFlags = XCONTENTFLAG_FORCE_SHOW_UI;
        break;
    default:
        state.dwDefaultContentFlags = XCONTENTFLAG_NONE;
        break;
    }
    state.dwContentFlags = state.dwDefaultContentFlags;
    EA_ASSERT_MSG(state.sysEventHandle != INVALID_HANDLE_VALUE, "Failed to create notification listener");
}
/** \brief Stop a user's device state: close the notification listener, clear the overlapped operation and the signed-in user. */
// 0x83A56F80
void XenonUtil::CloseState(XenonMemcardState &state)
{
    state.stop = true;
    CloseHandle(state.sysEventHandle);
    state.sysEventHandle = INVALID_HANDLE_VALUE;
    memset(&state.overlapped, 0, sizeof(state.overlapped));
    state.signedUserInd = -1;
    state.cardResult = CR_SUCCESS;
}

/** \brief Check that a user is signed in; the result is kept in state.cardResult. \return CR_SUCCESS or CR_USER_NOT_SIGNED_IN. */
// 0x83A56FE0
ICardResult XenonUtil::CheckState(XenonMemcardState &state)
{
    EA_ASSERT_MSG(state.signedUserInd != -1, "Use MemcardInterface::SetSignedUserIndex() to assign signed in user index");
    if (state.signedUserInd == -1 || XUserGetSigninState(state.signedUserInd) == eXUserSigninState_NotSignedIn)
    {
        state.cardResult = CR_USER_NOT_SIGNED_IN;
        return state.cardResult;
    }

    state.cardResult = CR_SUCCESS;
    return state.cardResult;
}
/**
  \brief Show the system device selector and wait until the player closes it (or the state is stopped),
         then make the chosen device the active card.
  \param state      The user's device state.
  \param size       Bytes the title needs on the device (devices with less space are not offered).
  \param titleType  TITLE_ALTERNATE for publisher content, otherwise saved games.
  \return CR_SUCCESS, CR_NO_DEVICE (none chosen or it went away), CR_USER_NOT_SIGNED_IN or CR_ERROR.
*/
// 0x83A57BF0
ICardResult XenonUtil::DeviceSelectorShow(XenonMemcardState &state, unsigned __int64 size, TitleType titleType)
{
    ICardResult cr = CheckState(state);
    if (cr != CR_SUCCESS)
        return cr;

    XCONTENTDEVICEID deviceID = XCONTENTDEVICE_ANY;
    DWORD contentType = XCONTENTTYPE_PUBLISHER;
    if (titleType != TITLE_ALTERNATE)
        contentType = XCONTENTTYPE_SAVEDGAME;

    memset(&state.overlapped, 0, sizeof(state.overlapped));

    ULARGE_INTEGER bytesRequested;
    bytesRequested.QuadPart = size;

    // The UI can be busy with another request: retry until it accepts this one.
    DWORD ret;
    do
    {
        ret = XShowDeviceSelectorUI(state.signedUserInd, contentType, state.dwContentFlags, bytesRequested, &deviceID, &state.overlapped);
    } while (!state.stop && ret != ERROR_IO_PENDING);

    do
    {
        cr = DeviceSelectorUpdate(state, deviceID);
    } while (!state.stop && cr == CR_WAITING);

    if (deviceID == XCONTENTDEVICE_ANY)
        cr = CR_NO_DEVICE;
    else if (cr == CR_SUCCESS)
        cr = CheckState(state);

    state.activeCardData = CardData::Empty();

    if (cr == CR_SUCCESS)
    {
        // The content flags of this selection (e.g. a forced UI) apply once.
        state.dwContentFlags = state.dwDefaultContentFlags;

        switch (XContentGetDeviceData(deviceID, &state.activeCardData.deviceData))
        {
        case ERROR_SUCCESS:
            cr = CR_SUCCESS;
            break;
        case ERROR_DEVICE_NOT_CONNECTED:
            cr = CR_NO_DEVICE;
            break;
        default:
            cr = CR_ERROR;
            break;
        }
    }

    return cr;
}
/** \brief Refresh the active card's device data; the card is dropped when the device is gone. \return CR_SUCCESS, CR_NO_DEVICE or CR_ERROR. */
// 0x83A57090
ICardResult XenonUtil::UpdateDeviceInfo(XenonMemcardState &state)
{
    if (state.activeCardData.deviceData.DeviceID == XCONTENTDEVICE_ANY)
        return CR_SUCCESS;

    ICardResult cr;
    switch (XContentGetDeviceData(state.activeCardData.deviceData.DeviceID, &state.activeCardData.deviceData))
    {
    case ERROR_SUCCESS:
        return CR_SUCCESS;
    case ERROR_DEVICE_NOT_CONNECTED:
        cr = CR_NO_DEVICE;
        break;
    default:
        cr = CR_ERROR;
        break;
    }

    // The device is gone: forget it.
    state.activeCardData = CardData::Empty();
    return cr;
}
/**
  \brief Poll the device selector shown by DeviceSelectorShow.
  \param deviceID  The device the selector writes (not read here).
  \return CR_WAITING while the selector is open or its operation pending, then CR_SUCCESS,
          CR_NO_DEVICE (cancelled) or CR_ERROR.
*/
// 0x83A57168
ICardResult XenonUtil::DeviceSelectorUpdate(XenonMemcardState &state, unsigned long &deviceID)
{
    // Whether the system UI is open, as the last XN_SYS_UI notification said.
    static bool deviceSelectorShowing = false;

    DWORD dwNotificationID;
    ULONG_PTR ulParam;
    if (XNotifyGetNext(state.sysEventHandle, 0, &dwNotificationID, &ulParam) && dwNotificationID == XN_SYS_UI)
        deviceSelectorShowing = ulParam != 0;

    if (!XHasOverlappedIoCompleted(&state.overlapped) || deviceSelectorShowing)
        return CR_WAITING;

    switch (XGetOverlappedExtendedError(&state.overlapped))
    {
    case ERROR_SUCCESS:
        return CR_SUCCESS;
    case ERROR_CANCELLED:
        return CR_NO_DEVICE;
    default:
        return CR_ERROR;
    }
}
/**
  \brief Open (or create) a save package on the active card and, unless \p fileName is empty, the file
         of that name inside it. The package stays mounted until CloseFile.
  \param state            The user's device state.
  \param fileName         The package (and file) name.
  \param fileDisplayName  The package's display name.
  \param fmode            FileOpenMode bits.
  \param titleType        TITLE_ALTERNATE for publisher content, otherwise saved games.
  \param fileInfo         Receives the file handle and the content data.
  \return CR_SUCCESS or the failure (CR_NOCARD, CR_NOFILE, CR_CORRUPTFILE, CR_CORRUPTCARD, CR_ERROR, ...).
*/
// 0x83A584D8
ICardResult XenonUtil::OpenFile(XenonMemcardState &state, const eastl::basic_string<char,RealmcCore::allocator> &fileName, const eastl::basic_string<wchar_t,RealmcCore::allocator> &fileDisplayName, unsigned int fmode, TitleType titleType, FileInfo &fileInfo)
{
    fileInfo.fhandle = INVALID_HANDLE_VALUE;
    memset(&fileInfo.xContentData, 0, sizeof(fileInfo.xContentData));

    ICardResult cr = CheckState(state);
    if (cr != CR_SUCCESS)
        return cr;

    DWORD desiredAccess = GENERIC_READ;
    DWORD contentDisposition = XCONTENTFLAG_OPENEXISTING;
    int fileDisposition = OPEN_EXISTING;

    if (!fileName.empty())
        CheckName(fileName.c_str());
    if (fmode & FOM_CREATE)
    {
        // A new package and file, replacing any of the same name.
        contentDisposition = XCONTENTFLAG_CREATEALWAYS;
        fileDisposition = CREATE_ALWAYS;
        desiredAccess = GENERIC_READ | GENERIC_WRITE;
    }
    else
    {
        if (fmode & FOM_READ)
            desiredAccess = GENERIC_READ;
        if (fmode & FOM_WRITE)
            desiredAccess = GENERIC_READ | GENERIC_WRITE;
    }
    fileInfo.xContentData.dwContentType = (titleType == TITLE_ALTERNATE) ? XCONTENTTYPE_PUBLISHER : XCONTENTTYPE_SAVEDGAME;
    fileInfo.xContentData.DeviceID = state.activeCardData.deviceData.DeviceID;









    EA_ASSERT(fileName.size() < XCONTENT_MAX_FILENAME_LENGTH);
    strncpy(fileInfo.xContentData.szFileName, fileName.c_str(), XCONTENT_MAX_FILENAME_LENGTH - 1);
    fileInfo.xContentData.szFileName[XCONTENT_MAX_FILENAME_LENGTH - 1] = '\0';

    EA_ASSERT(fileDisplayName.size() < XCONTENT_MAX_DISPLAYNAME_LENGTH);
    wcsncpy(fileInfo.xContentData.szDisplayName, fileDisplayName.c_str(), XCONTENT_MAX_DISPLAYNAME_LENGTH - 1);
    fileInfo.xContentData.szDisplayName[XCONTENT_MAX_DISPLAYNAME_LENGTH - 1] = L'\0';
    if (fmode & FOM_NO_PROFILE_TRANSFER)
        contentDisposition |= XCONTENTFLAG_NOPROFILE_TRANSFER;

    DWORD err = XContentCreate(state.signedUserInd, CONTENT_ROOT, &fileInfo.xContentData, contentDisposition, NULL, NULL, NULL);
    if (err == ERROR_SUCCESS)
    {
        // Only packages the signed-in user created may be used.
        BOOL isCreator = FALSE;
        if (XContentGetCreator(state.signedUserInd, &fileInfo.xContentData, &isCreator, NULL, NULL) != ERROR_SUCCESS)
            isCreator = FALSE;

        if (!isCreator)
        {
            XContentClose(CONTENT_ROOT, NULL);
            return CR_CORRUPTFILE;
        }
    }
    else
    {
        switch (err)
        {
        case ERROR_PATH_NOT_FOUND:
            return CR_NOFILE;
        // The device is missing, not ready or was removed.
        case ERROR_INVALID_DRIVE:
        case ERROR_BAD_UNIT:
        case ERROR_NOT_READY:
        case ERROR_MEDIA_CHANGED:
        case ERROR_NO_MEDIA_IN_DRIVE:
        case ERROR_DEVICE_DOOR_OPEN:
        case ERROR_DEVICE_NOT_CONNECTED:
        case ERROR_DEVICE_REMOVED:
        case ERROR_FUNCTION_FAILED:
            return CR_NOCARD;
        default:
            return CR_CORRUPTFILE;
        }
    }
    ++state.openContentCount;

    // No file name: the package alone was wanted.
    if (fileName.empty())
        return CR_SUCCESS;


























    eastl::basic_string<char,RealmcCore::allocator> path = eastl::basic_string<char,RealmcCore::allocator>(CONTENT_ROOT) + ":\\" + fileName;
    EA_ASSERT(path.size() < MAX_PATH);
    HANDLE fileHandle = CreateFileA(path.c_str(), desiredAccess, 0, NULL, fileDisposition, FILE_ATTRIBUTE_NORMAL, NULL);
    if (fileHandle == INVALID_HANDLE_VALUE)
    {
        int lastError = GetLastError();
        cr = CR_ERROR;
        if ((lastError == ERROR_FILE_NOT_FOUND || lastError == ERROR_INVALID_NAME) && fileDisposition == OPEN_EXISTING)
            cr = CR_CORRUPTFILE;
        else if (lastError == ERROR_MEDIA_CHANGED || lastError == ERROR_FILE_EXISTS)
            cr = CR_NOCARD;
        else if (lastError == ERROR_DISK_CORRUPT)
            cr = CR_CORRUPTCARD;

        XContentClose(CONTENT_ROOT, NULL);
        --state.openContentCount;
    }

    fileInfo.fhandle = fileHandle;
    return cr;
}


















/**
  \brief Close a file OpenFile opened and unmount its package; set the package thumbnail when
         \p staticIconData holds one.
  \return CR_SUCCESS, CR_ERROR, CR_NOCARD or the CheckState failure.
*/
// 0x83A57258
ICardResult XenonUtil::CloseFile(XenonMemcardState &state, const FileInfo &fileInfo, const DataBuffer &staticIconData)
{
    EA_ASSERT(state.openContentCount == 1);
    EA_ASSERT(INVALID_HANDLE_VALUE != fileInfo.fhandle);

    ICardResult cr;
    if (CloseHandle(fileInfo.fhandle))
    {
        // Unmounting the package commits its contents to the device.
        XContentClose(CONTENT_ROOT, NULL);
        --state.openContentCount;

        cr = CheckState(state);
        if (cr == CR_SUCCESS && staticIconData.length > 0)
        {




            EA_ASSERT(staticIconData.buffer != NULL);
            DWORD err = XContentSetThumbnail(state.signedUserInd, &fileInfo.xContentData, (const BYTE *)staticIconData.buffer, staticIconData.length, NULL);
            if (err == ERROR_DEVICE_REMOVED || err == ERROR_MEDIA_CHANGED)
                cr = CR_NOCARD;
            else if (err != ERROR_SUCCESS)
                cr = CR_ERROR;
        }
    }
    else
    {
        cr = CR_ERROR;
    }

    return cr;
}












/** \brief Assert that a file name has none of the characters the device file system rejects (? / \ *). */
// 0x83A573F0
void XenonUtil::CheckName(const char *str)
{
    for (int i = strlen(str) - 1; i >= 0; --i)
    {


        EA_ASSERT_MSG((!((str[i] == '?') || (str[i] == '/') || (str[i] == '\\') || (str[i] == '*'))), "Memcard Error: You cannot use the following characters for the filename: ?, /, \\, *\n");
    }
}




/**
  \brief Start enumerating the save packages on the active card and read the first one.
  \return CR_FOUNDENTRY with the first package in \p fileInfo, CR_NOENTRY, or the failure.
*/
// 0x83A58080
ICardResult XenonUtil::FindFirstEntry(XenonMemcardState &state, TitleType titleType, FileInfo &fileInfo)
{
    ICardResult cr = CheckState(state);
    if (cr != CR_SUCCESS)
        return cr;

    DWORD contentType = (titleType == TITLE_ALTERNATE) ? XCONTENTTYPE_PUBLISHER : XCONTENTTYPE_SAVEDGAME;

    fileInfo.xContentData.dwContentType = contentType;
    fileInfo.xContentData.DeviceID = state.activeCardData.deviceData.DeviceID;
    // One XCONTENT_DATA per XEnumerate call.
    DWORD cbBuffer;
    DWORD err = XContentCreateEnumerator(state.signedUserInd, state.activeCardData.deviceData.DeviceID, contentType, 0, 1, &cbBuffer, &fileInfo.fhandle);
    if (err != ERROR_SUCCESS)
        return (err == E_INVALIDARG) ? CR_NOCARD : CR_ERROR;










    EA_ASSERT_MSG(cbBuffer == sizeof( fileInfo.xContentData ), "XContentCreateEnumerator wrong buffer size");
    return FindNextEntry(fileInfo);
}














/**
  \brief Read the next save package of an enumeration; the enumeration is closed when it ends or fails.
  \return CR_FOUNDENTRY, CR_NOENTRY, CR_NOCARD or CR_ERROR.
*/
// 0x83A57D78
ICardResult XenonUtil::FindNextEntry(FileInfo &fileInfo)
{



    EA_ASSERT(fileInfo.fhandle != INVALID_HANDLE_VALUE);
    memset(&fileInfo.xContentData, 0, sizeof(fileInfo.xContentData));

    DWORD dwReturnCount;
    ICardResult cr;
    switch (XEnumerate(fileInfo.fhandle, &fileInfo.xContentData, sizeof(fileInfo.xContentData), &dwReturnCount, NULL))
    {
    case ERROR_SUCCESS:
        cr = (dwReturnCount > 0) ? CR_FOUNDENTRY : CR_NOENTRY;
        break;
    case ERROR_DEVICE_NOT_CONNECTED:
        cr = CR_NOCARD;
        break;
    default:
        cr = CR_NOENTRY;
        break;
    }

    // The enumeration ends with the last entry or on a failure.
    if (cr != CR_FOUNDENTRY && CloseEnum(fileInfo) != CR_SUCCESS)
        return CR_ERROR;

    return cr;
}


/** \brief Close an enumeration (nothing to do when none is open). \return CR_SUCCESS or CR_ERROR. */
// 0x83A574B0
ICardResult XenonUtil::CloseEnum(FileInfo &fileInfo)
{
    ICardResult cr = CR_SUCCESS;
    if (fileInfo.fhandle == INVALID_HANDLE_VALUE)
        return CR_SUCCESS;

    if (!CloseHandle(fileInfo.fhandle))
        cr = CR_ERROR;

    fileInfo.fhandle = INVALID_HANDLE_VALUE;
    return cr;
}
/** \brief Enumerate the active card's save packages for the one named \p name. \return CR_FOUNDENTRY with it in \p fileInfo, or why not. */
// 0x83A58168
ICardResult XenonUtil::FindEntryByFileName(XenonMemcardState &state, TitleType titleType, const eastl::basic_string<char,RealmcCore::allocator> &name, FileInfo &fileInfo)
{
    ICardResult cr = FindFirstEntry(state, titleType, fileInfo);
    while (cr == CR_FOUNDENTRY)
    {
        if (strncmp(fileInfo.xContentData.szFileName, name.c_str(), XCONTENT_MAX_FILENAME_LENGTH) == 0)
            break;

        // The player may have signed out meanwhile.
        cr = CheckState(state);
        if (cr != CR_SUCCESS)
            break;

        cr = FindNextEntry(fileInfo);
    }

    if (fileInfo.fhandle != INVALID_HANDLE_VALUE)
    {
        CloseHandle(fileInfo.fhandle);
        fileInfo.fhandle = INVALID_HANDLE_VALUE;
    }

    return cr;
}
/**
  \brief The size of the file in the save package named \p name (found by enumeration, opened for reading);
         \p fileSize receives it in bytes (0 when not found). \return CR_FOUNDENTRY, CR_NOENTRY or the failure.
*/
// 0x83A58C78
ICardResult XenonUtil::GetEntrySize(XenonMemcardState &state, TitleType titleType, const eastl::basic_string<char,RealmcCore::allocator> &name, unsigned int *fileSize, FileInfo &fileInfo)
{
    EA_ASSERT(fileSize != NULL);
    *fileSize = 0;
    fileInfo.fhandle = INVALID_HANDLE_VALUE;
    memset(&fileInfo.xContentData, 0, sizeof(fileInfo.xContentData));

    ICardResult cr = CheckState(state);
    if (cr != CR_SUCCESS)
        return cr;

    cr = FindEntryByFileName(state, titleType, name, fileInfo);
    if (cr == CR_FOUNDENTRY)
    {
        // The display name converts to a temporary wide string.
        cr = OpenFile(state, name, fileInfo.xContentData.szDisplayName, FOM_READ, titleType, fileInfo);
        if (cr == CR_SUCCESS)
        {





            *fileSize = GetFileSize(fileInfo.fhandle, NULL);
            EA_ASSERT(*fileSize != (size_t)(-1));
            cr = CloseFile(state, fileInfo, DataBuffer(0, NULL));
            if (cr == CR_SUCCESS)
                cr = CR_FOUNDENTRY;
        }

        // A package without the file counts as no entry.
        if (cr == CR_NOFILE)
            cr = CR_NOENTRY;
    }

    return cr;
}






/**
  \brief Mount the save package \p fileInfoEx describes (from an enumeration) and start a file search
         for \p fileName in it; FindFileClose unmounts it.
  \return CR_FOUNDENTRY with the first file in fileInfoEx.findData, or the failure.
*/
// 0x83A58960
ICardResult XenonUtil::FindFirstFileA(XenonMemcardState &state, const eastl::basic_string<char,RealmcCore::allocator> &fileName, TitleType titleType, FileInfoEx &fileInfoEx)
{
    fileInfoEx.fEnumHandle = INVALID_HANDLE_VALUE;
    fileInfoEx.isUserCreator = false;
    memset(&fileInfoEx.findData, 0, sizeof(fileInfoEx.findData));

    ICardResult cr = CheckState(state);
    if (cr != CR_SUCCESS)
        return cr;

    EA_ASSERT_MSG(fileInfoEx.xContentData.DeviceID != XCONTENTDEVICE_ANY, "FileInfo portion of FileInfoEx should be initialized by XContent enumeration routines");
    EA_ASSERT_MSG(fileInfoEx.fhandle != INVALID_HANDLE_VALUE, "FileInfo portion of FileInfoEx should be initialized by XContent enumeration routines");

    DWORD err = XContentCreate(state.signedUserInd, CONTENT_ROOT, &fileInfoEx.xContentData, XCONTENTFLAG_OPENEXISTING | XCONTENTFLAG_NOPROFILE_TRANSFER, NULL, NULL, NULL);
    if (err == ERROR_SUCCESS)
    {
        ++state.openContentCount;
        // Unlike OpenFile, packages of other users may be searched: only remember whose it is.
        BOOL isCreator = FALSE;
        if (XContentGetCreator(state.signedUserInd, &fileInfoEx.xContentData, &isCreator, NULL, NULL) != ERROR_SUCCESS)
            isCreator = FALSE;
        fileInfoEx.isUserCreator = isCreator != FALSE;












        eastl::basic_string<char,RealmcCore::allocator> path = eastl::basic_string<char,RealmcCore::allocator>(CONTENT_ROOT) + ":\\" + fileName;
        EA_ASSERT(path.size() < MAX_PATH);
        fileInfoEx.fEnumHandle = ::FindFirstFileA(path.c_str(), &fileInfoEx.findData);
        if (fileInfoEx.fEnumHandle == INVALID_HANDLE_VALUE)
        {
            cr = CR_CORRUPTFILE;
            int lastError = GetLastError();
            if (lastError == ERROR_FILE_NOT_FOUND || lastError == ERROR_INVALID_NAME)
                cr = CR_CORRUPTFILE;
            else if (lastError == ERROR_MEDIA_CHANGED)
                cr = CR_NOCARD;
            else if (lastError == ERROR_DISK_CORRUPT)
                cr = CR_CORRUPTCARD;

            ICardResult closeResult = FindFileClose(state, fileInfoEx);
            if (closeResult != CR_SUCCESS)
                cr = closeResult;
        }
        else
        {
            cr = CR_FOUNDENTRY;
        }
    }
    else
    {
        // The package could not be mounted.
        switch (err)
        {
        case ERROR_MEDIA_CHANGED:
        case ERROR_DEVICE_NOT_CONNECTED:
        case ERROR_DEVICE_REMOVED:
        case ERROR_FUNCTION_FAILED:
            cr = CR_NOCARD;
            break;
        default:
            cr = CR_CORRUPTFILE;
            break;
        }
    }

    return cr;
}



















/** \brief The next file of a FindFirstFileA search; the search is closed when it ends or fails. \return CR_FOUNDENTRY, CR_NOENTRY or CR_ERROR. */
// 0x83A57E70
ICardResult XenonUtil::FindNextFileA(XenonMemcardState &state, FileInfoEx &fileInfoEx)
{
    ICardResult cr = CR_NOENTRY;

    if (fileInfoEx.fEnumHandle != INVALID_HANDLE_VALUE)
    {
        if (::FindNextFileA(fileInfoEx.fEnumHandle, &fileInfoEx.findData))
            return CR_FOUNDENTRY;

        // ERROR_NO_MORE_FILES ends the search normally.
        DWORD lastError = GetLastError();
        cr = CR_ERROR;
        if (lastError == ERROR_NO_MORE_FILES)
            cr = CR_NOENTRY;

        ICardResult closeResult = FindFileClose(state, fileInfoEx);
        if (closeResult != CR_SUCCESS)
            cr = closeResult;
    }

    return cr;
}




/** \brief End a FindFirstFileA search and unmount its package. \return CR_SUCCESS or CR_ERROR. */
// 0x83A57518
ICardResult XenonUtil::FindFileClose(XenonMemcardState &state, FileInfoEx &fileInfoEx)
{
    ICardResult cr = CR_SUCCESS;

    if (fileInfoEx.fEnumHandle != INVALID_HANDLE_VALUE)
    {
        if (!FindClose(fileInfoEx.fEnumHandle))
            cr = CR_ERROR;
        fileInfoEx.fEnumHandle = INVALID_HANDLE_VALUE;
    }

    XContentClose(CONTENT_ROOT, NULL);
    --state.openContentCount;
    return cr;
}


/**
  \brief Write \p bufferSize bytes to an open file and flush the package.
  \param numBytesWritten  Receives the count written (may be NULL).
  \return CR_SUCCESS, CR_NOCARD, CR_CORRUPTCARD or CR_ERROR (also when fewer bytes were written).
*/
// 0x83A57580
ICardResult XenonUtil::WriteFile(void *fhandle, void *pBuffer, unsigned int bufferSize, unsigned int *numBytesWritten)
{
    EA_ASSERT(INVALID_HANDLE_VALUE != fhandle);
    DWORD writesize;
    ICardResult cr = CR_ERROR;
    if (::WriteFile(fhandle, pBuffer, bufferSize, &writesize, NULL))
    {
        XContentFlush(CONTENT_ROOT, NULL);
        if (writesize == bufferSize)
            cr = CR_SUCCESS;
    }
    else
    {
        DWORD lastError = GetLastError();
        if (lastError == ERROR_MEDIA_CHANGED || lastError == ERROR_DEVICE_REMOVED)
            cr = CR_NOCARD;
        else if (lastError == ERROR_DISK_CORRUPT)
            cr = CR_CORRUPTCARD;
    }

    if (numBytesWritten != NULL)
        *numBytesWritten = writesize;
    return cr;
}















/**
  \brief Read \p bufferSize bytes from an open file.
  \param numBytesRead  Receives the count read (may be NULL).
  \return CR_SUCCESS, CR_ACCESS_BEYOND_EOF (fewer bytes), CR_NOCARD or CR_ERROR.
*/
// 0x83A57670
ICardResult XenonUtil::ReadFile(void *fhandle, void *pBuffer, unsigned int bufferSize, unsigned int *numBytesRead)
{
    EA_ASSERT(INVALID_HANDLE_VALUE != fhandle);
    DWORD readSize;
    ICardResult cr = CR_ERROR;
    if (::ReadFile(fhandle, pBuffer, bufferSize, &readSize, NULL))
    {
        if (readSize != 0 && readSize == bufferSize)
            cr = CR_SUCCESS;
        else
            cr = CR_ACCESS_BEYOND_EOF;
    }
    else
    {
        DWORD lastError = GetLastError();
        if (lastError == ERROR_MEDIA_CHANGED || lastError == ERROR_DEVICE_REMOVED)
            cr = CR_NOCARD;
    }

    if (numBytesRead != NULL)
        *numBytesRead = readSize;
    return cr;
}
























/** \brief Delete the save package \p fileName from the active card. \return CR_SUCCESS, CR_NOFILE, CR_NOCARD, CR_ERROR or the CheckState failure. */
// 0x83A57EE8
ICardResult XenonUtil::Delete(XenonMemcardState &state, const eastl::basic_string<char,RealmcCore::allocator> &fileName, const eastl::basic_string<wchar_t,RealmcCore::allocator> &fileDisplayName, TitleType titleType)
{
    ICardResult cr = CheckState(state);
    if (cr != CR_SUCCESS)
        return cr;

    XCONTENT_DATA contentData;
    contentData.DeviceID = state.activeCardData.deviceData.DeviceID;
    contentData.dwContentType = (titleType == TITLE_ALTERNATE) ? XCONTENTTYPE_PUBLISHER : XCONTENTTYPE_SAVEDGAME;


    EA_ASSERT(fileName.size() < XCONTENT_MAX_FILENAME_LENGTH);
    strncpy(contentData.szFileName, fileName.c_str(), XCONTENT_MAX_FILENAME_LENGTH - 1);
    contentData.szFileName[XCONTENT_MAX_FILENAME_LENGTH - 1] = '\0';


    EA_ASSERT(fileDisplayName.size() < XCONTENT_MAX_DISPLAYNAME_LENGTH);
    wcsncpy(contentData.szDisplayName, fileDisplayName.c_str(), XCONTENT_MAX_DISPLAYNAME_LENGTH - 1);
    contentData.szDisplayName[XCONTENT_MAX_DISPLAYNAME_LENGTH - 1] = L'\0';

    switch (XContentDelete(state.signedUserInd, &contentData, NULL))
    {
    case ERROR_SUCCESS:
        return CR_SUCCESS;
    case ERROR_FILE_NOT_FOUND:
        return CR_NOFILE;
    case ERROR_FILE_EXISTS:
    case ERROR_MEDIA_CHANGED:
    case ERROR_DEVICE_NOT_CONNECTED:
    case ERROR_DEVICE_REMOVED:
    case ERROR_FUNCTION_FAILED:
        return CR_NOCARD;
    default:
        return CR_ERROR;
    }
}



















/** \brief Whether the card's device is present. \return CR_SUCCESS or CR_NOCARD. */
// 0x83A57750
ICardResult XenonUtil::CardExists(CardData &cardData)
{
    if (cardData.deviceData.DeviceID != XCONTENTDEVICE_ANY && XContentGetDeviceState(cardData.deviceData.DeviceID, NULL) == ERROR_SUCCESS)
        return CR_SUCCESS;

    return CR_NOCARD;
}

/**
  \brief Check the system notifications for a storage device change that removed the active card;
         then the device selector is forced on the next selection.
  \return CR_ERROR when the active card is gone, otherwise CR_SUCCESS.
*/
// 0x83A57790
ICardResult XenonUtil::CheckCardChanged(XenonMemcardState &state)
{
    DWORD dwNotificationID;
    ULONG_PTR ulParam;
    if (XNotifyGetNext(state.sysEventHandle, XN_SYS_STORAGEDEVICESCHANGED, &dwNotificationID, &ulParam) && dwNotificationID == XN_SYS_STORAGEDEVICESCHANGED)
    {
        if (CardExists(state.activeCardData) != CR_SUCCESS)
        {
            state.dwContentFlags = XCONTENTFLAG_FORCE_SHOW_UI;
            return CR_ERROR;
        }
    }

    return CR_SUCCESS;
}












/** \brief The device cluster size: 4 KB on every Xbox 360 storage device. */
// 0x83A57820
unsigned int XenonUtil::GetClusterSize(const CardData &cardData)
{
    return 4096;
}


/** \brief The clusters \p byteSize bytes take on the card (rounded up). */
// 0x83A57828
unsigned int XenonUtil::GetClusters(const CardData &cardData, __int64 byteSize)
{
    return (unsigned int)((double)(byteSize + GetClusterSize(cardData) - 1) / GetClusterSize(cardData));
}

/** \brief The CardStatus the game sees for a card operation result. */
// 0x83A57858
CardStatus XenonUtil::CardResultToCardStatus(ICardResult cr, const XenonMemcardState &state)
{
    CardStatus status;
    switch (cr)
    {
    case CR_SUCCESS:
    case CR_FOUNDENTRY:
        status = STATUS_OK;
        break;
    case CR_NOCARD:
    case CR_NO_DEVICE:
        // No card now, but one was selected before: it has been removed.
        status = STATUS_NO_CARD;
        if (state.deviceWasSelectedOnce)
            status = STATUS_CARD_REMOVED;
        break;
    case CR_DISKFULL:
        status = STATUS_INSUFFICIENT_SPACE;
        break;
    case CR_CORRUPTCARD:
    case CR_CORRUPTFILE:
        status = STATUS_ENTRY_CORRUPTED;
        break;
    case CR_NOFILE:
    case CR_NOENTRY:
        status = STATUS_ENTRY_NOT_FOUND;
        break;
    case CR_USER_NOT_SIGNED_IN:
        status = STATUS_USER_NOT_SIGNED;
        break;
    case CR_ERROR:
    case CR_CANNOTMOUNT:
    case CR_CANNOTMOUNT_ALTERNATE:
    case CR_UNFORMATTED:
    case CR_ACCESS_BEYOND_EOF:
    case CR_WAITING:
        status = STATUS_CARD_ERROR;
        break;
    default:
        status = STATUS_CARD_ERROR;
        break;
    }

    return status;
}

/** \brief A file time as local date and time (all zero for a zero file time). */
// 0x83A57900
DateTime XenonUtil::FileTimeToDateTime(const _FILETIME &fileTime)
{
    DateTime dateTime;
    memset(&dateTime, 0, sizeof(dateTime));

    if (fileTime.dwHighDateTime != 0 || fileTime.dwLowDateTime != 0)
    {










        FILETIME localFileTime;
        SYSTEMTIME systemTime;
        BOOL ret = FileTimeToLocalFileTime(&fileTime, &localFileTime);
        EA_ASSERT(ret);





        ret = FileTimeToSystemTime(&localFileTime, &systemTime);
        EA_ASSERT(ret);

        dateTime.year = systemTime.wYear;
        dateTime.month = systemTime.wMonth;
        dateTime.dayOfWeek = systemTime.wDayOfWeek;
        dateTime.day = systemTime.wDay;
        dateTime.hour = systemTime.wHour;
        dateTime.minute = systemTime.wMinute;
        dateTime.second = systemTime.wSecond;
        dateTime.milliseconds = systemTime.wMilliseconds;
    }

    return dateTime;
}
/**
  \brief The space \p userSize bytes of user data take on the card as a save package: the data in
         whole clusters plus the package overhead (56 KB up to 168 clusters, then 8 KB more per 680 KB).
  \return The size in bytes.
*/
// 0x83A57A50
__int64 XenonUtil::UserSizeToFileSize(const CardData &cardData, unsigned int userSize)
{
    const unsigned int clusterSize = GetClusterSize(cardData);
    const __int64 clusters = (userSize + clusterSize - 1) / clusterSize;

    __int64 overheadKB = 56;
    if (clusters > 168)
        overheadKB = (((clusters * clusterSize) / 1024 + 4) / 680 + 8) * 8;

    return (clusters * (clusterSize / 1024) + overheadKB) * 1024;
}



/** \brief Set the thumbnail of an open save package when \p iconData holds one. \return CR_SUCCESS, CR_NOCARD or CR_ERROR. */
// 0x83A57AC0
ICardResult XenonUtil::SetThumbnail(XenonMemcardState &state, const FileInfo &fileInfo, const DataBuffer &iconData)
{
    ICardResult cr = CR_SUCCESS;
    if (iconData.length > 0)
    {

        EA_ASSERT(iconData.buffer != NULL);
        DWORD err = XContentSetThumbnail(state.signedUserInd, &fileInfo.xContentData, (const BYTE *)iconData.buffer, iconData.length, NULL);
        if (err == ERROR_DEVICE_REMOVED || err == ERROR_MEDIA_CHANGED)
            cr = CR_NOCARD;
        else if (err != ERROR_SUCCESS)
            cr = CR_ERROR;
    }

    return cr;
}

} // namespace RealmcIface
