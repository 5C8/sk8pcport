// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The sync log: a running checksum of the simulation values networked games compare, and the
/// tokens (names and values) that let a mismatch be printed and found.

#ifndef UTIL_SYNCLOG_H
#define UTIL_SYNCLOG_H

#if defined _MSC_VER
    #pragma once
#endif

#include <new>
#include "NetPtr.h"
#include "netcontent.h"
#include "netmemory.h"
#include "SyncToken.h"
#include "EASTL/fixed_vector.h"
#include "rw/math/vpu/matrix44affine.h"

namespace xcore {
class Allocator;
} // namespace xcore

namespace Sk8 {

/// The checksum of the synced values at a sync level and scope (the world or one entity), and the
/// list of tokens logged with them, allocated from memory blocks the log owns.
class SyncLog : public Net::PtrBase
{
public:
    enum SyncLevel
    {
        SL_None = 0,
        SL_Low = 1,
        SL_Med = 2,
        SL_High = 3,
        SL_Count = 4,
    };

    enum SyncScope
    {
        SS_World = 0,
        SS_Entity = 1,
    };

    enum
    {
        MAX_SYNC_BLOCKS = 32,
    };

    typedef eastl::fixed_vector<void *,32,1,eastl::allocator> BlockVector;
private:
    SyncToken *mHead;
    SyncToken *mTail;
    unsigned int mCRC;
    SyncLog::SyncLevel mLevel;
    SyncLog::SyncScope mScope;
    eastl::fixed_vector<void *,32,1,eastl::allocator> mUsed;
    unsigned int mBytesAllocated;
    char *mBlock;
    unsigned int mBegin;
    unsigned int mEnd;

public:
    SyncLog(SyncLog::SyncLevel level, SyncLog::SyncScope scope);

private:
    // Not copyable: declared, never defined (the PDB lists both as private user members).
    SyncLog(const SyncLog &);
    SyncLog &operator=(const SyncLog &);

public:
    virtual ~SyncLog();

    // 0x82A5EFE0
    unsigned int GetCheckSum() const
    {
        return mCRC;
    }

    // 0x8283E860
    SyncLog::SyncLevel GetSyncLevel() const
    {
        return mLevel;
    }

    // 0x82A3ADA8
    SyncLog::SyncScope GetSyncScope() const
    {
        return mScope;
    }

    // 0x8283E870
    void AddToken(SyncToken *token)
    {
        if (mTail == NULL)
            mHead = token;
        else
            mTail->mNext = token;
        mTail = token;
    }

    // 0x8283E8A0
    void AddBytes(const void *data, unsigned int bytes)
    {
        mCRC *= 33;
        const unsigned int crc = Net::GetCRC(data, bytes);
        mCRC += crc;
    }

    void PrintToFile(const char *filename) const;

    void Append(SyncLog &src);

    void Clear();

    void *Allocate(unsigned int size, unsigned int alignment);

    // 0x82A5EFF0
    static void *operator new(unsigned int size, const char *debugName)
    {
        return Net::OnlineAlloc(size, debugName);
    }

    // 0x830C2440
    static void operator delete(void *ptr)
    {
        Net::OnlineFree(ptr);
    }

    static void operator delete(void *, const char *);

private:
    void AllocateBlock();
};

xcore::Allocator &GetSyncAllocator();

extern unsigned int gHighWaterMark[4];

/**
  \brief Adds a value's bytes to the log's checksum.
*/
// 0x828412D8: <int> (0x82A15A28 <unsigned int>, 0x82A3D1A8 <float>, 0x82D8D248 <Quaternion>,
// 0x828413D0 <FastString<30>>, 0x82A3DAA8 <FastString<36>>)
template <typename T>
inline void DoCRC(SyncLog &log, const T &value)
{
    log.AddBytes(&value, sizeof(T));
}

/**
  \brief Adds a bool to the log's checksum as an int, 1 for true.
*/
// 0x8283E908
template <>
inline void DoCRC<bool>(SyncLog &log, const bool &value)
{
    int intValue = value ? 1 : 0;
    log.AddBytes(&intValue, sizeof(intValue));
}

/**
  \brief Adds a vector's x, y and z to the log's checksum (not its padding word).
*/
// 0x82A3ADB8
template <>
inline void DoCRC<rw::math::vpu::Vector3>(SyncLog &log, const rw::math::vpu::Vector3 &value)
{
    log.AddBytes(&value, 3 * sizeof(float));
}

/**
  \brief Adds the four rows of an affine matrix to the log's checksum, each as a Vector3.
*/
// 0x82A40128
template <>
inline void DoCRC<rw::math::vpu::Matrix44Affine>(SyncLog &log, const rw::math::vpu::Matrix44Affine &value)
{
    DoCRC(log, value.xAxis);
    DoCRC(log, value.yAxis);
    DoCRC(log, value.zAxis);
    DoCRC(log, value.wAxis);
}

/**
  \brief Creates a value token in the log's memory.
  \return The token, or NULL when the log could not allocate it.
*/
// 0x82841248: <bool> (0x82841340 <int>, 0x82A16280 <unsigned int>, 0x82A3D210 <float>,
// 0x82A425E0 <Vector3>, 0x82A42048 <Matrix44Affine>, 0x82D94270 <Quaternion>,
// 0x82857BD0 <FastString<30>>, 0x82A4CFC0 <FastString<36>>)
template <typename T>
inline SyncToken *MakeValueToken(SyncLog &log, const char *name, const T &value)
{
    return new (log.Allocate(sizeof(ValueSyncToken<T>), __alignof(ValueSyncToken<T>))) ValueSyncToken<T>(name, value);
}

/**
  \brief Creates an array element token in the log's memory.
  \return The token, or NULL when the log could not allocate it.
*/
// 0x82A81698: <bool> (0x82D94150 <float>, 0x82D941E0 <int>, 0x82D7FCC0 <Vector3>,
// 0x82A46A98 <Matrix44Affine>)
template <typename T>
inline SyncToken *MakeValueArrayToken(SyncLog &log, const char *name, const T &value, int index)
{
    return new (log.Allocate(sizeof(ValueSyncTokenArray<T>), __alignof(ValueSyncTokenArray<T>))) ValueSyncTokenArray<T>(name, value, index);
}

/**
  \brief Creates a table push or pop token in the log's memory.
  \return The token, or NULL when the log could not allocate it.
*/
// 0x828466B0
inline SyncToken *MakeTableToken(SyncLog &log, const char *name, TableSyncToken::Mode mode)
{
    return new (log.Allocate(sizeof(TableSyncToken), __alignof(TableSyncToken))) TableSyncToken(name, mode);
}

} // namespace Sk8

#endif // UTIL_SYNCLOG_H
