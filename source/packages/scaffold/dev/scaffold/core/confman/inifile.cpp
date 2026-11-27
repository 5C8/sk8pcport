// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cIniFile: reads an INI file into lists of sections and key/value strings, and converts the
/// values to and from bytes, ints, floats and vectors.

#include "inifile.h"

#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/xallocator.h"

// The characters StringTrim strips: tab, line feed, vertical tab, form feed, carriage return, space
// and the Latin-1 no-break space.
static unsigned char sWhitespaceChars[7] = { '\t', '\n', '\v', '\f', '\r', ' ', 0xA0 };

/**
  \brief Clamps an integer to 0..255 (GetByte, GetByte4; inlined, no copy in the binary).
  \param number  The integer.
  \return        The byte.
*/
static inline unsigned char ClampToByte(int number)
{
    return (unsigned char)(number < 0 ? 0 : (number > 255 ? 255 : number));
}

/**
  \brief Creates an empty INI file: the unnamed first section, no keys, nothing read.
*/
// 0x837352F8
cIniFile::cIniFile()
    : mReadBuffer(NULL)
    , mReadSize(0)
    , mReadOffset(0)
{
}

/**
  \brief Frees the sections and keys.
*/
// 0x8373AFA8
cIniFile::~cIniFile()
{
    Flush();
}

/**
  \brief Returns the next line of the read buffer, terminated in place (the '\n' is replaced), and
         moves the read position past it.
  \return  The line, or NULL at the end of the buffer or at an empty line (so reading stops at the
           first empty line).
*/
// 0x83735328
char *cIniFile::ReadLine()
{
    char *end = mReadBuffer + mReadOffset;
    char *line = end;
    if (mReadOffset >= mReadSize)
        return NULL;

    while (mReadOffset < mReadSize)
    {
        if (mReadBuffer[mReadOffset++] == '\n')
        {
            if (end == line)
                return NULL;
            break;
        }
        ++end;
    }

    *end = 0;
    return line;
}

/**
  \brief Tells whether a character is one of the whitespace characters StringTrim strips.
  \param c  The character.
  \return   true for whitespace.
*/
// 0x837353A0
bool cIniFile::IsWhiteSpace(char c)
{
    for (int i = 0; i < 7; ++i)
    {
        if (sWhitespaceChars[i] == (unsigned char)c)
            return true;
    }

    return false;
}

/**
  \brief Strips leading and trailing whitespace from a line: the trailing whitespace is overwritten
         with terminators, the leading whitespace is skipped.
  \param line  The line; changed in place.
  \return      The first character that is not whitespace (NULL for a NULL line).
*/
// 0x837353D8
char *cIniFile::StringTrim(char *line)
{
    if (line == NULL)
        return NULL;

    int length = rw::core::stdc::StringLength(line);
    char *start = line;
    for (int i = 0; i < length && IsWhiteSpace(line[i]); ++i)
        ++start;

    for (int i = length - 1; i >= 0 && IsWhiteSpace(line[i]); --i)
        line[i] = 0;

    return start;
}

/**
  \brief Tells whether a trimmed line is a comment (starts with ';').
  \param line  The line.
  \param len   Its length.
  \return      true for a comment.
*/
// 0x837354E8
bool cIniFile::IsComment(const char *line, int len)
{
    if (line == NULL || len == 0)
        return false;

    return line[0] == ';';
}

/**
  \brief Returns the text of a comment line (after the ';').
  \param line     The comment line.
  \param len      Its length.
  \param comment  Receives the comment text.
*/
// 0x83735518
void cIniFile::ParseComment(char *line, int len, char **comment)
{
    if (line == NULL || len == 0)
        return;

    *comment = &line[1];
}

/**
  \brief Tells whether a trimmed line is a section header ("[name]").
  \param line  The line.
  \param len   Its length.
  \return      true for a section header.
*/
// 0x83735538
bool cIniFile::IsSection(const char *line, int len)
{
    if (line == NULL || len < 3)
        return false;

    return line[0] == '[' && line[len - 1] == ']';
}

/**
  \brief Returns the name of a section header line, terminated in place (the ']' is replaced).
  \param line  The section header line.
  \param len   Its length.
  \param name  Receives the section name.
*/
// 0x83735580
void cIniFile::ParseSection(char *line, int len, char **name)
{
    if (line == NULL || len < 3)
        return;

    *name = &line[1];
    line[len - 1] = 0;
}

/**
  \brief Tells whether a trimmed line is a key ("key=value": an '=' that is neither the first nor
         the last character).
  \param line  The line.
  \param len   Its length.
  \return      true for a key.
*/
// 0x837355A8
bool cIniFile::IsKey(const char *line, int len)
{
    if (line == NULL || len < 3)
        return false;

    const char *equals = rw::core::stdc::FindFirstCharInString(line, '=');
    return equals != NULL && equals != line && equals != &line[len];
}

/**
  \brief Splits a key line at its '=' (replaced by a terminator).
  \param line   The key line.
  \param len    Its length.
  \param key    Receives the key name.
  \param value  Receives the value text.
*/
// 0x83735628
void cIniFile::ParseKey(char *line, int len, char **key, char **value)
{
    if (line == NULL || len < 3)
        return;

    char *equals = rw::core::stdc::FindFirstCharInString(line, '=');
    *key = line;
    *equals = 0;
    *value = equals + 1;
}

/**
  \brief Finds a section by name.
  \param name  The section name.
  \return      The section, or NULL.
*/
// 0x83735678
cIniFile::tSection *cIniFile::FindSection(const char *name)
{
    for (tSection *section = &mSections; section != NULL; section = section->mNext)
    {
        if (rw::core::stdc::StringCompare(section->mName, name) == 0)
            return section;
    }

    return NULL;
}

/**
  \brief Finds a key of a section by name.
  \param section  The section.
  \param key      The key name.
  \return         The key, or NULL.
*/
// 0x837356E0
cIniFile::tKey *cIniFile::FindKey(cIniFile::tSection *section, const char *key)
{
    for (tKey *entry = section->mKeys; entry != NULL; entry = entry->mNext)
    {
        if (rw::core::stdc::StringCompare(entry->mKey, key) == 0)
            return entry;
    }

    return NULL;
}

/**
  \brief Loads an INI file and adds its sections and keys. Keys before the first section header
         go to the unnamed first section; a key that the section already has keeps its value.
  \param filename  The file to load.
  \return          false if the file could not be loaded.
*/
// 0x8374A168
bool cIniFile::Read(const char *filename)
{
    xcore::XAllocator &allocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();

    // The buffer stays allocated: the lines are parsed in place, then copied into the sections.
    mReadBuffer = static_cast<char *>(fileLoader.SyncLoad(filename, &mReadSize, EA::Allocator::MEM_PERM, 16,
                                                          &allocator.GetCoreAllocator(kMemCategory_System)));
    if (mReadBuffer == NULL)
        return false;

    mReadOffset = 0;

    // s, k and v (the PDB's names) receive the parsed section name, key name and value.
    tSection *currentSection = &mSections;
    char *s;
    char *k;
    char *v;
    for (char *line = ReadLine(); line != NULL; line = ReadLine())
    {
        char *text = StringTrim(line);
        int length = rw::core::stdc::StringLength(text);

        if (IsComment(text, length))
            continue;

        if (IsSection(text, length))
        {
            ParseSection(text, length, &s);

            tSection *section = FindSection(s);
            if (section == NULL)
            {
                // A new section goes into the list right after the current one.
                section = new ("Main", EA::Allocator::MEM_PERM) tSection;
                rw::core::stdc::StringnCopy(section->mName, s, kMaxDataLen);
                section->mNext = currentSection->mNext;
                currentSection->mNext = section;
            }

            currentSection = section;
        }
        else if (IsKey(text, length))
        {
            ParseKey(text, length, &k, &v);

            if (FindKey(currentSection, k) == NULL)
            {
                tKey *key = new ("Main", EA::Allocator::MEM_PERM) tKey;
                rw::core::stdc::StringnCopy(key->mKey, k, kMaxDataLen);
                rw::core::stdc::StringnCopy(key->mValue, v, kMaxDataLen);
                key->mNext = currentSection->mKeys;
                currentSection->mKeys = key;
            }
        }
    }

    return true;
}

/**
  \brief Would save the sections and keys to a file; not available in this build.
  \param filename  The file to write.
  \return          Always false.
*/
// 0x83735748
bool cIniFile::Write(const char *filename)
{
    // The binary's Write only returns false: the PDB starts the function on line 227 of the original
    // file but puts this return on line 255, so the body above it was compiled or commented out.
    return false;
}

/**
  \brief Frees every section after the first and all their keys, and empties the first section.
*/
// 0x83735750
void cIniFile::Flush()
{
    tSection *section = mSections.mNext;
    while (section != NULL)
    {
        tKey *key = section->mKeys;
        while (key != NULL)
        {
            tKey *nextKey = key->mNext;
            delete key;
            key = nextKey;
        }

        tSection *nextSection = section->mNext;
        delete section;
        section = nextSection;
    }

    // The first section's keys are only unlinked, not freed.
    mSections.mKeys = NULL;
    mSections.mNext = NULL;
}

/**
  \brief Reads a key as a byte (the integer clamped to 0..255).
  \param section  The section name.
  \param key      The key name.
  \param value    Receives the value.
  \return         false if the key does not exist.
*/
// 0x8373AFB8
bool cIniFile::GetByte(const char *section, const char *key, unsigned char &value)
{
    const char *text = GetString(section, key);
    if (text == NULL)
        return false;

    value = ClampToByte(rw::core::stdc::ConvertAToI(text));
    return true;
}

/**
  \brief Reads a key of four bytes ("r,g,b,a" or "r.g.b.a", each clamped to 0..255) as one word,
         the first byte in the high bits.
  \param section  The section name.
  \param key      The key name.
  \param value    Receives the value (also when fewer than four bytes were read).
  \return         true if the key exists and has at least four bytes.
*/
// 0x8373B060
bool cIniFile::GetByte4(const char *section, const char *key, unsigned int &value)
{
    const char *text = GetString(section, key);
    if (text == NULL)
        return false;

    // byteN holds bits 8N..8N+7 of the value: the first number read is the high byte.
    unsigned int count = 0;
    unsigned int len = 0;
    unsigned char byte0 = 0;
    unsigned char byte1 = 0;
    unsigned char byte2 = 0;
    unsigned char byte3 = 0;
    for (const char *token = rw::core::stdc::GetFirstTokenInString(text, ",.", &len); token != NULL;
         token = rw::core::stdc::GetNextTokenInString(token, ",.", &len))
    {
        switch (count++)
        {
            case 0:
                byte3 = ClampToByte(rw::core::stdc::ConvertAToI(token));
                break;
            case 1:
                byte2 = ClampToByte(rw::core::stdc::ConvertAToI(token));
                break;
            case 2:
                byte1 = ClampToByte(rw::core::stdc::ConvertAToI(token));
                break;
            case 3:
                byte0 = ClampToByte(rw::core::stdc::ConvertAToI(token));
                break;
        }
    }

    value = (byte3 << 24) | (byte2 << 16) | (byte1 << 8) | byte0;
    return count >= 4;
}

/**
  \brief Reads a key as a bool (any integer but 0 is true).
  \param section  The section name.
  \param key      The key name.
  \param value    Receives the value.
  \return         false if the key does not exist.
*/
// 0x8373B248
bool cIniFile::GetBool(const char *section, const char *key, bool &value)
{
    const char *text = GetString(section, key);
    if (text == NULL)
        return false;

    value = rw::core::stdc::ConvertAToI(text) != 0;
    return true;
}

/**
  \brief Reads a key as an integer.
  \param section  The section name.
  \param key      The key name.
  \param value    Receives the value.
  \return         false if the key does not exist.
*/
// 0x8373B2D0
bool cIniFile::GetInt(const char *section, const char *key, int &value)
{
    const char *text = GetString(section, key);
    if (text == NULL)
        return false;

    value = rw::core::stdc::ConvertAToI(text);
    return true;
}

/**
  \brief Reads a key as a float.
  \param section  The section name.
  \param key      The key name.
  \param value    Receives the value.
  \return         false if the key does not exist.
*/
// 0x8373B348
bool cIniFile::GetFloat(const char *section, const char *key, float &value)
{
    const char *text = GetString(section, key);
    if (text == NULL)
        return false;

    value = rw::core::stdc::ConvertAToF(text);
    return true;
}

/**
  \brief Reads a key of two comma-separated floats.
  \param section  The section name.
  \param key      The key name.
  \param x        Receives the first component.
  \param y        Receives the second component.
  \return         true if the key exists and has at least two components (the ones read are
                  stored either way).
*/
// 0x8373B3C0
bool cIniFile::GetVector2(const char *section, const char *key, float &x, float &y)
{
    const char *text = GetString(section, key);
    if (text == NULL)
        return false;

    unsigned int count = 0;
    unsigned int len = 0;
    for (const char *token = rw::core::stdc::GetFirstTokenInString(text, ",", &len); token != NULL;
         token = rw::core::stdc::GetNextTokenInString(token, ",", &len))
    {
        switch (count++)
        {
            case 0:
                x = rw::core::stdc::ConvertAToF(token);
                break;
            case 1:
                y = rw::core::stdc::ConvertAToF(token);
                break;
        }
    }

    return count >= 2;
}

/**
  \brief Reads a key of three comma-separated floats.
  \param section  The section name.
  \param key      The key name.
  \param x        Receives the first component.
  \param y        Receives the second component.
  \param z        Receives the third component.
  \return         true if the key exists and has at least three components (the ones read are
                  stored either way).
*/
// 0x8373B4B0
bool cIniFile::GetVector3(const char *section, const char *key, float &x, float &y, float &z)
{
    const char *text = GetString(section, key);
    if (text == NULL)
        return false;

    unsigned int count = 0;
    unsigned int len = 0;
    for (const char *token = rw::core::stdc::GetFirstTokenInString(text, ",", &len); token != NULL;
         token = rw::core::stdc::GetNextTokenInString(token, ",", &len))
    {
        switch (count++)
        {
            case 0:
                x = rw::core::stdc::ConvertAToF(token);
                break;
            case 1:
                y = rw::core::stdc::ConvertAToF(token);
                break;
            case 2:
                z = rw::core::stdc::ConvertAToF(token);
                break;
        }
    }

    return count >= 3;
}

/**
  \brief Reads a key of four comma-separated floats.
  \param section  The section name.
  \param key      The key name.
  \param x        Receives the first component.
  \param y        Receives the second component.
  \param z        Receives the third component.
  \param w        Receives the fourth component.
  \return         true if the key exists and has at least four components (the ones read are
                  stored either way).
*/
// 0x8373B5C0
bool cIniFile::GetVector4(const char *section, const char *key, float &x, float &y, float &z, float &w)
{
    const char *text = GetString(section, key);
    if (text == NULL)
        return false;

    unsigned int count = 0;
    unsigned int len = 0;
    for (const char *token = rw::core::stdc::GetFirstTokenInString(text, ",", &len); token != NULL;
         token = rw::core::stdc::GetNextTokenInString(token, ",", &len))
    {
        switch (count++)
        {
            case 0:
                x = rw::core::stdc::ConvertAToF(token);
                break;
            case 1:
                y = rw::core::stdc::ConvertAToF(token);
                break;
            case 2:
                z = rw::core::stdc::ConvertAToF(token);
                break;
            case 3:
                w = rw::core::stdc::ConvertAToF(token);
                break;
        }
    }

    return count >= 4;
}

/**
  \brief Reads a key of four comma-separated integers.
  \param section  The section name.
  \param key      The key name.
  \param x        Receives the first component.
  \param y        Receives the second component.
  \param z        Receives the third component.
  \param w        Receives the fourth component.
  \return         true if the key exists and has at least four components (the ones read are
                  stored either way).
*/
// 0x8373B700
bool cIniFile::GetVector4(const char *section, const char *key, int &x, int &y, int &z, int &w)
{
    const char *text = GetString(section, key);
    if (text == NULL)
        return false;

    unsigned int count = 0;
    unsigned int len = 0;
    for (const char *token = rw::core::stdc::GetFirstTokenInString(text, ",", &len); token != NULL;
         token = rw::core::stdc::GetNextTokenInString(token, ",", &len))
    {
        switch (count++)
        {
            case 0:
                x = rw::core::stdc::ConvertAToI(token);
                break;
            case 1:
                y = rw::core::stdc::ConvertAToI(token);
                break;
            case 2:
                z = rw::core::stdc::ConvertAToI(token);
                break;
            case 3:
                w = rw::core::stdc::ConvertAToI(token);
                break;
        }
    }

    return count >= 4;
}

/**
  \brief Returns the value text of a key.
  \param section  The section name.
  \param key      The key name.
  \return         The value text, or NULL if the section or key does not exist.
*/
// 0x837357B8
const char *cIniFile::GetString(const char *section, const char *key)
{
    if (section == NULL || key == NULL)
        return NULL;

    tSection *sectionEntry = FindSection(section);
    if (sectionEntry == NULL)
        return NULL;

    // The binary tests the value for NULL too (mValue is an array, so it never is).
    tKey *keyEntry = FindKey(sectionEntry, key);
    if (keyEntry != NULL && keyEntry->mValue != NULL)
        return keyEntry->mValue;

    return NULL;
}

/**
  \brief Writes a bool key ("0" or "1").
  \param section  The section name.
  \param key      The key name.
  \param value    The value.
*/
// 0x8374A8D0
void cIniFile::WriteBool(const char *section, const char *key, const bool &value)
{
    char buffer[16];
    rw::core::stdc::Sprintf(buffer, "%d", value ? 1 : 0);
    WriteString(section, key, buffer);
}

/**
  \brief Writes a byte key.
  \param section  The section name.
  \param key      The key name.
  \param value    The value.
*/
// 0x8374A928
void cIniFile::WriteByte(const char *section, const char *key, const unsigned char &value)
{
    char buffer[1024];
    rw::core::stdc::Sprintf(buffer, "%d", value);
    WriteString(section, key, buffer);
}

/**
  \brief Writes a four-byte key ("r,g,b,a", the high byte first).
  \param section  The section name.
  \param key      The key name.
  \param value    The value.
*/
// 0x8374A970
void cIniFile::WriteByte4(const char *section, const char *key, const unsigned int &value)
{
    char buffer[1024];
    rw::core::stdc::Sprintf(buffer, "%d,%d,%d,%d", (unsigned char)(value >> 24), (unsigned char)(value >> 16), (unsigned char)(value >> 8), (unsigned char)value);
    WriteString(section, key, buffer);
}

/**
  \brief Writes an integer key.
  \param section  The section name.
  \param key      The key name.
  \param value    The value.
*/
// 0x8374A9C8
void cIniFile::WriteInt(const char *section, const char *key, const int &value)
{
    char buffer[1024];
    rw::core::stdc::Sprintf(buffer, "%d", value);
    WriteString(section, key, buffer);
}

/**
  \brief Writes a float key.
  \param section  The section name.
  \param key      The key name.
  \param value    The value.
*/
// 0x8374AA10
void cIniFile::WriteFloat(const char *section, const char *key, const float &value)
{
    char buffer[1024];
    rw::core::stdc::Sprintf(buffer, "%f", value);
    WriteString(section, key, buffer);
}

/**
  \brief Writes a key of two floats ("x,y").
  \param section  The section name.
  \param key      The key name.
  \param x        The first component.
  \param y        The second component.
*/
// 0x8374AA60
void cIniFile::WriteVector2(const char *section, const char *key, const float &x, const float &y)
{
    char buffer[1024];
    rw::core::stdc::Sprintf(buffer, "%f,%f", x, y);
    WriteString(section, key, buffer);
}

/**
  \brief Writes a key of three floats ("x,y,z").
  \param section  The section name.
  \param key      The key name.
  \param x        The first component.
  \param y        The second component.
  \param z        The third component.
*/
// 0x8374AAC0
void cIniFile::WriteVector3(const char *section, const char *key, const float &x, const float &y, const float &z)
{
    char buffer[1024];
    rw::core::stdc::Sprintf(buffer, "%f,%f,%f", x, y, z);
    WriteString(section, key, buffer);
}

/**
  \brief Writes a key of four floats ("x,y,z,w").
  \param section  The section name.
  \param key      The key name.
  \param x        The first component.
  \param y        The second component.
  \param z        The third component.
  \param w        The fourth component.
*/
// 0x8374AB28
void cIniFile::WriteVector4(const char *section, const char *key, const float &x, const float &y, const float &z, const float &w)
{
    char buffer[1024];
    rw::core::stdc::Sprintf(buffer, "%f,%f,%f,%f", x, y, z, w);
    WriteString(section, key, buffer);
}

/**
  \brief Writes a key of four integers ("x,y,z,w").
  \param section  The section name.
  \param key      The key name.
  \param x        The first component.
  \param y        The second component.
  \param z        The third component.
  \param w        The fourth component.
*/
// 0x8374ABA0
void cIniFile::WriteVector4(const char *section, const char *key, const int &x, const int &y, const int &z, const int &w)
{
    char buffer[1024];
    rw::core::stdc::Sprintf(buffer, "%d,%d,%d,%d", x, y, z, w);
    WriteString(section, key, buffer);
}

/**
  \brief Sets the value text of a key, adding the section (at the front of the list, after the
         first section) and the key when they do not exist yet.
  \param section  The section name.
  \param key      The key name.
  \param value    The value text.
*/
// 0x8374A478
void cIniFile::WriteString(const char *section, const char *key, const char *value)
{
    if (section == NULL || key == NULL || value == NULL)
        return;

    tSection *sectionEntry = FindSection(section);
    if (sectionEntry == NULL)
    {
        sectionEntry = new ("Main", EA::Allocator::MEM_PERM) tSection;
        sectionEntry->mNext = mSections.mNext;
        mSections.mNext = sectionEntry;
    }
    rw::core::stdc::StringnCopy(sectionEntry->mName, section, kMaxDataLen);

    tKey *keyEntry = FindKey(sectionEntry, key);
    if (keyEntry == NULL)
    {
        keyEntry = new ("Main", EA::Allocator::MEM_PERM) tKey;
        keyEntry->mNext = sectionEntry->mKeys;
        sectionEntry->mKeys = keyEntry;
    }
    rw::core::stdc::StringnCopy(keyEntry->mKey, key, kMaxDataLen);
    rw::core::stdc::StringnCopy(keyEntry->mValue, value, kMaxDataLen);
}
