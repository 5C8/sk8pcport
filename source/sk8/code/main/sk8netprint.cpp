// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::NetPrintChannelMan: a print manager that sends the console output to network clients
/// (TCP port kNetPrintfPort, each string as a 32-bit length followed by its characters).

#include "sk8netprint.h"

#include "dirtydefs.h"
#include "dirtynet.h"
#include "main/sk8printchannelman.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"

#include <string.h>
#include <winsockx.h>

namespace Sk8 {

/// TCP port the print listener accepts connections on.
int kNetPrintfPort = 19000;

typedef SingletonHolder<PrintChannelMan, DynamicMemorySingletonTypeTraits<PrintChannelMan> > PrintChannelManHolder;

/// \brief Destroys a print request (the reference count must be 0).
// 0x82BF48E8
#line 31
PrintRequest::~PrintRequest()
{
}

/**
  \brief Allocates a print request for a channel.
  \param channel  The channel name (not copied).
  \return         The request, or a null pointer when the allocation failed.
*/
// 0x82BFA4F0
#line 38
Net::Ptr<PrintRequest> NewRequest(const char *channel)
{
    Net::Ptr<PrintRequest> request = new (kMemCategory_System, "PrintRequest", xcore::kMB_ALLOW_FAIL) PrintRequest();
    if (request)
    {
        // The data is formatted by the caller.

        request.get()->channel = channel;
    }
    return request;
}

/**
  \brief Opens a connection on an accepted socket and starts its send thread.
  \param socket  The connected socket.
*/
// 0x82C0BB60
#line 55
NetPrintChannelMan::Connection::Connection(SocketT *socket) : mSocket(socket), mSemaphore(NULL, true)
{
    mRunning = true;
    EA::Thread::ThreadParameters threadParams;
    threadParams.mnProcessor = 4; threadParams.mpName = "NetPrintConn";
    mThread.Begin(ConnectionThreadProc, this, &threadParams);
}

/**
  \brief Queues a request for sending (dropped when MAX_REQUESTS are waiting) and wakes the send
         thread.
  \param request  The request.
  \return         Whether the connection is still running; a stopped one should be removed.
*/
// 0x82C10938
#line 73
bool NetPrintChannelMan::Connection::Queue(const Net::Ptr<PrintRequest> &request)
{
    mLock.Lock();
    if (mRequests.size() < MAX_REQUESTS)
    {
        mRequests.push_back(request);
    }

    mSemaphore.Post(1);
    const bool running = mRunning; mLock.Unlock();
    return running;
}

/// \brief Entry point of a connection's send thread (its context is the connection).
// 0x82C093C0
#line 85
int NetPrintChannelMan::Connection::ConnectionThreadProc(void *context)
{
    static_cast<Connection *>(context)->ConnectionThread();
    return 0;
}

/**
  \brief Takes the oldest queued request.
  \param request  Receives the request.
  \return         Whether there was one.
*/
// 0x82C03D98
#line 91
bool NetPrintChannelMan::Connection::Enqueue(Net::Ptr<PrintRequest> &request)
{
    mLock.Lock();
    if (!mRequests.empty())
    {
        request = mRequests.front();
        mRequests.pop_front();
        mLock.Unlock(); return true;
    }

    mLock.Unlock(); return false;
}

/**
  \brief Sends a string: its length (32 bits, network order), then its characters.
  \param str  The string.
  \return     Whether everything was sent.
*/
// 0x82BED6A0
#line 103
bool NetPrintChannelMan::Connection::SendString(const char *str)
{
    int len = SocketNtohl(strlen(str));
    if (SocketSendto(mSocket, reinterpret_cast<const char *>(&len), sizeof(len), 0, NULL, 0) != sizeof(len))
    {
        return false;
    }

    if (len != 0)
    {
        if (SocketSendto(mSocket, str, len, 0, NULL, 0) != len)
        {
            return false;
        }
    }

    return true;
}

/**
  \brief Body of a connection's send thread: sends the queued requests (channel, then text) until a
         send fails, which stops the connection.
*/
// 0x82C03E30
#line 121
void NetPrintChannelMan::Connection::ConnectionThread()
{
    while (mRunning)
    {
        mSemaphore.Wait();

        // Send everything queued so far.
        Net::Ptr<PrintRequest> ptr;
        while (mRunning && Enqueue(ptr))
        {
            // The binary checks the pointer once (operator->), then reads the text through get().
            if (!SendString(ptr->channel) || !SendString(ptr.get()->data))
            {
                xcore::ConsolePrintFunction("Connection: Send Failed!\n");
                mRunning = false;
                break;
            }

            ptr.reset(NULL);
        }
    }
}

/**
  \brief Constructs the print manager and starts its listen thread.
*/
// 0x82C17CE8
#line 165
NetPrintChannelMan::NetPrintChannelMan() : mMutex(NULL, true)
{
    EA::Thread::ThreadParameters threadParams;

    threadParams.mnProcessor = 4; threadParams.mpName = "NetPrint";
    mListenThread.Begin(NetPrintListenThreadProc, this, &threadParams);
}

/// \brief Destroys the print manager. The connections are not deleted (as in the binary).
// 0x82C012E0
#line 175
NetPrintChannelMan::~NetPrintChannelMan()
{
}

/**
  \brief Prints to a channel: the text goes to every connection with the channel name, and to the
         console when the channel is enabled in the print channel manager.
  \param channelName  The channel.
  \param file         Source file of the print (unused).
  \param line         Source line of the print (unused).
  \param format       printf format.
  \param args         Format arguments.
*/
// 0x82C16EF0
#line 182
void NetPrintChannelMan::PrintChannel(const char *channelName, const char *file, unsigned int line, const char *format, char *args)
{
    Net::Ptr<PrintRequest> ptr = NewRequest(channelName);
    if (ptr)
    {
        rw::core::stdc::Vsnprintf(ptr.get()->data, sizeof(ptr.get()->data), format, args);

        // The formatted text is passed as the console's format string (as in the binary).
        if (PrintChannelManHolder::Instance().IsChannelEnabled(channelName))
        {
            xcore::ConsolePrintFunction(ptr->data);
        }

        // Queue the request on every connection; a connection whose thread stopped is removed
        // (the Connection object is not deleted, as in the binary).
        mMutex.Lock();

        Connections::iterator it = mConnections.begin();
        while (it != mConnections.end())
        {
            if ((*it)->Queue(ptr))
            {
                ++it;
            }
            else
            {
                it = mConnections.erase(it);
            }
        }

        mMutex.Unlock();
    }
}

/**
  \brief Prints to every connection (no channel) and to the console.
  \param file    Source file of the print (unused).
  \param line    Source line of the print (unused).
  \param format  printf format.
  \param args    Format arguments.
*/
// 0x82C109B0
#line 217
void NetPrintChannelMan::Print(const char *file, unsigned int line, const char *format, char *args)
{
    Net::Ptr<PrintRequest> ptr = NewRequest("");
    if (ptr)
    {
        rw::core::stdc::Vsnprintf(ptr.get()->data, sizeof(ptr.get()->data), format, args);

        // The formatted text is passed as the console's format string (as in the binary).
        xcore::ConsolePrintFunction(ptr.get()->data);

        // Queue the request on every connection; a connection whose thread stopped is removed
        // (the Connection object is not deleted, as in the binary).
        mMutex.Lock();

        Connections::iterator it = mConnections.begin();
        while (it != mConnections.end())
        {
            if ((*it)->Queue(ptr))
            {
                ++it;
            }
            else
            {
                it = mConnections.erase(it);
            }
        }

        mMutex.Unlock();
    }
}

/**
  \brief Prints a string to every connection (no channel) and to the console.
  \param buf  The text (cut at 1023 characters).
*/
// 0x82C10C40
#line 249
void NetPrintChannelMan::Print(const char *buf)
{
    Net::Ptr<PrintRequest> ptr = NewRequest("");
    if (ptr)
    {
        rw::core::stdc::StringnCopy(ptr.get()->data, buf, sizeof(ptr.get()->data));

        // The text is passed as the console's format string (as in the binary).
        xcore::ConsolePrintFunction(ptr.get()->data);

        // Queue the request on every connection; a connection whose thread stopped is removed
        // (the Connection object is not deleted, as in the binary).
        mMutex.Lock();

        Connections::iterator it = mConnections.begin();
        while (it != mConnections.end())
        {
            if ((*it)->Queue(ptr))
            {
                ++it;
            }
            else
            {
                it = mConnections.erase(it);
            }
        }

        mMutex.Unlock();
    }
}

/// \brief Entry point of the listen thread (its context is the print manager).
// 0x82C171B0
#line 281
int NetPrintChannelMan::NetPrintListenThreadProc(void *context)
{
    static_cast<NetPrintChannelMan *>(context)->NetPrintListenThread();
    return 0;
}

/**
  \brief Body of the listen thread: accepts connections on kNetPrintfPort and adds a Connection for
         each, until listening fails.
*/
// 0x82C10EC8
#line 289
void NetPrintChannelMan::NetPrintListenThread()
{
    SocketT *socket = SocketOpen(AF_INET, SOCK_STREAM, 0);
    XCORE_ASSERT(socket != NULL);

    // Any local address, port kNetPrintfPort.
    sockaddr bindaddr;




    SockaddrInit(&bindaddr, AF_INET);
    SockaddrInSetPort(&bindaddr, kNetPrintfPort);
    if (SocketBind(socket, &bindaddr, sizeof(bindaddr)) < 0)
    {
        XCORE_ASSERT_MSG(false, "Failed to bind socket!\n");
        return;
    }

    while (SocketListen(socket, 4) >= 0)
    {
        sockaddr acceptaddr;
        int len = sizeof(acceptaddr);
        SocketT *connSocket = SocketAccept(socket, &acceptaddr, &len);
        if (connSocket != NULL)
        {
            xcore::ConsolePrintFunction("NetPrintChannelMan: Accepting new connection on %s:%d\n",
                                        SocketInAddrGetText(SockaddrInGetAddr(&acceptaddr)), SockaddrInGetPort(&acceptaddr));
            Connection *connection = new (kMemCategory_System, "Connection", 1) Connection(connSocket);
            mMutex.Lock();
            mConnections.push_back(connection);
            mMutex.Unlock();
        }
        else
        {
            EA::Thread::ThreadSleep(30);
        }
    }
}

} // namespace Sk8
