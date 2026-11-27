// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The messages of an online game: the factory that makes a message from its MessageType, reading
/// and writing a message (its type byte, then its members) with a ByteStream, and the Pack/Unpack
/// members of the message classes.

#include "netmessages.h"

#include "netcontent.h"
#include "Util/ByteStream.h"
#include "scaffold/core/memory/memcategories.h"   // kMemCategory_Online, operator new (MemCategoryID, name, flags)

#include "EASTL/algorithm.h"

#include <limits.h>
#include <string.h>

/**
  \brief Reads a message: its type byte, then the members of a new message of that type.
  \param bs   The stream to read from.
  \param ptr  Takes the new message.
*/
// 0x833B70A8
// (#line: body from line 17 as in the original file; the assert reports line 21.)
void ReadMessage(Sk8::ByteStream &bs, Sk8::Net::Ptr<Sk8::Net::Message> &ptr)
#line 17
{
    unsigned char type = 0;
    bs.Read(type);
    ptr = Sk8::Net::Message::Create(type);
    XCORE_ASSERT(ptr != NULL);
    if (ptr != NULL)
    {
        ptr->Unpack(bs);
    }
}

/**
  \brief Writes a message: its type byte, then its members.
  \param bs   The stream to write to.
  \param ptr  The message.
*/
// 0x833B5A08
void WriteMessage(Sk8::ByteStream &bs, const Sk8::Net::Ptr<Sk8::Net::Message> &ptr)
{
    const unsigned char type = ptr->GetType();
    bs.Write(type);
    ptr->Pack(bs);
}

/**
  \brief Reads a message (ReadMessage) from a stream that has no error and is not at its end.
  \param bs   The stream to read from.
  \param ptr  Takes the new message.
  \return     bs.
*/
// 0x833B7198
// (#line: body from line 40 as in the original file; the asserts report lines 41 and 42.)
Sk8::ByteStream &operator>>(Sk8::ByteStream &bs, Sk8::Net::Ptr<Sk8::Net::Message> &ptr)
#line 40
{
    XCORE_ASSERT(!bs.HadError());
    XCORE_ASSERT(bs.GetPos() != bs.GetSize());
    ReadMessage(bs, ptr);
    return bs;
}

/**
  \brief Writes a message (WriteMessage) to a stream that has no error.
  \param bs   The stream to write to.
  \param ptr  The message (not NULL).
  \return     bs.
*/
// 0x833B5AB8
// (#line: body from line 50 as in the original file; the asserts report lines 51 and 52.)
Sk8::ByteStream &operator<<(Sk8::ByteStream &bs, const Sk8::Net::Ptr<Sk8::Net::Message> &ptr)
#line 50
{
    XCORE_ASSERT(!bs.HadError());
    XCORE_ASSERT(ptr != NULL);
    WriteMessage(bs, ptr);
    return bs;
}

namespace Sk8 {
namespace Net {

/**
  \brief Makes a message of type T from the online memory category (kFactory holds one per
         MessageType).
  \return  The new message, with no references yet.
*/
// 0x833B6D48: CreateMsg<Message_Broadcast>
// 0x833B3E80: CreateMsg<Message_Broadcasted>
// 0x833B3F18: CreateMsg<Message_GameLoadDone>
// 0x833B7B30: CreateMsg<Message_GameSync>
// 0x833B6DD8: CreateMsg<Message_GameReset>
// 0x833B3FA8: CreateMsg<Message_GameRequest>
// 0x833B4040: CreateMsg<Message_GameAttributes>
// 0x833B40D0: CreateMsg<Message_GameComplete>
// 0x833B4160: CreateMsg<Message_GameResults>
// 0x833B4208: CreateMsg<Message_GameAllPlayersComplete>
// 0x833B4298: CreateMsg<Message_GameFinalResults>
// 0x833B4348: CreateMsg<Message_GameTimersData>
// 0x833B43D8: CreateMsg<Message_GameExitPostChallenge>
// 0x833B4468: CreateMsg<Message_GameLoadRequest>
// 0x833B44F8: CreateMsg<Message_GameResetAttributes>
// 0x833B4588: CreateMsg<Message_GameRequestReset>
// 0x833B4618: CreateMsg<Message_GameRequestChange>
// 0x833B46B8: CreateMsg<Message_GameChange>
// 0x833B4760: CreateMsg<Message_GameRemovePlayer>
// 0x833B47F8: CreateMsg<Message_GameRecipeRequest>
// 0x833B4890: CreateMsg<Message_GameRecipeHead>
// 0x833B4930: CreateMsg<Message_GameRecipeData>
// 0x833B49D0: CreateMsg<Message_GameQOSInfo>
// 0x833B4A68: CreateMsg<Message_UploadMetaData>
// 0x833B4B08: CreateMsg<Message_UploadStart>
// 0x833B4BA0: CreateMsg<Message_UploadBatch>
// 0x833B4C38: CreateMsg<Message_UploadChunk>
// 0x833B4CD8: CreateMsg<Message_UploadResponse>
// 0x833B7760: CreateMsg<Message_UploadComplete>
// 0x833B4D70: CreateMsg<Message_AdidasKeyRequest>
// 0x833B77B8: CreateMsg<Message_AdidasKeyResult>
template <typename T>
Message *CreateMsg()
{
    return new (kMemCategory_Online, "Net::Messages", EA::Allocator::MEM_TEMP) T;
}

/// The message factories, indexed by MessageType (MT_Invalid has none).
Message *(*kFactory[32])() =
{
    NULL,
    CreateMsg<Message_Broadcast>,
    CreateMsg<Message_Broadcasted>,
    CreateMsg<Message_GameLoadDone>,
    CreateMsg<Message_GameSync>,
    CreateMsg<Message_GameReset>,
    CreateMsg<Message_GameRequest>,
    CreateMsg<Message_GameAttributes>,
    CreateMsg<Message_GameComplete>,
    CreateMsg<Message_GameResults>,
    CreateMsg<Message_GameAllPlayersComplete>,
    CreateMsg<Message_GameFinalResults>,
    CreateMsg<Message_GameTimersData>,
    CreateMsg<Message_GameExitPostChallenge>,
    CreateMsg<Message_GameLoadRequest>,
    CreateMsg<Message_GameResetAttributes>,
    CreateMsg<Message_GameRequestReset>,
    CreateMsg<Message_GameRequestChange>,
    CreateMsg<Message_GameChange>,
    CreateMsg<Message_GameRemovePlayer>,
    CreateMsg<Message_GameRecipeRequest>,
    CreateMsg<Message_GameRecipeHead>,
    CreateMsg<Message_GameRecipeData>,
    CreateMsg<Message_GameQOSInfo>,
    CreateMsg<Message_UploadMetaData>,
    CreateMsg<Message_UploadStart>,
    CreateMsg<Message_UploadBatch>,
    CreateMsg<Message_UploadChunk>,
    CreateMsg<Message_UploadResponse>,
    CreateMsg<Message_UploadComplete>,
    CreateMsg<Message_AdidasKeyRequest>,
    CreateMsg<Message_AdidasKeyResult>
};

/**
  \brief Makes a message from its type id (through kFactory).
  \param type  The message type (a MessageType other than MT_Invalid).
  \return      The new message, with no references yet.
*/
// 0x833B2D28
// (#line: body from line 121 as in the original file; the asserts report lines 122 and 124.)
Message *Message::Create(unsigned char type)
#line 121
{
    XCORE_ASSERT(type < MT_Count && type != MT_Invalid);
    Message *ptr = kFactory[type]();
    XCORE_ASSERT(ptr && ptr->GetType() == type);
    return ptr;
}

/**
  \brief Writes the message to broadcast (its type and members).
*/
// 0x833B5B30
// (#line: body from line 131 as in the original file; the assert reports line 132.)
void Message_Broadcast::Pack(Sk8::ByteStream &bs) const
#line 131
{
    XCORE_ASSERT(mMessage != NULL);
    WriteMessage(bs, mMessage);
}

/**
  \brief Reads the message to broadcast.
*/
// 0x833B7210
// (#line: body from line 139 as in the original file; the assert reports line 140.)
void Message_Broadcast::Unpack(Sk8::ByteStream &bs)
#line 139
{
    XCORE_ASSERT(mMessage == NULL);
    ReadMessage(bs, mMessage);
}

/**
  \brief Writes the sender's id, then the broadcast message (its type and members).
*/
// 0x833B5B98
// (#line: body from line 147 as in the original file; the assert reports line 148.)
void Message_Broadcasted::Pack(Sk8::ByteStream &bs) const
#line 147
{
    XCORE_ASSERT(mMessage != NULL);
    bs.Write(mFromID);
    WriteMessage(bs, mMessage);
}

/**
  \brief Reads the sender's id, then the broadcast message.
*/
// 0x833B7278
// (#line: body from line 156 as in the original file; the assert reports line 157.)
void Message_Broadcasted::Unpack(Sk8::ByteStream &bs)
#line 156
{
    XCORE_ASSERT(mMessage == NULL);
    bs.Read(mFromID);
    ReadMessage(bs, mMessage);
}

/**
  \brief Writes the frame, the checksum and the game commands.
*/
// 0x833B5BF8
// (#line: body from line 165 as in the original file; the assert reports line 173.)
void Message_GameSync::Pack(Sk8::ByteStream &bs) const
#line 165
{
    bs.Write(mFrame);
    bs.Write(mCheckSum);

    // The command count, and each command's receiver, type and data size, go in one byte
    // each (a command holds at most Command::MAX_COMMAND_SIZE, 255, bytes of data); the
    // command's data follows its header. Receiver ids and types are sent as their low byte
    // only.
    XCORE_ASSERT(mGameCommands.size() <= UCHAR_MAX);
    // One byte variable holds the command count, then each command's data size (the binary's
    // frame shares the slot).
    unsigned char size = static_cast<unsigned char>(mGameCommands.size());
    bs.Write(size);

    for (const Sk8::Command *command = mGameCommands.begin(), *commandEnd = mGameCommands.end(); command != commandEnd; ++command)
    {
        const unsigned char receiverID = static_cast<unsigned char>(command->GetReceiverID());
        const unsigned char type = static_cast<unsigned char>(command->GetType());
        size = static_cast<unsigned char>(command->GetDataSize());
        bs.Write(receiverID);
        bs.Write(type);
        bs.Write(size);
        if (size != 0)
        {
            bs.WriteBytes(command->GetDataPtr(), size);
        }
    }
}

/**
  \brief Reads the frame, the checksum and the game commands (replacing the current ones).
*/
// 0x833B7C90
void Message_GameSync::Unpack(Sk8::ByteStream &bs)
{
    bs.Read(mFrame);
    bs.Read(mCheckSum);

    // As in Pack, one byte variable holds the command count, then each command's data size.
    unsigned char size = 0;
    bs.Read(size);
    const unsigned char commandCount = size;
    mGameCommands.clear();

    for (unsigned char i = 0; i < commandCount; ++i)
    {
        unsigned char receiverID = 0;
        unsigned char type = 0;
        size = 0;
        const char *data = NULL;
        bs.Read(receiverID);
        bs.Read(type);
        bs.Read(size);
        const unsigned int dataSize = size;
        if (dataSize != 0)
        {
            // The data is read in place: the new command copies it out of the stream's buffer.
            data = bs.GetCurrentDataPtr();
            bs.SetPos(bs.GetPos() + dataSize);
        }

        mGameCommands.push_back(Sk8::Command(receiverID, type, data, dataSize));
    }
}

/**
  \brief Creates a lobby reset with no players (every peer id -1).
*/
// 0x833B5D28
Message_GameReset::Message_GameReset()
    : mResetType(Reset_LobbySkate)
{
    // eastl::fill takes the value by reference: that makes this unit emit INVALID_PEERID, as the
    // binary's sk8network_lib.obj does (an integral const is emitted only when bound to a
    // reference; no code addresses the copy). The inlined fill is this function's whole loop.
    eastl::fill(mPlayerPeerIDs, mPlayerPeerIDs + MAX_GAME_PLAYERS, INVALID_PEERID);
}

/**
  \brief Writes the players' peer ids and the reset type.
*/
// 0x833B5E20
void Message_GameReset::Pack(Sk8::ByteStream &bs) const
{
    bs.Write(mPlayerPeerIDs, MAX_GAME_PLAYERS);
    bs.WriteEnum(mResetType);
}

/**
  \brief Reads the players' peer ids and the reset type.
*/
// 0x833B5E80
void Message_GameReset::Unpack(Sk8::ByteStream &bs)
{
    bs.Read(mPlayerPeerIDs, MAX_GAME_PLAYERS);
    bs.ReadEnum(mResetType);
}

/**
  \brief Writes the request and its value.
*/
// 0x833B5ED8
void Message_GameRequest::Pack(Sk8::ByteStream &bs) const
{
    bs.Write(mRequest);
    bs.Write(mValue);
}

/**
  \brief Reads the request and its value.
*/
// 0x833B5F30
void Message_GameRequest::Unpack(Sk8::ByteStream &bs)
{
    bs.Read(mRequest);
    bs.Read(mValue);
}

/**
  \brief Writes the game attribute values (in AttributeType order) and the lock time.
*/
// 0x833B72D8
void Message_GameAttributes::Pack(Sk8::ByteStream &bs) const
{
    for (int attribute = 0; attribute < Attribute_Count; ++attribute)
    {
        bs.WriteString(mAttributes[attribute]);
    }

    bs.Write(mLockTime);
}

/**
  \brief Reads the game attribute values (in AttributeType order) and the lock time.
*/
// 0x833B7360
void Message_GameAttributes::Unpack(Sk8::ByteStream &bs)
{
    for (int attribute = 0; attribute < Attribute_Count; ++attribute)
    {
        // As ReadString does: a value of MAX_ATTRIBUTE_VALUE_SIZE characters gets its terminator
        // one past the end of its buffer.
        bs.ReadString(mAttributes[attribute], MAX_ATTRIBUTE_VALUE_SIZE);
    }

    bs.Read(mLockTime);
}

/**
  \brief Writes the game attribute values to reset to (in AttributeType order).
*/
// 0x833B73E0
void Message_GameResetAttributes::Pack(Sk8::ByteStream &bs) const
{
    for (int attribute = 0; attribute < Attribute_Count; ++attribute)
    {
        bs.WriteString(mAttributes[attribute]);
    }
}

/**
  \brief Reads the game attribute values to reset to (in AttributeType order).
*/
// 0x833B7458
void Message_GameResetAttributes::Unpack(Sk8::ByteStream &bs)
{
    for (int attribute = 0; attribute < Attribute_Count; ++attribute)
    {
        bs.ReadString(mAttributes[attribute], MAX_ATTRIBUTE_VALUE_SIZE);
    }
}

/**
  \brief Writes the player's event time, score, finish reason and ranking.
*/
// 0x833B5F88
void Message_GameResults::Pack(Sk8::ByteStream &bs) const
{
    bs.Write(mEventTime);
    bs.Write(mScore);
    bs.Write(mFinishReason);
    bs.Write(mRanking);
}

/**
  \brief Reads the player's event time, score, finish reason and ranking.
*/
// 0x833B6000
void Message_GameResults::Unpack(Sk8::ByteStream &bs)
{
    bs.Read(mEventTime);
    bs.Read(mScore);
    bs.Read(mFinishReason);
    bs.Read(mRanking);
}

/**
  \brief Creates final results with no players (all stats 0).
*/
// 0x833B3D58
Message_GameFinalResults::Message_GameFinalResults()
{
    memset(mPlayerStats, 0, sizeof(mPlayerStats));
    mPlayerCount = 0;
}

/**
  \brief Writes the stats of every player slot (finish reason, id, ranking, score, time and
         progression points) and the player count.
*/
// 0x833B60D8
void Message_GameFinalResults::Pack(Sk8::ByteStream &bs) const
{
    for (int i = 0; i < MAX_GAME_PLAYERS; ++i)
    {
        bs.Write(mPlayerStats[i].mFinishReason);
        bs.Write(mPlayerStats[i].mID);
        bs.Write(mPlayerStats[i].mRanking);
        bs.Write(mPlayerStats[i].mScore);
        bs.Write(mPlayerStats[i].mTime);
        bs.Write(mPlayerStats[i].mProgressionPoints);
    }

    bs.Write(mPlayerCount);
}

/**
  \brief Reads the stats of every player slot (in Pack's order) and the player count.
*/
// 0x833B6180
void Message_GameFinalResults::Unpack(Sk8::ByteStream &bs)
{
    for (int i = 0; i < MAX_GAME_PLAYERS; ++i)
    {
        bs.Read(mPlayerStats[i].mFinishReason);
        bs.Read(mPlayerStats[i].mID);
        bs.Read(mPlayerStats[i].mRanking);
        bs.Read(mPlayerStats[i].mScore);
        bs.Read(mPlayerStats[i].mTime);
        bs.Read(mPlayerStats[i].mProgressionPoints);
    }

    bs.Read(mPlayerCount);
}

/**
  \brief Writes the game's open, lock, maximum, hurry and results display times.
*/
// 0x833B6228
void Message_GameTimersData::Pack(Sk8::ByteStream &bs) const
{
    bs.Write(mGameOpenTime);
    bs.Write(mGameLockTime);
    bs.Write(mMaxGameTime);
    bs.Write(mHurryTime);
    bs.Write(mResultsDisplayTime);
}

/**
  \brief Reads the game's open, lock, maximum, hurry and results display times.
*/
// 0x833B62B0
void Message_GameTimersData::Unpack(Sk8::ByteStream &bs)
{
    bs.Read(mGameOpenTime);
    bs.Read(mGameLockTime);
    bs.Read(mMaxGameTime);
    bs.Read(mHurryTime);
    bs.Read(mResultsDisplayTime);
}

/**
  \brief Writes the request number.
*/
// 0x833B6338
void Message_GameLoadRequest::Pack(Sk8::ByteStream &bs) const
{
    bs.Write(mRequestNumber);
}

/**
  \brief Reads the request number.
*/
// 0x833B6350
void Message_GameLoadRequest::Unpack(Sk8::ByteStream &bs)
{
    bs.Read(mRequestNumber);
}

/**
  \brief Writes the reset type.
*/
// 0x833B6368
void Message_GameRequestReset::Pack(Sk8::ByteStream &bs) const
{
    bs.WriteEnum(mResetType);
}

/**
  \brief Reads the reset type.
*/
// 0x833B63A0
void Message_GameRequestReset::Unpack(Sk8::ByteStream &bs)
{
    bs.ReadEnum(mResetType);
}

/**
  \brief Writes the challenge type and key asked for.
*/
// 0x833B63B8
void Message_GameRequestChange::Pack(Sk8::ByteStream &bs) const
{
    bs.WriteEnum(mChallengeType);
    bs.Write(mChallengeKey);
}

/**
  \brief Reads the challenge type and key asked for.
*/
// 0x833B6418
void Message_GameRequestChange::Unpack(Sk8::ByteStream &bs)
{
    bs.ReadEnum(mChallengeType);
    bs.Read(mChallengeKey);
}

/**
  \brief Writes the challenge type and key, the change time and whether the challenge changes.
*/
// 0x833B6470
void Message_GameChange::Pack(Sk8::ByteStream &bs) const
{
    bs.WriteEnum(mChallengeType);
    bs.Write(mChallengeKey);
    bs.Write(mChangeTime);
    bs.Write(mChange);
}

/**
  \brief Reads the challenge type and key, the change time and whether the challenge changes.
*/
// 0x833B64F0
void Message_GameChange::Unpack(Sk8::ByteStream &bs)
{
    bs.ReadEnum(mChallengeType);
    bs.Read(mChallengeKey);
    bs.Read(mChangeTime);
    bs.Read(mChange);
}

/**
  \brief Writes the removed player's user id and last frame.
*/
// 0x833B6568
void Message_GameRemovePlayer::Pack(Sk8::ByteStream &bs) const
{
    bs.Write(mUserId);
    bs.Write(mLastFrame);
}

/**
  \brief Reads the removed player's user id and last frame.
*/
// 0x833B65C0
void Message_GameRemovePlayer::Unpack(Sk8::ByteStream &bs)
{
    bs.Read(mUserId);
    bs.Read(mLastFrame);
}

/**
  \brief Writes the id of the peer whose recipe is asked for.
*/
// 0x833B6618
void Message_GameRecipeRequest::Pack(Sk8::ByteStream &bs) const
{
    bs.Write(mPeerId);
}

/**
  \brief Reads the id of the peer whose recipe is asked for.
*/
// 0x833B6630
void Message_GameRecipeRequest::Unpack(Sk8::ByteStream &bs)
{
    bs.Read(mPeerId);
}

/**
  \brief Writes the peer id, the recipe's size and its CRC.
*/
// 0x833B6648
void Message_GameRecipeHead::Pack(Sk8::ByteStream &bs) const
{
    bs.Write(mPeerId);
    bs.Write(mSize);
    bs.Write(mCRC);
}

/**
  \brief Reads the peer id, the recipe's size and its CRC.
*/
// 0x833B66B0
void Message_GameRecipeHead::Unpack(Sk8::ByteStream &bs)
{
    bs.Read(mPeerId);
    bs.Read(mSize);
    bs.Read(mCRC);
}

/**
  \brief Writes the peer id, the chunk's size and index, then its mSize bytes of recipe data.
*/
// 0x833B6718
void Message_GameRecipeData::Pack(Sk8::ByteStream &bs) const
{
    bs.Write(mPeerId);
    bs.Write(mSize);
    bs.Write(mChunk);
    bs.WriteBytes(mData, mSize);
}

/**
  \brief Reads the peer id, the chunk's size and index, then its mSize bytes of recipe data.
*/
// 0x833B6778
void Message_GameRecipeData::Unpack(Sk8::ByteStream &bs)
{
    bs.Read(mPeerId);
    bs.Read(mSize);
    bs.Read(mChunk);
    bs.ReadBytes(mData, mSize);
}

/**
  \brief Writes the average and worst ping and the jitter.
*/
// 0x833B67D8
void Message_GameQOSInfo::Pack(Sk8::ByteStream &bs) const
{
    bs.Write(mAvgPing);
    bs.Write(mWorstPing);
    bs.Write(mJitter);
}

/**
  \brief Reads the average and worst ping and the jitter.
*/
// 0x833B6840
void Message_GameQOSInfo::Unpack(Sk8::ByteStream &bs)
{
    bs.Read(mAvgPing);
    bs.Read(mWorstPing);
    bs.Read(mJitter);
}

/**
  \brief Writes the upload's content type, size, slot, CRC and file extension.
*/
// 0x833B74C8
void Message_UploadMetaData::Pack(Sk8::ByteStream &bs) const
{
    bs.WriteEnum(mType);
    bs.Write(mSize);
    bs.Write(mSlot);
    bs.Write(mCRC);
    bs.WriteString(mExtension);
}

/**
  \brief Reads the upload's content type, size, slot, CRC and file extension.
*/
// 0x833B7590
void Message_UploadMetaData::Unpack(Sk8::ByteStream &bs)
{
    bs.ReadEnum(mType);
    bs.Read(mSize);
    bs.Read(mSlot);
    bs.Read(mCRC);
    // As ReadString does: an extension of 4 characters gets its terminator one past mExtension.
    bs.ReadString(mExtension, sizeof(mExtension));
}

/**
  \brief Writes the result of the upload's start.
*/
// 0x833B68A8
void Message_UploadStart::Pack(Sk8::ByteStream &bs) const
{
    bs.WriteEnum(mResult);
}

/**
  \brief Reads the result of the upload's start.
*/
// 0x833B68E0
void Message_UploadStart::Unpack(Sk8::ByteStream &bs)
{
    bs.ReadEnum(mResult);
}

/**
  \brief Writes the batch's id and CRC.
*/
// 0x833B68F8
void Message_UploadBatch::Pack(Sk8::ByteStream &bs) const
{
    bs.Write(mBatchId);
    bs.Write(mBatchCRC);
}

/**
  \brief Reads the batch's id and CRC.
*/
// 0x833B6950
void Message_UploadBatch::Unpack(Sk8::ByteStream &bs)
{
    bs.Read(mBatchId);
    bs.Read(mBatchCRC);
}

/**
  \brief Writes a checksum of the chunk (the CRC of its data plus its id and size), its id, its
         size and its data.
*/
// 0x833B69A8
void Message_UploadChunk::Pack(Sk8::ByteStream &bs) const
{
    const unsigned int crc = GetCRC(mData, mSize) + mChunkId + mSize;
    bs.Write(crc);
    bs.Write(mChunkId);
    bs.Write(mSize);
    bs.WriteBytes(mData, mSize);
}

/**
  \brief Reads the chunk's checksum, id, size and data; mValid tells whether the checksum
         matches the data.
*/
// 0x833B6A30
void Message_UploadChunk::Unpack(Sk8::ByteStream &bs)
{
    unsigned int crc = 0;
    bs.Read(crc);
    bs.Read(mChunkId);
    bs.Read(mSize);
    bs.ReadBytes(mData, mSize);
    mValid = crc == GetCRC(mData, mSize) + mChunkId + mSize;
}

/**
  \brief Writes the batch's id, the mask of the chunks received and the batch's CRC.
*/
// 0x833B6AD0
void Message_UploadResponse::Pack(Sk8::ByteStream &bs) const
{
    bs.Write(mBatchId);
    bs.Write(mMask);
    bs.Write(mCRC);
}

/**
  \brief Reads the batch's id, the mask of the chunks received and the batch's CRC.
*/
// 0x833B6B38
void Message_UploadResponse::Unpack(Sk8::ByteStream &bs)
{
    bs.Read(mBatchId);
    bs.Read(mMask);
    bs.Read(mCRC);
}

/**
  \brief Writes the upload's result and the URL of the uploaded content.
*/
// 0x833B7630
void Message_UploadComplete::Pack(Sk8::ByteStream &bs) const
{
    bs.WriteEnum(mResult);
    bs.WriteString(mUrl);
}

/**
  \brief Reads the upload's result and the URL of the uploaded content.
*/
// 0x833B7BF0
void Message_UploadComplete::Unpack(Sk8::ByteStream &bs)
{
    bs.ReadEnum(mResult);
    bs.ReadString(mUrl);
}

/**
  \brief Writes the request's result and the adidas key.
*/
// 0x833B76C8
void Message_AdidasKeyResult::Pack(Sk8::ByteStream &bs) const
{
    bs.WriteEnum(mResult);
    bs.WriteString(mKey);
}

/**
  \brief Reads the request's result and the adidas key.
*/
// 0x833B7C40
void Message_AdidasKeyResult::Unpack(Sk8::ByteStream &bs)
{
    bs.ReadEnum(mResult);
    bs.ReadString(mKey);
}

} // namespace Net
} // namespace Sk8
