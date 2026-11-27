// (c) Electronic Arts. All Rights Reserved.

/// \file
/// NetPrintChannelMan: console output sent over the network.

#ifndef MAIN_SK8NETPRINT_H
#define MAIN_SK8NETPRINT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_list.h"
#include "eathread/eathread_thread.h"
#include "eathread/eathread_mutex.h"
#include "eathread/eathread_semaphore.h"
#include "eathread/eathread_spinlock.h"
#include "EASTL/fixed_vector.h"
#include "NetPtr.h"
#include "xcore/impl/print.h"

struct SocketT;

namespace Sk8 {

class PrintRequest;

/// A print manager that sends the console output to network clients: a listen thread accepts up to MAX_CONNECTIONS
/// connections on kNetPrintfPort, each with its own thread that sends the queued print requests.
class NetPrintChannelMan : public xcore::IPrintManger
{
public:
    /// One client connection: a queue of print requests and the thread that sends them.
    class Connection
    {
    public:
        enum
        {
            MAX_REQUESTS = 2048,
        };

        typedef eastl::fixed_list<Net::Ptr<PrintRequest>,2048,1,eastl::allocator> Requests;
    private:
        SocketT *mSocket;
        EA::Thread::Semaphore mSemaphore;
        EA::Thread::SpinLock mLock;
        eastl::fixed_list<Net::Ptr<PrintRequest>,2048,1,eastl::allocator> mRequests;
        EA::Thread::Thread mThread;
        volatile bool mRunning;

    public:
        Connection(SocketT *socket);

        ~Connection();

        bool Queue(const Net::Ptr<PrintRequest> &request);

    private:
        static int ConnectionThreadProc(void *context);

        bool Enqueue(Net::Ptr<PrintRequest> &request);

        bool SendString(const char *str);

        void ConnectionThread();
    };

    enum
    {
        MAX_CONNECTIONS = 4,
    };

    typedef eastl::fixed_vector<NetPrintChannelMan::Connection *,4,1,eastl::allocator> Connections;
private:
    EA::Thread::Thread mListenThread;
    EA::Thread::Mutex mMutex;
    eastl::fixed_vector<NetPrintChannelMan::Connection *,4,1,eastl::allocator> mConnections;

public:
    NetPrintChannelMan();

    virtual ~NetPrintChannelMan();

    // 0x82C01368 to 0x82C01380: every channel is printed to the network
#line 28
    virtual void AddChannel(const char *channel_name, bool bEnable) {}
    virtual void EnableChannel(const char *channel_name) {}
    virtual void DisableChannel(const char *channel_name) {}
    virtual bool IsChannelEnabled(const char *channel_name) { return true; }

    virtual void PrintChannel(const char *channelName, const char *file, unsigned int line, const char *format, char *args);

    virtual void Print(const char *buf);

    virtual void Print(const char *file, unsigned int line, const char *format, char *args);

private:
    static int NetPrintListenThreadProc(void *context);

    void NetPrintListenThread();
};

/// One queued print: the channel and the text.
class PrintRequest : public Net::PtrBase
{
public:
    const char *channel;
    char data[1024];

    virtual ~PrintRequest();
};

Net::Ptr<PrintRequest> NewRequest(const char *result);

extern int kNetPrintfPort;

} // namespace Sk8

#endif // MAIN_SK8NETPRINT_H
