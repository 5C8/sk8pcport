// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameTalk 1.8.0: GameTalkManager (the connection singleton and its message handlers),
/// GameTalkMessage (building, serializing and parsing messages), EndianSwap and the memory hooks.
///
/// GameTalk shipped without debug info, so this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions; names after GameTalk 4.5.4 and Skate 2's GameTalk 2.5.8
/// where the code matches). The asserts sit on the lines the binary passes (the blank-line runs
/// between functions keep them there); the definition order
/// follows Skate 2's lines, UNPROVEN for the functions 2.5.8 lacks.

#include <ctype.h>
#include <string.h>
#include <ppcintrinsics.h>
#include "gametalk/gametalk.h"
#include "gametalk/igametalkprotocol.h"
#include "xcore/xcore.h" // GameTalk.obj has xcore's header data (kTimeoutNone, <new>, rwmath)

namespace EA {
namespace GameTalk {

/// A registered message handler: the channel filter and the function that receives the messages
/// matching it (local to this file; gametalk.h only declares it).
class GameTalkHandler
{
public:
    // 0x830F5220
    GameTalkHandler(const char *channelId, GameTalkHandlerFnc *handlerFnc)
    : mChannelId(channelId), mGameTalkHandlerFnc(handlerFnc) {}

    // 0x830F5230
    ~GameTalkHandler() {}

    // 0x830F5238
    const char *GetChannelId() const { return mChannelId; }

    // 0x830F5240
    GameTalkHandlerFnc *GetHandlerFnc() const { return mGameTalkHandlerFnc; }

    // 0x830F5248
    void Invoke(GameTalkMessage *message)
    {
        if (mGameTalkHandlerFnc)
            mGameTalkHandlerFnc(message);
    }

    // 0x830F57C0: operator new(unsigned int); 0x830F57E0: operator delete(void *)
    USE_GAMETALK_ALLOC("GameTalkHandler")

private:
    const char *mChannelId;
    GameTalkHandlerFnc *mGameTalkHandlerFnc;
};

/// One key of a GameTalkMessage: the key string, the format of its content, the content and its
/// size in bytes (local to this file; GameTalkMessage reads the members directly).
class KeyContent
{
    friend class GameTalkMessage;

public:
    // 0x830F5268
    KeyContent(const char *key, FormatTypes format, const void *content, int size)
    : mKey((char *)key), mFormat(format), mContent((void *)content), mSize(size) {}

    // 0x830F57F0: operator new(unsigned int); 0x830F5810: operator delete(void *)
    USE_GAMETALK_ALLOC("KeyContent")

private:
    char *mKey;
    int mFormat;
    void *mContent;
    int mSize;
};

} // namespace GameTalk
} // namespace EA


/**
  \brief Compares two strings, ignoring case.
  \return True when the strings are equal.
*/
// 0x830F5188
bool StrIEqual(const char *a, const char *b)
{
    while (*a && *b)
    {
        if (tolower(*a++) != tolower(*b++))
            return false;
    }
    return *a == *b;
}

EA::GameTalk::GameTalkManager *EA::GameTalk::GameTalkManager::sInstance = NULL;

/**
  \brief Constructor: hooks the connection's receiver callback, allocates the handler slots.
  \param protocol          The connection to the GameTalk server.
  \param maxHandlersCount  How many message handlers can be registered at once.
*/
// 0x830F69E0
EA::GameTalk::GameTalkManager::GameTalkManager(IGameTalkProtocol *protocol, int maxHandlersCount)
: mGameTalkProtocol(protocol),
  mRegisteredMessageHandlers(NULL),
  mRegisteredMessageHandlersCount(0),
  mMaxHandlersCount(maxHandlersCount)
{
    USER_GAMETALK_ASSERT(protocol != NULL, "Protocol is invalid.");
    mGameTalkProtocol->RegisterReceiverCallback(ReceiverCallback);

    mRegisteredMessageHandlers = (GameTalkHandler **)Alloc(sizeof(GameTalkHandler *) * maxHandlersCount, "GameTalkManager");
    for (int i = 0; i < mMaxHandlersCount; i++)
        mRegisteredMessageHandlers[i] = NULL;

    // Already connected: introduce this client to the server now.
    if (mGameTalkProtocol->IsConnected())
        SendInitializePacket();
}

/**
  \brief Destructor: frees the handler slots (the handlers must be unregistered already).
*/
// 0x830F5820
EA::GameTalk::GameTalkManager::~GameTalkManager()
{
    Free(mRegisteredMessageHandlers);
    mRegisteredMessageHandlers = NULL;
}

/**
  \brief Creates the GameTalkManager singleton.
  \param protocol          The connection to the GameTalk server.
  \param maxHandlersCount  How many message handlers can be registered at once.
*/
// 0x830F6AD8
void EA::GameTalk::GameTalkManager::CreateInstance(IGameTalkProtocol *protocol, int maxHandlersCount)
{
    USER_GAMETALK_ASSERT(sInstance == NULL, "Instance has already been created.");
    sInstance = new GameTalkManager(protocol, maxHandlersCount);
}

/**
  \brief Returns the GameTalkManager singleton.
  \return The manager (asserts it was created).
*/
// 0x830F5280
EA::GameTalk::GameTalkManager *EA::GameTalk::GameTalkManager::GetInstance()
{
    USER_GAMETALK_ASSERT(sInstance != NULL, "Instance has not yet been created.");
    return sInstance;
}

/**
  \brief Destroys the GameTalkManager singleton; every message handler must be unregistered
         first.
*/
// 0x830F52E0
void EA::GameTalk::GameTalkManager::ReleaseInstance()
{
    USER_GAMETALK_ASSERT(sInstance != NULL, "Instance has not yet been created.");
    USER_GAMETALK_ASSERT(sInstance->mRegisteredMessageHandlersCount == 0, "Message handlers should be unregistered before releasing the Message Manager!");
    // sInstance is left pointing at the deleted manager (as in the binary).
    delete sInstance;
}


/**
  \brief Returns true while the connection to the GameTalk server is up.
*/
// 0x830F5378
bool EA::GameTalk::GameTalkManager::IsConnected() const
{
    return mGameTalkProtocol->IsConnected();
}


/**
  \brief Serializes a message for a target and sends it (nothing without a manager).
  \param target   Name of the receiving tool.
  \param message  The message to send.
*/
// 0x830F6488
void EA::GameTalk::GameTalkManager::SendMessage(const char *target, GameTalkMessage *message)
{
    if (sInstance)
    {
        char *buffer;
        int bufferSize = message->CreateBuffer(target, buffer);
        sInstance->mGameTalkProtocol->Send(buffer, bufferSize);
        delete[] buffer;
    }
}


/**
  \brief Passes a received message to every registered handler whose filter matches its channel.
  \param message  The received message.
*/
// 0x830F5880
void EA::GameTalk::GameTalkManager::ReceiveMessage(GameTalkMessage *message)
{
    if (sInstance)
    {
        for (int i = 0; i < sInstance->mMaxHandlersCount; i++)
        {
            GameTalkHandler *handler = sInstance->mRegisteredMessageHandlers[i];
            if (handler && sInstance->IsMessageMatching(message->GetChannelId(), handler->GetChannelId()))
                handler->Invoke(message);
        }
    }
}


/**
  \brief Polls the connection: received messages reach the handlers through ReceiverCallback.
*/
// 0x830F5390
void EA::GameTalk::GameTalkManager::Poll()
{
    if (sInstance)
        sInstance->mGameTalkProtocol->Poll();
}


/**
  \brief Registers a message handler for a channel filter in the first free slot.
  \param handlerFunc  The function the matching messages are passed to.
  \param filter       Channel id filter (see IsMessageMatching).
  \return             False (after an assert) when every slot is in use.
*/
// 0x830F5918
bool EA::GameTalk::GameTalkManager::RegisterMessageHandler(GameTalkHandlerFnc *handlerFunc, const char *filter)
{
    if (mRegisteredMessageHandlersCount < mMaxHandlersCount)
    {
        for (int handlerIndex = 0; handlerIndex < mMaxHandlersCount; handlerIndex++)
        {
            if (mRegisteredMessageHandlers[handlerIndex] == NULL)
            {
                mRegisteredMessageHandlers[handlerIndex] = new GameTalkHandler(filter, handlerFunc);
                mRegisteredMessageHandlersCount++;
                break;
            }
        }
        return true;
    }

    USER_GAMETALK_ASSERT(false, "All available handlers in use. Increase default max handlers.");
    return false;
}









/**
  \brief Unregisters the first handler registered with a function.
  \param handlerFunc  The function the handler was registered with.
*/
// 0x830F6500
void EA::GameTalk::GameTalkManager::UnregisterMessageHandler(GameTalkHandlerFnc *handlerFunc)
{
    for (int handlerIndex = 0; handlerIndex < mMaxHandlersCount; handlerIndex++)
    {
        GameTalkHandler *handler = mRegisteredMessageHandlers[handlerIndex];
        if (handler && handler->GetHandlerFnc() == handlerFunc)
        {
            delete handler;
            mRegisteredMessageHandlers[handlerIndex] = NULL;
            mRegisteredMessageHandlersCount--;
            break;
        }
    }
}








/**
  \brief Sends the server the initialize packet that names this client "Game.Xenon": the packet
         size, then the two strings, each after its length (little-endian words).
*/
// 0x830F5A40
void EA::GameTalk::GameTalkManager::SendInitializePacket()
{
    static char buffer[20480];

    const char *command = "initialize";
    const char *clientName = "Game.Xenon";
    unsigned int commandSize = strlen(command);
    unsigned int clientNameSize = strlen(clientName);
    unsigned int packetSize = commandSize + clientNameSize + 12;

    char *outBuffer = buffer;
    EndianSwap::WriteLE32(outBuffer, packetSize);
    EndianSwap::WriteLE32(outBuffer, commandSize);
    strncpy(outBuffer, command, commandSize);
    outBuffer += commandSize;
    EndianSwap::WriteLE32(outBuffer, clientNameSize);
    strncpy(outBuffer, clientName, clientNameSize);

    mGameTalkProtocol->Send(buffer, packetSize);
}








/**
  \brief The connection's receiver callback: splits the received data into messages (each starts
         with its size, not counting the size word), parses each one, passes it to the handlers
         and deletes it.
  \param buffer       The received data.
  \param sizeInBytes  Its size.
*/
// 0x830F6930
void EA::GameTalk::GameTalkManager::ReceiverCallback(void *buffer, int sizeInBytes)
{
    unsigned int messageSize = 0;
    int bytesRead = 0;
    while (bytesRead < sizeInBytes)
    {
        char *messageBuffer = (char *)buffer + bytesRead;
        USER_GAMETALK_MEMCPY(&messageSize, messageBuffer, 4);
        messageSize = EndianSwap::SwapLE32(messageSize) + 4;

        GameTalkMessage *message = GameTalkMessage::Create(messageBuffer);
        ReceiveMessage(message);
        delete message;

        bytesRead += messageSize;
    }
}








/**
  \brief Tests a message's channel id against a handler's filter. An empty (or NULL) filter
         matches every channel; otherwise the filter must be the whole channel id or a prefix of
         it that ends at a '.' (filter "Attrib" matches "Attrib" and "Attrib.Update").
  \param messageId      Channel id of the message.
  \param messageFilter  The handler's filter.
  \return               True when the message goes to the handler.
*/
// 0x830F53B8
bool EA::GameTalk::GameTalkManager::IsMessageMatching(const char *messageId, const char *messageFilter) const
{
    if (messageFilter == NULL)
        messageFilter = "";

    if (StrIEqual(messageFilter, ""))
        return true;

    int filterSize = strlen(messageFilter);
    for (int i = 0; i < filterSize; i++)
    {
        if (messageId[i] != messageFilter[i])
            return false;
    }

    if (filterSize == strlen(messageId) || messageId[filterSize] == '.')
        return true;
    return false;
}

int EA::GameTalk::GameTalkMessage::mMaxDataLength = 25;








/**
  \brief Constructor: an outgoing message on a channel, with no keys yet.
  \param channelId  The channel id (not copied: it must outlive the message).
*/
// 0x830F6598
EA::GameTalk::GameTalkMessage::GameTalkMessage(const char *channelId)
: mIncomingMessage(false),
  mData(NULL),
  mDataCount(0),
  mChannelId((char *)channelId)
{
    mData = AllocateDataBuffer();
}








/**
  \brief Destructor: deletes the key contents; a received message also owns (and deletes) its
         channel id, keys and contents, which Create allocated.
*/
// 0x830F5B88
EA::GameTalk::GameTalkMessage::~GameTalkMessage()
{
    if (mIncomingMessage)
    {
        delete[] mChannelId;
        for (int i = 0; i < mDataCount; i++)
        {
            delete[] mData[i]->mKey;
            delete[] (char *)mData[i]->mContent;
            delete mData[i];
            mData[i] = NULL;
        }
    }
    else
    {
        for (int i = 0; i < mDataCount; i++)
        {
            delete mData[i];
            mData[i] = NULL;
        }
    }

    Free(mData);
    mData = NULL;
}








/**
  \brief Parses a received message: its size, channel id and key count, then each key with its
         format and content (strings and binary content are copied).
  \param buffer  The message data (starting at its size word).
  \return        The new message (the caller deletes it), or NULL for an empty message.
*/
// 0x830F6728
EA::GameTalk::GameTalkMessage *EA::GameTalk::GameTalkMessage::Create(char *buffer)
{
    int messageSize = EndianSwap::ReadLE32(buffer);
    if (messageSize <= 0)
        return NULL;

    GameTalkMessage *message = new GameTalkMessage(ReadString(buffer));
    message->mIncomingMessage = true;

    int numKeys = EndianSwap::ReadLE32(buffer);
    for (int currentKey = 0; currentKey < numKeys; currentKey++)
    {
        char *key = ReadString(buffer);
        FormatTypes format = (FormatTypes)EndianSwap::ReadLE32(buffer);
        void *content = NULL;
        int size = 0;
        if (format == StringFormat)
        {
            char *value = ReadString(buffer);
            content = value;
            size = strlen(value);
        }
        else if (format == BinaryFormat)
        {
            char *value = ReadBinary(buffer, size);
            content = value;
        }
        message->AddKeyContent(key, format, content, size);
    }
    return message;
}








/**
  \brief Serializes the message for sending: the buffer size, the target name, then the message
         (its size, channel id, key count and each key with its format and content); every size
         and count is a little-endian word.
  \param target  Name of the receiving tool.
  \param buffer  Receives the new buffer (the caller deletes it with delete[]).
  \return        The buffer size in bytes.
*/
// 0x830F5C98
int EA::GameTalk::GameTalkMessage::CreateBuffer(const char *target, char *&buffer)
{
    int targetSize = strlen(target);

    // Message size: channel id size word, channel id, key count word, then per key: key size word,
    // key, format word, content size word, content.
    int channelIdSize = strlen(mChannelId);
    int messageSize = channelIdSize + 8;
    for (int keyIndex = 0; keyIndex < mDataCount; keyIndex++)
    {
        // Key
        messageSize += sizeof(int);
        messageSize += strlen(GetKey(keyIndex));

        // Format
        messageSize += sizeof(int);

        // Value
        messageSize += sizeof(int);
        messageSize += GetSize(keyIndex);
    }

    // Buffer size word, target size word, target, message size word, message.
    int bufferSize = messageSize + targetSize + 12;
    buffer = new char[bufferSize];
    char *outBuffer = buffer;

    EndianSwap::WriteLE32(outBuffer, bufferSize);
    EndianSwap::WriteLE32(outBuffer, targetSize);
    WriteBuffer(outBuffer, target, targetSize);
    EndianSwap::WriteLE32(outBuffer, messageSize);

    int messageIdSize = strlen(mChannelId);
    EndianSwap::WriteLE32(outBuffer, messageIdSize);
    WriteBuffer(outBuffer, mChannelId, messageIdSize);

    int keyCount = mDataCount;
    EndianSwap::WriteLE32(outBuffer, keyCount);
    int format = 0;
    int valueSize = 0;
    for (int keyIndex = 0; keyIndex < keyCount; keyIndex++)
    {
        int keySize = strlen(GetKey(keyIndex));
        EndianSwap::WriteLE32(outBuffer, keySize);
        WriteBuffer(outBuffer, GetKey(keyIndex), keySize);
        format = GetFormat(keyIndex);
        EndianSwap::WriteLE32(outBuffer, format);
        valueSize = GetSize(keyIndex);
        EndianSwap::WriteLE32(outBuffer, valueSize);
        WriteBuffer(outBuffer, (const char *)GetContent(keyIndex), valueSize);
    }
    return bufferSize;
}








/**
  \brief Returns the number of keys in the message.
*/
// 0x830F54B8
int EA::GameTalk::GameTalkMessage::GetNumberOfKeys() const
{
    return mDataCount;
}








/**
  \brief Compares the key at an index with a string, ignoring case.
  \param index      Key index.
  \param compareTo  The string to compare with.
  \return           True when they are equal.
*/
// 0x830F6140
bool EA::GameTalk::GameTalkMessage::CompareKey(int index, const char *compareTo) const
{
    return StrIEqual(GetKey(index), compareTo);
}

/// \brief Returns the key at an index.
/// \param index  Key index.
// 0x830F54C0
const char *EA::GameTalk::GameTalkMessage::GetKey(int index) const
{
    KeyContent *keyContent = mData[index];
    USER_GAMETALK_ASSERT(keyContent != NULL, "Key Content is Null.");
    return keyContent->mKey;
}

/// \brief Returns the content format (FormatTypes) of the key at an index.
/// \param index  Key index.
// 0x830F5528
const int EA::GameTalk::GameTalkMessage::GetFormat(int index) const
{
    KeyContent *keyContent = mData[index];
    USER_GAMETALK_ASSERT(keyContent != NULL, "Key Content is Null.");
    return keyContent->mFormat;
}

/// \brief Returns the content of the key at an index.
/// \param index  Key index.
// 0x830F5590
const void *EA::GameTalk::GameTalkMessage::GetContent(int index) const
{
    KeyContent *keyContent = mData[index];
    USER_GAMETALK_ASSERT(keyContent != NULL, "Key content is Null.");
    return keyContent->mContent;
}

/**
  \brief Returns the content of a key, found ignoring case.
  \param key  The key.
  \return     Its content, or NULL (after an assert) when the message has no such key.
*/
// 0x830F6198
const void *EA::GameTalk::GameTalkMessage::GetContent(const char *key) const
{
    for (int i = 0; i < mDataCount; i++)
    {
        if (CompareKey(i, key))
            return GetContent(i);
    }
    USER_GAMETALK_ASSERT(false, "Key content is Null.");
    return NULL;
}

/// \brief Returns the content size in bytes of the key at an index.
/// \param index  Key index.
// 0x830F55F8
const int EA::GameTalk::GameTalkMessage::GetSize(int index) const
{
    KeyContent *keyContent = mData[index];
    USER_GAMETALK_ASSERT(keyContent != NULL, "Key content is Null.");
    return keyContent->mSize;
}

/**
  \brief Adds a key with its content (not copied), doubling the key array when it is full.
  \param key      The key.
  \param format   Format of the content.
  \param content  The content.
  \param size     Its size in bytes.
*/
// 0x830F6648
void EA::GameTalk::GameTalkMessage::AddKeyContent(const char *key, const FormatTypes format, const void *content, const int size)
{
    if (mDataCount >= mMaxDataLength)
    {
        // mMaxDataLength is shared by every message: later messages start with the larger array.
        int oldMaxDataLength = mMaxDataLength;
        mMaxDataLength *= 2;
        KeyContent **newData = AllocateDataBuffer();
        for (int i = 0; i < oldMaxDataLength; i++)
            newData[i] = mData[i];
        Free(mData);
        mData = newData;
    }
    mData[mDataCount++] = new KeyContent(key, format, content, size);
}

/**
  \brief Allocates a key array of mMaxDataLength empty slots.
*/
// 0x830F6288
EA::GameTalk::KeyContent **EA::GameTalk::GameTalkMessage::AllocateDataBuffer()
{
    KeyContent **data = (KeyContent **)Alloc(sizeof(KeyContent *) * mMaxDataLength, "GameTalkMessage");
    for (int i = 0; i < mMaxDataLength; i++)
        data[i] = NULL;
    return data;
}

/**
  \brief Reads a string (its size word, then its characters) into a new NUL-terminated copy.
  \param nextString  Read position; moved past the string.
  \return            The copy (new[]).
*/
// 0x830F6310
char *EA::GameTalk::GameTalkMessage::ReadString(char *&nextString)
{
    unsigned int size = EndianSwap::ReadLE32(nextString);
    char *result = new char[size + 1];
    strncpy(result, nextString, size);
    result[size] = '\0';
    nextString += size;
    return result;
}

/**
  \brief Reads binary content (its size word, then its bytes) into a new copy.
  \param nextBuffer  Read position; moved past the content.
  \param size        Receives the content size.
  \return            The copy (new[]).
*/
// 0x830F6390
char *EA::GameTalk::GameTalkMessage::ReadBinary(char *&nextBuffer, int &size)
{
    size = EndianSwap::ReadLE32(nextBuffer);
    char *result = new char[size];
    USER_GAMETALK_MEMCPY(result, nextBuffer, size);
    nextBuffer += size;
    return result;
}

/**
  \brief Copies bytes to the write position and moves it past them.
  \param outBuffer  Write position.
  \param inBuffer   The bytes.
  \param inSize     Their count.
*/
// 0x830F5660
void EA::GameTalk::GameTalkMessage::WriteBuffer(char *&outBuffer, const char *inBuffer, int inSize)
{
    USER_GAMETALK_MEMCPY(outBuffer, inBuffer, inSize);
    char *curBuffer = outBuffer;
    curBuffer += inSize;
    outBuffer = curBuffer;
}

/**
  \brief Converts a word between host order and little-endian (a byte swap on this big-endian host).
*/
// 0x830F56A8
unsigned int EA::GameTalk::EndianSwap::SwapLE32(unsigned int value)
{
    return __loadwordbytereverse(0, &value);
}

/**
  \brief Reads a little-endian word and moves the read position past it.
*/
// 0x830F56B8
unsigned int EA::GameTalk::EndianSwap::ReadLE32(char *&inBuffer)
{
    unsigned int v = 0;
    USER_GAMETALK_MEMCPY(&v, inBuffer, 4);
    inBuffer += 4;
    v = SwapLE32(v);
    return v;
}

/**
  \brief Writes a little-endian word and moves the write position past it.
*/
// 0x830F5718
void EA::GameTalk::EndianSwap::WriteLE32(char *&outBuffer, unsigned int outValue)
{
    unsigned int v = SwapLE32(outValue);
    USER_GAMETALK_MEMCPY(outBuffer, &v, 4);
    outBuffer += 4;
}

/**
  \brief Allocates GameTalk memory (NULL for zero bytes).
  \param bytes  Size in bytes.
  \param name   Debug name of the allocation.
*/
// 0x830F5778
void *EA::GameTalk::Alloc(size_t bytes, const char *name)
{
    if (bytes > 0)
        return USER_GAMETALK_ALLOC(bytes, name);
    else
        return NULL;
}

/**
  \brief Frees memory from Alloc (NULL is ignored).
*/
// 0x830F5790
void EA::GameTalk::Free(void *ptr)
{
    if (ptr != NULL)
        USER_GAMETALK_FREE(ptr);
}
