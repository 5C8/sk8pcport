// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TokenFile: a reader of whitespace-separated tokens from a text file.

#ifndef UTIL_TOKENFILE_H
#define UTIL_TOKENFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/core/input/inputmap.h"
#include "scaffold/util/singletonholder.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Reads whitespace-separated tokens (strings, ints, floats) from a text file loaded whole through the
/// FileLoader; mFileIndex is the read position in mFileData and mBuffer holds the last token read.
class TokenFile
{
    char *mFileData;
    unsigned int mFileSize;
    unsigned int mFileIndex;
    char mBuffer[256];

public:
    // 0x8299C748
    TokenFile(const char *filename)
    : mFileData(NULL),
          mFileSize(0),
          mFileIndex(0)
    {
#line 16
        XCORE_ASSERT(Open( filename ));
    }

    TokenFile();

    // 0x82979770
    ~TokenFile()
    {
        Close();
    }

    operator bool() const;

    /**
      \brief Loads filename whole (system memory category) and starts reading at its beginning; a file
             already open is closed first.
      \return Whether the file was loaded.
    */
    // 0x82991B90
    bool Open(const char *filename)
    {
        Close();

        xcore::XAllocator &xallocator = SingletonHolder<xcore::XAllocator,StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
        xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader,DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
        mFileData = (char *)fileLoader.SyncLoad(filename, &mFileSize, 1, 16, &xallocator.GetCoreAllocator(kMemCategory_System));
        mFileIndex = 0;
        return mFileData != NULL;
    }

    /**
      \brief Frees the loaded file, if any.
    */
    // 0x82969E60
    void Close()
    {
        if (mFileData != NULL)
        {
            delete mFileData;
            mFileData = NULL;
            mFileSize = 0;
            mFileIndex = 0;
        }
    }

    /**
      \brief Reads the next token and skips the white space after it.
      \return The token (in mBuffer, valid until the next read), or NULL at the end of the file.
    */
    // 0x829797D0
    const char *ReadStr()
    {
#line 53
        XCORE_ASSERT(mFileData);

        if (mFileIndex >= mFileSize)
            return NULL;

        int count = sscanf(&mFileData[mFileIndex], "%s", mBuffer);
        if (count > 0)
        {
            mFileIndex += strlen(mBuffer);
            SkipSpace();
        }
        const char *token = NULL;
        if (count == 1)
            token = mBuffer;
        return token;
    }

    bool ReadBool();

    /**
      \brief Reads the next token as an int (atoi); asserts there is one.
    */
    // 0x829798D0
    int ReadInt()
    {
        const char *str = ReadStr();
#line 91
        XCORE_ASSERT(str);
        return atoi(str);
    }

    /**
      \brief Reads the next token as a float (atof); asserts there is one.
    */
    // 0x82979940
    float ReadFloat()
    {
        const char *str = ReadStr();
#line 98
        XCORE_ASSERT(str);
        return (float)atof(str);
    }

    rw::math::vpu::Vector3 ReadVector3();

private:
    // 0x82969EC0
    bool IsSpace(char c)
    {
        return c == ' ' || c == '\t' || c == '\n' || c == '\r';
    }

    /**
      \brief Advances the read position past white space.
    */
    // 0x82969F08
    void SkipSpace()
    {
        while (mFileIndex < mFileSize && IsSpace(mFileData[mFileIndex]))
            ++mFileIndex;
    }
};

#endif // UTIL_TOKENFILE_H
