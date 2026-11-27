// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameTalk 1.8.0: messages between the game and PC tools. GameTalkManager sends GameTalkMessages
/// (a channel id and key/content pairs) through an IGameTalkProtocol connection and passes the
/// messages it receives to the handlers registered for their channel.

#ifndef GAMETALK_GAMETALK_H
#define GAMETALK_GAMETALK_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdlib.h>
#include "user/gametalkuserinclude.h"

// All GameTalk objects use this macro to redirect their memory allocation policy (to Alloc and
// Free; the placement forms do nothing). As in the GameTalk 1.8.0 header.
#define USE_GAMETALK_ALLOC(name)                                                            \
    void *operator new(size_t bytes) { return EA::GameTalk::Alloc(bytes, name); }          \
    void operator delete(void *ptr) { EA::GameTalk::Free(ptr); }                           \
    void *operator new[](size_t bytes) { return EA::GameTalk::Alloc(bytes, name); }        \
    void operator delete[](void *ptr) { EA::GameTalk::Free(ptr); }                         \
    void *operator new(size_t, void *ptr) { return ptr; }                                  \
    void operator delete(void *, void *) {}

namespace EA {
namespace GameTalk {

/// Format of the content stored under a message key.
enum FormatTypes
{
    StringFormat = 0,
    BinaryFormat = 1,
};

// GameTalk's memory (passed on to the game's Sk8::UserGameTalkAlloc and UserGameTalkFree).
void *Alloc(size_t bytes, const char *name);
void Free(void *ptr);

class GameTalkHandler;
class GameTalkMessage;
class IGameTalkProtocol;
class KeyContent;

/// Message handler: called with each received message whose channel id matches its filter.
typedef void GameTalkHandlerFnc(GameTalkMessage *message);

/// The GameTalk singleton: owns the connection (an IGameTalkProtocol), sends messages to a target
/// and, when polled, passes received messages to the handlers registered for their channel.
class GameTalkManager
{
    IGameTalkProtocol *mGameTalkProtocol;
    GameTalkHandler **mRegisteredMessageHandlers;
    int mRegisteredMessageHandlersCount;
    const int mMaxHandlersCount;
    static GameTalkManager *sInstance;

public:
    static void CreateInstance(IGameTalkProtocol *protocol, int maxHandlersCount = 10);

    static GameTalkManager *GetInstance();

    static void ReleaseInstance();

    bool IsConnected() const;

    static void SendMessage(const char *target, GameTalkMessage *message);

    static void Poll();

    bool RegisterMessageHandler(GameTalkHandlerFnc *handlerFunc, const char *filter);

    void UnregisterMessageHandler(GameTalkHandlerFnc *handlerFunc);

    // 0x830F57A0: operator new(unsigned int); 0x830F5870: operator delete(void *)
    USE_GAMETALK_ALLOC("GameTalkManager")

protected:
    virtual ~GameTalkManager();

private:
    explicit GameTalkManager(IGameTalkProtocol *protocol, int maxHandlersCount);

    GameTalkManager();

    GameTalkManager(const GameTalkManager &manager);

    GameTalkManager &operator=(const GameTalkManager &manager);

    void SendInitializePacket();

    static void ReceiveMessage(GameTalkMessage *message);

    static void ReceiverCallback(void *buffer, int sizeInBytes);

    bool IsMessageMatching(const char *messageId, const char *messageFilter) const;
};

/// A GameTalk message: a channel id and a list of keys, each with string or binary content.
/// Create parses a received buffer, CreateBuffer serializes a message for sending.
class GameTalkMessage
{
    bool mIncomingMessage;
    KeyContent **mData;
    int mDataCount;
    char *mChannelId;
    static int mMaxDataLength;

    GameTalkMessage();

    GameTalkMessage(const GameTalkMessage &message);

    GameTalkMessage &operator=(const GameTalkMessage &message);

public:
    GameTalkMessage(const char *channelId);

    virtual ~GameTalkMessage();

    static GameTalkMessage *Create(char *buffer);

    int CreateBuffer(const char *target, char *&buffer);

    // 0x828BBCE8
    const char *GetChannelId() const
    {
        return mChannelId;
    }

    int GetNumberOfKeys() const;

    bool CompareKey(int index, const char *compareTo) const;

    const char *GetKey(int index) const;

    const int GetFormat(int index) const;

    const void *GetContent(const char *key) const;

    const void *GetContent(int index) const;

    const int GetSize(int index) const;

    void AddKeyContent(const char *key, const FormatTypes format, const void *content, const int size);

    // 0x828BBCD8: operator new(unsigned int); 0x830F5C88: operator delete(void *)
    USE_GAMETALK_ALLOC("GameTalkMessage")

private:
    KeyContent **AllocateDataBuffer();

    static char *ReadString(char *&nextString, int &size);

    static char *ReadString(char *&nextString);

    static char *ReadBinary(char *&nextBuffer, int &size);

    static void WriteBuffer(char *&outBuffer, const char *inBuffer, int inSize);
};

/// GameTalk's little-endian 32-bit word reader and writer: GameTalk's stream words are
/// little-endian whatever the host's byte order (here big-endian, so each one is byte-swapped;
/// GameTalkProtocol's DigestReceivedData and GetMessageSize swap the received message sizes).
/// Defined in GameTalk.cpp (SwapLE32 0x830F56A8, ReadLE32 0x830F56B8, WriteLE32 0x830F5718).
class EndianSwap
{
public:
    EndianSwap();

    ~EndianSwap();

    static unsigned int SwapLE32(unsigned int value);

    static unsigned int ReadLE32(char *&inBuffer);

    static void WriteLE32(char *&outBuffer, unsigned int outValue);
};

} // namespace GameTalk
} // namespace EA

#endif // GAMETALK_GAMETALK_H
