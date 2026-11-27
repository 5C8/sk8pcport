// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cIniFile, an INI file (sections of key/value strings) read into memory, queried and written back.

#ifndef SCAFFOLD_CORE_CONFMAN_INIFILE_H
#define SCAFFOLD_CORE_CONFMAN_INIFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>     // NULL

/// An INI file in memory: a list of sections, each with a list of key/value strings. Read parses a
/// file, Write saves one; the typed Get and Write functions convert values to and from text.
class cIniFile
{
public:
    /// One key of a section and its value, as text; keys of a section are linked through mNext.
    struct tKey
    {
        char mKey[256];
        char mValue[256];
        cIniFile::tKey *mNext;

        // 0x837352C8
        tKey()
        {
            mKey[0] = 0;
            mValue[0] = 0;
            mNext = NULL;
        }
    };

    /// A named section with its list of keys; sections are linked through mNext.
    struct tSection
    {
        char mName[256];
        cIniFile::tKey *mKeys;
        cIniFile::tSection *mNext;

        // 0x837352E0
        tSection()
        {
            mName[0] = 0;
            mKeys = NULL;
            mNext = NULL;
        }
    };

private:
    static const unsigned int kMaxDataLen = 256;
    cIniFile::tSection mSections;
    char *mReadBuffer;
    unsigned int mReadSize;
    unsigned __int64 mReadOffset;

public:
    cIniFile();

    virtual ~cIniFile();

    void Flush();

    bool Read(const char *filename);

    bool Write(const char *filename);

    void WriteByte(const char *section, const char *key, const unsigned char &value);

    void WriteByte4(const char *section, const char *key, const unsigned int &value);

    void WriteBool(const char *section, const char *key, const bool &value);

    void WriteInt(const char *section, const char *key, const int &value);

    void WriteFloat(const char *section, const char *key, const float &value);

    void WriteVector2(const char *section, const char *key, const float &x, const float &y);

    void WriteVector3(const char *section, const char *key, const float &x, const float &y, const float &z);

    void WriteVector4(const char *section, const char *key, const int &x, const int &y, const int &z, const int &w);

    void WriteVector4(const char *section, const char *key, const float &x, const float &y, const float &z, const float &w);

    void WriteString(const char *section, const char *key, const char *value);

    bool GetByte(const char *section, const char *key, unsigned char &value);

    bool GetByte4(const char *section, const char *key, unsigned int &value);

    bool GetBool(const char *section, const char *key, bool &value);

    bool GetInt(const char *section, const char *key, int &value);

    bool GetFloat(const char *section, const char *key, float &value);

    bool GetVector2(const char *section, const char *key, float &x, float &y);

    bool GetVector3(const char *section, const char *key, float &x, float &y, float &z);

    bool GetVector4(const char *section, const char *key, int &x, int &y, int &z, int &w);

    bool GetVector4(const char *section, const char *key, float &x, float &y, float &z, float &w);

    const char *GetString(const char *section, const char *key);

private:
    char *ReadLine();

    bool IsWhiteSpace(char c);

    char *StringTrim(char *line);

    bool IsComment(const char *line, int len);

    void ParseComment(char *line, int len, char **comment);

    bool IsSection(const char *line, int len);

    void ParseSection(char *line, int len, char **name);

    bool IsKey(const char *line, int len);

    void ParseKey(char *line, int len, char **key, char **value);

    cIniFile::tSection *FindSection(const char *name);

    cIniFile::tKey *FindKey(cIniFile::tSection *section, const char *key);
};

#endif // SCAFFOLD_CORE_CONFMAN_INIFILE_H
