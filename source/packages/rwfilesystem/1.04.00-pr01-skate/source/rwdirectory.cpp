// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Implements rw::core::filesys::DirectoryEntry and the CreateDirectory/RemoveDirectory functions.
/// The asserts sit on the lines the binary passes as __LINE__ (#line).

#include "rw/core/filesys/directory.h"

#include "private_rwdevice.h"
#include "eaassert/eaassert.h"

#include <stdio.h>
#include <string.h>

#if defined(_MSC_VER)
#pragma warning(disable: 4351) // new behavior: elements of array 'array' will be default initialized
#endif

// winbase.h redefines CreateDirectory and RemoveDirectory to other names, so undefine them here so
// that the file system's functions keep their own names.
#ifdef CreateDirectory
    #undef CreateDirectory
#endif

#ifdef RemoveDirectory
    #undef RemoveDirectory
#endif

namespace rw {
namespace core {
namespace filesys {

// 0x833D60B0
/**
  \brief Sets up the object for use. The caller needs to call OpenDirectory to open a directory
         after the object has been created.
*/
DirectoryEntry::DirectoryEntry()
    : mValid(false), mDriver(NULL), mFindHandle(NULL), mDirectory()
{
    memset(&mFindData, 0, sizeof(mFindData));
}

// 0x833DC4C8
/**
  \brief Opens a directory right away (see OpenDirectory); IsValid can be called immediately.
  \param directory  Directory to open. If NULL, the current working directory is opened.
  \param pattern    File pattern to match: '*' matches any pattern, '?' any single character.
*/
DirectoryEntry::DirectoryEntry(const char *directory, const char *pattern)
    : mValid(false), mDriver(NULL), mFindHandle(NULL), mDirectory()
{
    OpenDirectory(directory, pattern);
}

// 0x833D6110
/**
  \brief Destroys the object and releases the driver's find handle.
*/
DirectoryEntry::~DirectoryEntry()
{
    if (mFindHandle != NULL)
    {
        mDriver->FindEnd(mFindHandle);
        mFindHandle = NULL;
        mDriver = NULL;
    }
}

// 0x833DBD38
/**
  \brief Opens a directory for finding a pattern of files.

  If the object already contains an open directory, it is closed before the new one is opened.
  Calling this method with the same directory as is currently open restarts the iterator. A
  directory on no registered device (relative paths) is looked for through the Manager's search
  path, and the first location to return a match is opened.

  \param directory  Directory to open. If NULL or relative, the search path is used and the first
                    location to return a match to the pattern is opened.
  \param pattern    File pattern to match: '*' matches any pattern, '?' any single character. If
                    NULL, any file matches, provided the directory exists.
*/
void DirectoryEntry::OpenDirectory(const char *directory, const char *pattern)
{
    if (mFindHandle != NULL)
    {
        mDriver->FindEnd(mFindHandle);
        mFindHandle = NULL;
        mDriver = NULL;
    }

    if ((directory == NULL) || (strcmp(directory, ".") == 0))
    {
        // If the user specifies the current directory,
        // FindFirstFile wants the directory to be removed.
        directory = "";
    }

    // skip over any .\ or ./ at the start of the path.
    if (*directory == '.' && ((*(directory + 1) == '/') || (*(directory + 1) == '\\')))
    {
        directory += 2;
    }

    char FilePattern[FILESYS_MAX_PATH];

    Device *dev = Device::GetInstance(directory, NULL);

    // If the user does not specify a pattern, assume
    // they mean all files in this directory.
    if (pattern == NULL)
        pattern = "*";

    if (dev == Manager::GetInstance()->mNullDevice)
    {
        // search for a match using the search path
        for (unsigned int i = 0; (i < Manager::GetInstance()->mMaxSearchLocations) && (mFindHandle == NULL); ++i)
        {
            const char *sp = Manager::GetInstance()->mSearchPathInfo[i].mPath;

            // the used locations come first
            if (sp == NULL)
                break;

            dev = Manager::GetInstance()->mSearchPathInfo[i].mDevice;

            // make sure the file library knows about this device.
#line 178
            EA_ASSERT_MSG(dev != Manager::GetInstance()->mNullDevice, "unknown device in search path");

            if (*directory != '\0')
            {
                if ((*directory == '/') || (*directory == '\\'))
                {
                    // The directory starts with a dirsep character, so just
                    // use this location's device
                    strcpy(FilePattern, sp);
                    sprintf(strchr(FilePattern, ':') + 1, "%s/%s", directory, pattern);
                }
                else
                {
                    // Append the directory & pattern to the path
                    sprintf(FilePattern, "%s/%s/%s", sp, directory, pattern);
                }
            }
            else
            {
                // No directory; just append the pattern to the path
                sprintf(FilePattern, "%s/%s", sp, pattern);
            }

            mFindHandle = dev->GetDriver()->FindBegin(FilePattern, &mFindData);
        }
    }
    else
    {
        // The directory contains a fully-qualified path already; only one
        // device to check
        strcpy(FilePattern, directory);
        char *lastChar = FilePattern + strlen(FilePattern) - 1;

        // append a dirsep character if FilePattern
        // does not already end in one
        if ((*lastChar != '/') && (*lastChar != '\\'))
        {
            strcat(lastChar, "/");
            ++lastChar;
        }

        strcat(lastChar, pattern);

        mFindHandle = dev->GetDriver()->FindBegin(FilePattern, &mFindData);
    }

    if (mFindHandle != NULL)
    {
        mValid = true;

        mDriver = dev->GetDriver();

        // Keep the directory part of the pattern, up to and including its last separator of
        // either kind, for GetPath.
        char *slash = strrchr(FilePattern, '/');
        char *backslash = strrchr(FilePattern, '\\');
        char *dirsep = backslash;

        if ((slash != NULL) && (backslash != NULL))
            dirsep = (slash > backslash) ? slash : backslash;

        if (dirsep == NULL)
            dirsep = slash;

        int length = dirsep - FilePattern;
        strncpy(mDirectory, FilePattern, length + 1);
        mDirectory[length + 1] = '\0';
    }
}

// 0x833D6168
/**
  \brief Gets the next file in the directory. When there are no more files, IsValid returns false;
         the object should then be destroyed or a new iteration started with OpenDirectory.
*/
void DirectoryEntry::GetNextFile()
{
    if ((mFindHandle != NULL) && (mDriver != NULL))
    {
        mValid = (mDriver->FindNext(mFindHandle, &mFindData) != 0);
    }
}

// 0x833D61D0
/**
  \brief Returns the flags of the current file.
  \return  A bitwise combination of DirectoryFlags; 0 when there is no current file.
*/
unsigned int DirectoryEntry::GetFlags() const
{
    if (!mValid)
        return 0;

    return mFindData.mFlags;
}

// 0x833D61F0
/**
  \brief Returns the name of the current file (without its directory).
  \return  The name; NULL when there is no current file.
*/
const char *DirectoryEntry::GetName() const
{
    if (!mValid)
        return NULL;

    return mFindData.mName;
}

// 0x833D6210
/**
  \brief Builds the full path of the current file: the opened directory followed by the name.
  \param pathBuffer  Buffer for the path (FILESYS_MAX_PATH characters).
  \return            pathBuffer; NULL when there is no current file.
*/
#line 331
char *DirectoryEntry::GetPath(char *pathBuffer) const
{
    if (!mValid)
        return NULL;

    EA_ASSERT_MSG(pathBuffer != NULL, "pathBuffer cannot be NULL");

    strcpy(pathBuffer, mDirectory);
    strcat(pathBuffer, mFindData.mName);

    return pathBuffer;
}

// 0x833D62F8
/**
  \brief Returns the size of the current file in bytes; 0 when there is no current file.
*/
unsigned __int64 DirectoryEntry::GetSize() const
{
    if (!mValid)
        return 0;

    return mFindData.mSize;
}

// 0x833D6318
/**
  \brief Returns the creation time of the current file, as the driver reports it; 0 when there is
         no current file.
*/
unsigned __int64 DirectoryEntry::GetCreationTime() const
{
    if (!mValid)
        return 0;

    return mFindData.mCreationTime;
}

// 0x833D6338
/**
  \brief Returns the last access time of the current file, as the driver reports it; 0 when there
         is no current file.
*/
unsigned __int64 DirectoryEntry::GetAccessTime() const
{
    if (!mValid)
        return 0;

    return mFindData.mAccessTime;
}

// 0x833D6358
/**
  \brief Returns the last modification time of the current file, as the driver reports it; 0 when
         there is no current file.
*/
unsigned __int64 DirectoryEntry::GetModificationTime() const
{
    if (!mValid)
        return 0;

    return mFindData.mModificationTime;
}

// 0x833DC0F8
/**
  \brief Creates a directory on the device of its path.
  \param directory  Path of the directory to create.
  \return           True if the directory was created.
*/
#line 446
bool CreateDirectory(const char *directory)
{
    EA_ASSERT_MSG(directory != NULL, "directory parameter cannot be NULL");

    char fullPath[FILESYS_MAX_PATH];
    Device *device = Device::GetInstance(directory, fullPath);
    return device->GetDriver()->DirectoryCreate(fullPath);
}

// 0x833DC190
/**
  \brief Removes a directory from the device of its path.
  \param directory  Path of the directory to remove.
  \return           True if the directory was removed.
*/
#line 488
bool RemoveDirectory(const char *directory)
{
    EA_ASSERT_MSG(directory != NULL, "directory parameter cannot be NULL");

    char fullPath[FILESYS_MAX_PATH];
    Device *device = Device::GetInstance(directory, fullPath);
    return device->GetDriver()->DirectoryRemove(fullPath);
}

} // namespace filesys
} // namespace core
} // namespace rw
