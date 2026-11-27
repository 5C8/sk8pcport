// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Juice ini readers: the line parser shared by all of them (IIniReader), data\Juice.ini (Juice server
/// addresses and port, build name, Xbox path, Juice on or off), the build label file and data\Changes.txt; what
/// they read goes into SkateJuiceExtension.

#include "inireader.h"

#include "skatejuiceextension.h"
#include "juicecore/juiceutil.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/print.h"
#include "xcore/impl/xallocator.h"

#include <string.h>
#include <xtl.h>

typedef SingletonHolder<Juice::SkateJuiceExtension, DynamicMemorySingletonTypeTraits<Juice::SkateJuiceExtension> > SkateJuiceExtensionSingleton;

// States of IIniReader::ReadIniLine.
enum
{
    kIniLineStart = 0,      // before the line's first character
    kIniLineGroup = 1,      // in a [group] name
    kIniLineKey = 2,        // in a key
    kIniLineValue = 3,      // in the value after '='
    kIniLineComment = 4,    // in a // comment
    kIniLineDone = 5        // the value is complete
};

namespace Juice {

/// Clears the five IP strings; no server IP or port is set yet.
// 0x82A961A8
IniReaderJuiceIni::IniReaderJuiceIni()
    : mServerIpSet(false)
    , mServerPortSet(false)
{
    rw::core::stdc::MemFill8(mServerIp_Qa, 0, sizeof(mServerIp_Qa));
    rw::core::stdc::MemFill8(mServerIp_Catt, 0, sizeof(mServerIp_Catt));
    rw::core::stdc::MemFill8(mServerIp_Dev, 0, sizeof(mServerIp_Dev));
    rw::core::stdc::MemFill8(mServerIp_Vmc, 0, sizeof(mServerIp_Vmc));
    rw::core::stdc::MemFill8(mLocalIp, 0, sizeof(mLocalIp));
}

// 0x82A96278
IniReaderJuiceIni::~IniReaderJuiceIni()
{
}

/**
  \brief Applies one JUICECONFIG key of Juice.ini.
  \param config  The key (upper case).
  \param value   Its value; a key without a value changes nothing.
*/
// 0x82A9F9D0
void IniReaderJuiceIni::SetJuiceVars(const char *config, const char *value)
{
    if (IniStringCompare(config, "SERVERIP_OVERRIDE") == 0)
    {
        if (value != NULL)
        {
            SkateJuiceExtensionSingleton::Get().SetIniServerIp(value);
            mServerIpSet = true;
        }
    }
    else if (IniStringCompare(config, "SERVERIP_QA") == 0)
    {
        if (value != NULL)
            rw::core::stdc::Snprintf(mServerIp_Qa, IP_STRING, "%s", value);
    }
    else if (IniStringCompare(config, "SERVERIP_VMC") == 0)
    {
        if (value != NULL)
            rw::core::stdc::Snprintf(mServerIp_Vmc, IP_STRING, "%s", value);
    }
    else if (IniStringCompare(config, "SERVERIP_DEV") == 0)
    {
        if (value != NULL)
            rw::core::stdc::Snprintf(mServerIp_Dev, IP_STRING, "%s", value);
    }
    else if (IniStringCompare(config, "BUILDNAME") == 0)
    {
        if (value != NULL)
            SkateJuiceExtensionSingleton::Get().SetIniBuildName(value);
    }
    else if (IniStringCompare(config, "SERVERPORT_OVERRIDE") == 0)
    {
        if (value != NULL)
        {
            SkateJuiceExtensionSingleton::Get().SetIniServerPort(value);
            mServerPortSet = true;
        }
    }
    else if (IniStringCompare(config, "SERVERPORT") == 0)
    {
        // SERVERPORT_OVERRIDE wins.
        if (value != NULL && !mServerPortSet)
            SkateJuiceExtensionSingleton::Get().SetIniServerPort(value);
    }
    else if (IniStringCompare(config, "JUICEENABLED") == 0)
    {
        if (value != NULL)
        {
            ToUpperCase(const_cast<char *>(value));
            SkateJuiceExtensionSingleton::Get().SetJuiceEnabled(StringBeginsWith(value, "TRUE"));
        }
    }
    else if (IniStringCompare(config, "DISABLECHANGESTXT") == 0)
    {
        if (value != NULL)
        {
            ToUpperCase(const_cast<char *>(value));
            SkateJuiceExtensionSingleton::Get().SetDisableChangesTxt(IniStringCompare(value, "TRUE") == 0);
        }
    }
    else if (IniStringCompare(config, "BUILDLABEL") == 0)
    {
        if (value != NULL)
            SkateJuiceExtensionSingleton::Get().SetLabelBuildName(value);
    }
    else if (IniStringCompare(config, "XBOXPATH") == 0)
    {
        if (value != NULL)
            SkateJuiceExtensionSingleton::Get().SetIniXboxPath(value);
    }
}

/**
  \brief Picks the Juice server for the console's subnet (QA, development or VMC) when Juice.ini set none.
  \return  Whether the console's IP is in one of the known subnets.
*/
// 0x82A9FF30
bool IniReaderJuiceIni::SelectAndSetServerIp()
{
    const char *IP_RANGE_QA[15] = { "10.10.24.", "10.10.25.", "10.10.26.", "10.10.27.", "10.10.28.", "10.10.29.", "10.10.30.", "10.10.31.",
                                    "10.10.112.", "10.10.113.", "10.10.114.", "10.10.115.", "10.10.128.", "10.10.101.", NULL };
    const char *IP_RANGE_DEV[5] = { "10.10.236.", "10.10.237.", "10.10.238.", "10.10.239.", NULL };
    const char *IP_RANGE_VMC[2] = { "192.168.", NULL };

    // A subnet matches when the local IP begins with it.
    for (int i = 0; IP_RANGE_QA[i] != NULL; ++i)
    {
        if (rw::core::stdc::FindSubStringInString(mLocalIp, IP_RANGE_QA[i]) == mLocalIp)
        {
            SkateJuiceExtensionSingleton::Get().SetIniServerIp(mServerIp_Qa);
            return true;
        }
    }

    for (int i = 0; IP_RANGE_DEV[i] != NULL; ++i)
    {
        if (rw::core::stdc::FindSubStringInString(mLocalIp, IP_RANGE_DEV[i]) == mLocalIp)
        {
            SkateJuiceExtensionSingleton::Get().SetIniServerIp(mServerIp_Dev);
            return true;
        }
    }

    for (int i = 0; IP_RANGE_VMC[i] != NULL; ++i)
    {
        if (rw::core::stdc::FindSubStringInString(mLocalIp, IP_RANGE_VMC[i]) == mLocalIp)
        {
            SkateJuiceExtensionSingleton::Get().SetIniServerIp(mServerIp_Vmc);
            return true;
        }
    }

    return false;
}

/**
  \brief Reads the console's debug network address into mLocalIp.
  \return  true.
*/
// 0x82A96290
bool IniReaderJuiceIni::SetLocalIp()
{
    XNADDR XNAddr;
    XNetGetDebugXnAddr(&XNAddr);
    in_addr address = XNAddr.ina;
    char buff[32];
    Util::InAddrGetText(reinterpret_cast<unsigned char *>(&address), buff, sizeof(buff));
    rw::core::stdc::Snprintf(mLocalIp, IP_STRING, "%s", buff);
    return true;
}

/**
  \brief Loads a file into Juice memory.
  \param filename  The file.
  \param size      Receives its size.
  \return          The data (freed by DeleteData), or NULL.
*/
// 0x82AA0218
char *IniReaderJuiceIni::GetDataFromFile(const char *filename, int *size)
{
    xcore::XAllocator &allocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    return static_cast<char *>(fileLoader.SyncLoad(filename, reinterpret_cast<unsigned int *>(size), EA::Allocator::MEM_PERM, 16,
                                                   &allocator.GetCoreAllocator(kMemCategory_Juice)));
}

/**
  \brief Applies the [JUICECONFIG] keys of Juice.ini; without SERVERIP_OVERRIDE the server is chosen by the
         console's subnet, and Juice is switched off when there is none.
  \param pFileData    The file's text.
  \param nFileBytes   Its size.
  \param szKeyPrefix  Unused.
  \return             The number of lines read.
*/
// 0x82AA02F0
int IniReaderJuiceIni::SetFromIniFile(const char *pFileData, int nFileBytes, const char *szKeyPrefix)
{
    int lineCount = 0;
    if (pFileData == NULL)
        return 0;

    char szGroup[maxKeyLength];
    char szKey[maxKeyLength];
    char szValue[maxValueLength];
    szGroup[0] = '\0';
    for (int offset = 0; offset < nFileBytes; ++lineCount)
    {
        offset = ReadIniLine(pFileData, nFileBytes, offset, szGroup, szKey, szValue);
        if (offset < 0)
            break;

        if (szGroup[0] != '\0')
        {
            ToUpperCase(szGroup);
            ToUpperCase(szKey);
            if (IniStringCompare(szGroup, "JUICECONFIG") == 0)
                SetJuiceVars(szKey, szValue);
        }
    }

    if (!mServerIpSet)
    {
        bool localIpSet = SetLocalIp();
        bool serverIpSet = SelectAndSetServerIp();
        if (!localIpSet || !serverIpSet)
        {
            SkateJuiceExtensionSingleton::Get().SetJuiceEnabled(false);
#line 359
            XCORE_PRINT("Juice", "No matching Juice Server for console IP was found.\n");
        }
    }

    return lineCount;
}

/// Frees what GetDataFromFile loaded.
// 0x82A96310
void IniReaderJuiceIni::DeleteData(char *pntr)
{
    delete pntr;
}

// 0x82A96320
IniReaderBuildLabel::IniReaderBuildLabel()
{
}

// 0x82A96348
IniReaderBuildLabel::~IniReaderBuildLabel()
{
}

/// Loads a file into Juice memory (as IniReaderJuiceIni::GetDataFromFile).
// 0x82AA04C8
char *IniReaderBuildLabel::GetDataFromFile(const char *filename, int *size)
{
    xcore::XAllocator &allocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    return static_cast<char *>(fileLoader.SyncLoad(filename, reinterpret_cast<unsigned int *>(size), EA::Allocator::MEM_PERM, 16,
                                                   &allocator.GetCoreAllocator(kMemCategory_Juice)));
}

/**
  \brief Makes the file's first line the label build name and switches Juice on.
  \param pFileData    The file's text.
  \param nFileBytes   Its size.
  \param szKeyPrefix  Unused.
  \return             1, or 0 without data or without a line break.
*/
// 0x82AA05A0
int IniReaderBuildLabel::SetFromIniFile(const char *pFileData, int nFileBytes, const char *szKeyPrefix)
{
    if (pFileData == NULL)
        return 0;

    char label[64];
    // As shipped, the clearing is bounded by the file size, not by the buffer.
    rw::core::stdc::Snprintf(label, nFileBytes, "%s", "");
    const char *lineEnd = rw::core::stdc::FindFirstCharInString(pFileData, '\r');
    if (lineEnd == NULL)
    {
        lineEnd = rw::core::stdc::FindFirstCharInString(pFileData, '\n');
        if (lineEnd == NULL)
            return 0;
    }

    rw::core::stdc::Snprintf(label, lineEnd - pFileData + 1, "%s", pFileData);
    SkateJuiceExtensionSingleton::Get().SetLabelBuildName(label);
    SkateJuiceExtensionSingleton::Get().SetJuiceEnabled(true);
    return 1;
}

/// Frees what GetDataFromFile loaded.
// 0x82A96360
void IniReaderBuildLabel::DeleteData(char *pntr)
{
    delete pntr;
}

// 0x82A96370
IniReaderChanges::IniReaderChanges()
{
}

// 0x82A96398
IniReaderChanges::~IniReaderChanges()
{
}

/// Loads a file into Juice memory (as IniReaderJuiceIni::GetDataFromFile).
// 0x82AA06D8
char *IniReaderChanges::GetDataFromFile(const char *filename, int *size)
{
    xcore::XAllocator &allocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    return static_cast<char *>(fileLoader.SyncLoad(filename, reinterpret_cast<unsigned int *>(size), EA::Allocator::MEM_PERM, 16,
                                                   &allocator.GetCoreAllocator(kMemCategory_Juice)));
}

/**
  \brief Makes the start of the change list (up to 127 characters on one line, trailing spaces removed) the label
         build name.
  \param pFileData    The file's text.
  \param nFileBytes   Its size.
  \param szKeyPrefix  Unused.
  \return             1, or 0 without data.
*/
// 0x82AA07B0
int IniReaderChanges::SetFromIniFile(const char *pFileData, int nFileBytes, const char *szKeyPrefix)
{
    if (pFileData == NULL)
        return 0;

    char label[128];
    rw::core::stdc::MemFill8(label, 0, sizeof(label));

    // Control characters become spaces; a CR LF or LF CR pair becomes one.
    int length = 0;
    for (int i = 0; length < 127; ++length, ++i)
    {
        if (i >= nFileBytes)
            break;

        char c = pFileData[i];
        char next = (i != nFileBytes - 1) ? pFileData[i + 1] : '\0';
        if (c >= ' ')
        {
            label[length] = c;
        }
        else
        {
            if ((c == '\r' && next == '\n') || (c == '\n' && next == '\r'))
                ++i;
            label[length] = ' ';
        }
    }

    for (int last = length - 1; last > -1 && label[last] == ' '; --last)
        label[last] = '\0';

    SkateJuiceExtensionSingleton::Get().SetLabelBuildName(label);
    return 1;
}

/// Frees what GetDataFromFile loaded.
// 0x82A963B0
void IniReaderChanges::DeleteData(char *pntr)
{
    delete pntr;
}

/**
  \brief Loads an ini file, lets the reader parse it (SetFromIniFile) and frees it.
  \param szFileName   The file.
  \param szKeyPrefix  Passed on to SetFromIniFile.
  \return             What SetFromIniFile returns, or 0 when the file could not be loaded.
*/
// 0x82A963C0
int IIniReader::ReadFromIniFile(const char *szFileName, const char *szKeyPrefix)
{
    int result = 0;
    int size = 0;
    if (szFileName != NULL)
    {
        char *fileData = GetDataFromFile(szFileName, &size);
        if (fileData != NULL)
        {
            // A UTF-8 byte order mark becomes three line breaks.
            if (static_cast<unsigned char>(fileData[0]) == 0xEF && static_cast<unsigned char>(fileData[1]) == 0xBB &&
                static_cast<unsigned char>(fileData[2]) == 0xBF)
            {
                fileData[0] = '\r';
                fileData[1] = '\r';
                fileData[2] = '\r';
            }

            result = SetFromIniFile(fileData, size, szKeyPrefix);
            DeleteData(fileData);
        }
        return result;
    }
    return 0;
}

/**
  \brief Whether string1 begins with string2.
*/
// 0x82A964C0
bool IIniReader::StringBeginsWith(const char *string1, const char *string2)
{
    bool beginsWith = false;
    for (int i = 0; ; ++i)
    {
        if (string2[i] == '\0')
            beginsWith = true;
        if (string1[i] != string2[i] || string1[i] == '\0' || string2[i] == '\0')
            break;
    }
    return beginsWith;
}

/**
  \brief Reads one line of an ini file: a [group] name, or a key = value pair. Blanks are skipped (a value keeps
         its inner blanks, and its leading ones inside quotes), // starts a comment.
  \param pFileData   The file's text.
  \param nFileBytes  Its size.
  \param iOffset     Where the line starts.
  \param szGroup     Receives the group name of a [group] line (unchanged otherwise).
  \param szKey       Receives the key.
  \param szValue     Receives the value.
  \return            The offset after the line, or -1 at the end of the data or for a line without a key.
*/
// 0x82A96520
int IIniReader::ReadIniLine(const char *pFileData, int nFileBytes, int iOffset, char *szGroup, char *szKey, char *szValue)
{
    szKey[0] = '\0';
    szValue[0] = '\0';
    if (iOffset >= nFileBytes)
        return -1;

    int length = 0;
    bool inQuotes = false;
    int state = kIniLineStart;
    while (iOffset < nFileBytes && state != kIniLineDone)
    {
        char c = pFileData[iOffset];
        switch (c)
        {
        case '\n':
            if (state == kIniLineValue)
            {
                state = kIniLineDone;
                szValue[length] = '\0';
            }
            else
            {
                state = kIniLineStart;
            }

            if (pFileData[iOffset + 1] == '\n')
                ++iOffset;
            break;

        case '\r':
            break;

        case '[':
            if (state == kIniLineStart)
                state = kIniLineGroup;
            else if (state == kIniLineValue)
                szValue[length++] = c;
            break;

        case ']':
            if (state == kIniLineGroup)
            {
                szGroup[length] = '\0';
                state = kIniLineStart;
                length = 0;
            }
            else if (state == kIniLineValue)
            {
                szValue[length++] = c;
            }
            break;

        case '/':
            if (pFileData[iOffset + 1] == '/')
            {
                if (state == kIniLineValue)
                {
                    // The comment ends the value; the next call skips the rest of the line.
                    state = kIniLineDone;
                    szValue[length] = '\0';
                    --iOffset;
                }
                else
                {
                    state = kIniLineComment;
                }
            }
            else if (state == kIniLineValue)
            {
                szValue[length++] = c;
            }
            else if (state == kIniLineGroup)
            {
                szGroup[length++] = c;
            }
            break;

        case '\t':
        case ' ':
            if (state == kIniLineValue && (length > 0 || inQuotes))
                szValue[length++] = c;
            break;

        case '"':
            if (state == kIniLineValue)
                inQuotes = !inQuotes;
            break;

        case '=':
            if (state == kIniLineKey)
            {
                szKey[length] = '\0';
                state = kIniLineValue;
                length = 0;
            }
            else if (state == kIniLineValue)
            {
                szValue[length++] = c;
            }
            break;

        default:
            switch (state)
            {
            case kIniLineStart:
                state = kIniLineKey;
                szKey[length++] = c;
                break;

            case kIniLineGroup:
                szGroup[length++] = c;
                break;

            case kIniLineKey:
                szKey[length++] = c;
                break;

            case kIniLineValue:
                szValue[length++] = c;
                break;
            }
            break;
        }

        ++iOffset;
    }

    if (state == kIniLineValue)
        szValue[length] = '\0';

    if (strlen(szKey) == 0)
        return -1;
    return iOffset;
}

/**
  \brief Changes the lower case letters of a string to upper case.
  \param sz  The string (may be NULL).
*/
// 0x82A96948
void IIniReader::ToUpperCase(char *sz)
{
    if (sz == NULL)
        return;

    while (*sz != '\0')
    {
        if (*sz >= 'a' && *sz <= 'z')
            *sz -= 'a' - 'A';
        ++sz;
    }
}

} // namespace Juice
