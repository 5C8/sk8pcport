// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Stringstream header of rwcore (1.01.00\include\cmn\rw\core): simple std::stringstream workalike for
/// formatted input/output to and from an RwString.
///
/// Recreated (files1): the PDB names it in the file lists of 53 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines). A newer version is in the references: Extra
/// AE Stuff\Code\fifa\systems\extern\rwcore\1.04.02\include\cmn\rw\core\stringstream.h.

#ifndef RWCORE_CORE_STRINGSTREAM_H
#define RWCORE_CORE_STRINGSTREAM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/sharedptr.h"

// RenderWare's iostream-style flags of RwStringStream (the class is defined below): types the
// PDB has without a source line.
namespace RwIOS {

/// Stream constants in one enum: format flags (left .. uppercase, with the field masks adjustfield, basefield,
/// floatfield and fmtmask), state bits (goodbit .. failbit), open modes (app .. trunc) and seek directions (beg, cur, end).
enum flags
{
    left = 1,
    right = 2,
    internal = 4,
    dec = 8,
    hex = 16,
    oct = 32,
    fixed = 64,
    scientific = 128,
    boolalpha = 256,
    showbase = 512,
    showpoint = 1024,
    showpos = 2048,
    skipws = 4096,
    unitbuf = 8192,
    uppercase = 16384,
    adjustfield = 7,
    basefield = 56,
    floatfield = 192,
    fmtmask = 32767,
    goodbit = 0,
    badbit = 1,
    eofbit = 2,
    failbit = 4,
    __default_mode = 0,
    app = 1,
    ate = 2,
    binary = 4,
    in = 8,
    out = 16,
    trunc = 32,
    beg = 1,
    cur = 2,
    end = 4,
};

/// Width manipulator (the result of setw): holds the field width.
struct width
{
    int mWidth;

    width(int);

    int getw() const;
};

} // namespace RwIOS

/// RenderWare types.
class RwStringStream
{
public:
    enum pos
    {
        beg = 0,
        cur = 1,
        end = 2,
    };

private:
    std::basic_string<char,std::char_traits<char>,RwAllocator<char> > mStream;
    int mpPos;
    int mgPos;
    int mWidth;
    int mPrec;
    int mFmtFlags;
    int mStateFlags;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *);

    RwStringStream(const std::basic_string<char,std::char_traits<char>,RwAllocator<char> > &);

    RwStringStream();

    ~RwStringStream();

    void str(std::basic_string<char,std::char_traits<char>,RwAllocator<char> > &);

    std::basic_string<char,std::char_traits<char>,RwAllocator<char> > &str();

    int tellp() const;

    int tellg() const;

    RwStringStream &seekp(int, RwStringStream::pos);

    RwStringStream &seekg(int, RwStringStream::pos);

    int flags(int);

    int flags() const;

    int setf(int);

    int setf(int, int);

    void unsetf(RwIOS::flags);

    int width(int);

    int width() const;

    int precision(int);

    int precision() const;

    int setw(int);

    int setprecision(int);

    void skipws();

    bool eof() const;

    bool good() const;

    bool fail() const;

    bool bad() const;

    void clear(int);

    int rdstate();

    void setstate(int);

    void unget();

    void get(char &);

    int get();

    int peek();

    void ignore(const int);

private:
    static char *fFormat(char *, int);

    static char *iFormat(char *, char, const char *, int);

    void ReadHexBuffer(unsigned char *, unsigned int);
};

#endif // RWCORE_CORE_STRINGSTREAM_H
