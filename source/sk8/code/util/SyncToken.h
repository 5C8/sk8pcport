// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sync tokens: the entries of a SyncLog (named values and table push/pop markers), printed to a
/// log file to find where two networked simulations diverged.

#ifndef UTIL_SYNCTOKEN_H
#define UTIL_SYNCTOKEN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ilogfile.h"
#include "xcore/impl/assert.h"

namespace Sk8 {

/// An entry of a SyncLog: tokens form a singly linked list and print themselves indented by the
/// current table depth. They live in the log's own memory blocks and are never deleted one by
/// one (the destructor asserts).
class SyncToken
{
public:
    SyncToken *mNext;
protected:
    static int msIndentLevel;

    // 0x8283E470 (the assert reports line 25)
#line 25
    virtual ~SyncToken() { XCORE_ASSERT(xFAIL); }

public:
    // 0x8283E4D0
    SyncToken()
    : mNext(NULL)
    {
    }

    void Print(ILogfile *file) const;

protected:
    virtual void PrintImpl(ILogfile *file) const = 0;

    void PrintIndent(ILogfile *file) const;
};

/// Opens (PUSH) or closes (POP) a named table of tokens: the tokens in between print one level
/// deeper.
class TableSyncToken : public SyncToken
{
public:
    enum Mode
    {
        PUSH = 0,
        POP = 1,
    };

private:
    const char *mName;
    TableSyncToken::Mode mMode;

public:
    // 0x8283E588
    TableSyncToken(const char *name, TableSyncToken::Mode mode)
    : mName(name),
      mMode(mode)
    {
    }

protected:
    virtual void PrintImpl(ILogfile *file) const;
};

/// A named value: prints as "name = value". PrintValue is specialized for each logged type in
/// SyncToken.cpp (bool, the integer types, float, double, the rw math vectors, matrices and
/// quaternion, FastString<30> and <36>). The PDB puts each type's inline members on a line of its
/// own (88-107, in the order of those specializations): the original defined them per type.
template <typename T>
class ValueSyncToken : public SyncToken
{
protected:
    const char *mName;
    T mValue;

public:
    // 0x8283E610: <bool> (0x8283E738 <int>, 0x82A15810 <unsigned int>, 0x82A3AC20 <float>,
    // 0x82A3FDD0 <Vector3>, 0x82A3FF98 <Matrix44Affine>, 0x82D8DF58 <Quaternion>,
    // 0x82851EC8 <FastString<30>>, 0x82A4BCE0 <FastString<36>>)
    ValueSyncToken(const char *name, const T &value)
    : mName(name),
      mValue(value)
    {
    }

protected:
    // 0x8283E640: <bool> (0x8283E768 <int>, 0x82A15840 <unsigned int>, 0x82A3AC50 <float>,
    // 0x82A3FE08 <Vector3>, 0x82A3FFF8 <Matrix44Affine>, 0x82D8DF90 <Quaternion>,
    // 0x82851F68 <FastString<30>>, 0x82A4BDB0 <FastString<36>>)
    virtual void PrintImpl(ILogfile *file) const
    {
        PrintIndent(file);
        PrintName(file);
        PrintValue(file);
    }

    // 0x8283E6B8: <bool> (0x8283E7E0 <int>, 0x82A158B8 <unsigned int>, 0x82A3ACC8 <float>,
    // 0x82A3FE80 <Vector3>, 0x82A40070 <Matrix44Affine>, 0x82D8E008 <Quaternion>,
    // 0x82851FE0 <FastString<30>>, 0x82A4BE28 <FastString<36>>)
    virtual void PrintName(ILogfile *file) const
    {
        file->Log("%s = ", mName);
    }

    void PrintValue(ILogfile *file) const;
};

/// An element of a logged array: prints as "name[index] = value".
template <typename T>
class ValueSyncTokenArray : public ValueSyncToken<T>
{
    int mIndex;

public:
    // 0x82A81360: <bool> (0x82D8D2B0 <float>, 0x82D8D320 <int>, 0x82D741D0 <Vector3>,
    // 0x82A42708 <Matrix44Affine>)
    ValueSyncTokenArray(const char *name, const T &value, int index)
    : ValueSyncToken<T>(name, value),
      mIndex(index)
    {
    }

protected:
    // 0x82A813A8: <bool> (0x82D8D2F8 <float>, 0x82D8D368 <int>, 0x82D74218 <Vector3>,
    // 0x82A42780 <Matrix44Affine>)
    virtual void PrintName(ILogfile *file) const
    {
        file->Log("%s[%d] = ", this->mName, mIndex);
    }
};

} // namespace Sk8

#endif // UTIL_SYNCTOKEN_H
