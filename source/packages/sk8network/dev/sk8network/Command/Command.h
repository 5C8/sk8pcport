// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Command: a command of the simulation: a type, the id of the object that receives it and up
/// to MAX_COMMAND_SIZE bytes of data, packed and unpacked with a ByteStream.

#ifndef COMMAND_COMMAND_H
#define COMMAND_COMMAND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"
#include "Util/ByteStream.h"

#include <string.h>

namespace Sk8 {

/// A simulation command (player and AI spawns, input, teleports, contacts: the command data classes
/// of command/commanddata.h, each naming its type DATA_TYPE). It holds a copy of the packed data,
/// which the receiver unpacks with GetData; copying a command copies mDataSize bytes of it.
class Command
{
public:
    enum
    {
        MAX_COMMAND_SIZE = 255,
    };

private:
    unsigned int mType;
    unsigned int mReceiverID;
    unsigned int mDataSize;
    char mData[MAX_COMMAND_SIZE];

public:
    Command();
    Command(unsigned int, unsigned int);

    // 0x82A5FFD8
    Command(unsigned int receiverID, unsigned int type, const char *data, unsigned int size)
        : mType(type), mReceiverID(receiverID), mDataSize(size)
    {
        if (data != NULL && size != 0)
            memcpy(mData, data, size);
    }

    /**
      \brief A command carrying a command data object (type T::DATA_TYPE, data packed by T::Pack).
    */
    // 0x82A627C8: Command<Sk8::SkateboardContactsData> (13 instantiations)
    template <typename T>
    Command(unsigned int receiverID, const T &data)
        : mType(T::DATA_TYPE), mReceiverID(receiverID), mDataSize(0)
    {
        SetData(data);
    }

    // 0x82A61AA0
    Command(const Command &src) { *this = src; }

    unsigned int GetType() const { return mType; }                // 0x82A15C58
    unsigned int GetReceiverID() const { return mReceiverID; }    // 0x82A15C68
    unsigned int GetDataSize() const { return mDataSize; }        // 0x82A15C78
    const char *GetDataPtr() const { return mData; }              // 0x82A15C88

    /// Unpacks the data into a command data object of the command's type (with T::Unpack).
    // 0x82A3D478: GetData<Sk8::PlayerSpawnData> (13 instantiations)
    template <typename T> void GetData(T &data) const
    {
        XCORE_ASSERT(mType == T::DATA_TYPE);
        ByteStream bs;
        bs.Attach(const_cast<char *>(mData), mDataSize);
        data.Unpack(bs);
    }

    // 0x82A60048
    Command &operator=(const Command &src)
    {
        mType = src.mType;
        mReceiverID = src.mReceiverID;
        mDataSize = src.mDataSize;
        if (mDataSize != 0)
            memcpy(mData, src.mData, mDataSize);
        return *this;
    }

private:
    /**
      \brief Packs a command data object into the command (type T::DATA_TYPE, data written by
             T::Pack); asserts that it fit in MAX_COMMAND_SIZE bytes.
    */
    // 0x82A61010: SetData<Sk8::SkateboardContactsData> (13 instantiations)
    template <typename T> void SetData(const T &data)
    {
        mType = T::DATA_TYPE;

        ByteStream bs;
        bs.Attach(mData, MAX_COMMAND_SIZE);
        data.Pack(bs);

        // What Pack wrote; a write that did not fit wrote nothing and set the stream's error flag.
        mDataSize = bs.GetPos();

        XCORE_ASSERT(!bs.HadError());
    }
};

} // namespace Sk8

#endif // COMMAND_COMMAND_H
