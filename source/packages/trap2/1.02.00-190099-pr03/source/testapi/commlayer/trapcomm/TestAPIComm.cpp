// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Trap::TestAPIComm: the TCP connection of the trap2 test API to the TRAP server.
///
/// The trap2 library shipped without debug info, so this file was rebuilt from the binary (names of locals
/// from the Skate 2 PDB; functions on Skate 2's lines, which put the assert on the binary's line 126).
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "testapi/testapi.h"
#include "../../common/testapicomm.h"
#include "../../common/testapitypes.h"
#include "rwsockets.h"

// The test API's assert: the message comes in parentheses (RenderWare style) and reaches the
// overrider stringized, parentheses included ("(\"Bind Failed\")"). The macro name is a reconstruction.
#define TESTAPICOMM_ASSERT(condition, message) Trap::TestAPI::GetTestAPIOverrider()->Assert((condition), #message)

namespace Trap {

/// The connection's sockets: mSocket talks to the server; mSocketListen is the listening socket
/// when the server connects to us. The sockets live in memory from the test API's allocator.
class TestAPIComm::PrivateClass
{
public:
    /**
      \brief Starts the socket library and connects to the server, or waits for it to connect.
      \param ipAddress  The server's address; "0.0.0.0" waits for the server instead.
      \param port       The server's port (or the port to listen on).
    */
    // 0x831BBF38
    PrivateClass(const char *ipAddress, const int port)
    : mSocket(NULL)
    , mSocketListen(NULL)
    {
        rw::Socket::StartupLib(NULL);

        // The address "0.0.0.0" means the server connects to us.
        if (strcmp(ipAddress, "0.0.0.0") == 0)
        {
            WaitForConnection(port);
        }
        else
        {
            ConnectTo(ipAddress, port);
        }
    }

    /**
      \brief Shuts the connection down, frees the sockets and stops the socket library.
    */
    // 0x831BB928
    ~PrivateClass()
    {
        if (mSocket != NULL)
        {
            mSocket->Shutdown(rw::SOCKETSHUTDOWN_BOTH);
            mSocket->Close();
            mSocket->Release();
            TestAPI::GetTestAPIOverrider()->Free(mSocketResource);
            if (mSocketListen != NULL)
            {
                mSocketListen->Close();
                mSocketListen->Release();
                TestAPI::GetTestAPIOverrider()->Free(mSocketListenResource);
            }
            mSocket = NULL;
            mSocketListen = NULL;
        }
        rw::Socket::ShutdownLib();
    }

    /**
      \brief Connects to the server, retrying (with hints printed on the way) until it answers.
      \param ipAddress  The server's address.
      \param port       The server's port.
    */
    // 0x831BB9D0
    void ConnectTo(const char *ipAddress, const int port)
    {
        bool connecting = true;
        rw::Socket::StartupLib(NULL);
        const unsigned int size = rw::Socket::GetSize();
        mSocketResource = TestAPI::GetTestAPIOverrider()->Alloc(size, "rwSocket");

        // Retry until the server answers; the countdown prints hints on the way and gives up at 0.
        int retry = 100000;
        while (connecting)
        {
            mSocket = rw::Socket::Initialize(mSocketResource, RwSOCK_STREAM);

            rw::SocketAddress addr;
            addr.address[0] = '\0';
            addr.port = kClientPort;
            const int bindResult = mSocket->Bind(&addr);
            TESTAPICOMM_ASSERT(bindResult != -1, ("Bind Failed"));

            addr.port = (short)port;
            strcpy(addr.address, ipAddress);

            if (mSocket->Connect(&addr) == 0)
            {
                connecting = false;
                continue;
            }

            mSocket->Release();
            switch (retry)
            {
            case 80000:
                TestAPI::GetTestAPIOverrider()->Print("\n***Please Start the TRAP2***\n");
                break;
            case 50000:
                TestAPI::GetTestAPIOverrider()->Print("***Is the network connected properly?***\n");
                break;
            case 20000:
                TestAPI::GetTestAPIOverrider()->Print("***Maybe the IP is wrong?***\n");
                break;
            case 0:
                connecting = false;  // out of retries: give up
                TestAPI::GetTestAPIOverrider()->Free(mSocketResource);
                mSocket = NULL;
                TestAPI::GetTestAPIOverrider()->Print(
                    "\n***Socket Failed to connect, please Check connection or ip***\n\n");
                assert(0);
                break;
            }

            --retry;
        }
    }

    /**
      \brief Listens on a port and waits for the server to connect.
      \param port  The port to listen on.
    */
    // 0x831BBBD0
    void WaitForConnection(const int port)
    {
        const unsigned int size = rw::Socket::GetSize();

        mSocketListenResource = TestAPI::GetTestAPIOverrider()->Alloc(size, "rwSocketListen");

        mSocketListen = rw::Socket::Initialize(mSocketListenResource, RwSOCK_STREAM);

        rw::SocketAddress addr;
        addr.port = (short)port;
        addr.address[0] = '\0';
        const int bindResult = mSocketListen->Bind(&addr);
        TESTAPICOMM_ASSERT(bindResult != -1, ("Bind Failed"));

        rw::Socket::GetLocalAddress(addr);
        printf("Network address is %s\n", addr.address);

        const int listenResult = mSocketListen->Listen(1);
        TESTAPICOMM_ASSERT(listenResult != -1, ("Listen Failed"));

        // Blocks until the server connects.
        mSocketResource = TestAPI::GetTestAPIOverrider()->Alloc(size, "rwSocket");

        mSocket = mSocketListen->Accept(mSocketResource, size, &addr);
    }

    /**
      \brief Allocates the object from the test API's allocator.
      \param size  The object size.
      
eturn      The memory.
    */
    // 0x831BBCF8
    static void *operator new(unsigned int size)
    {
        return TestAPI::GetTestAPIOverrider()->Alloc(size, "TestAPIComm");
    }

    /**
      \brief Frees an object allocated by operator new.
      \param ptr  The memory.
    */
    // 0x831BBD40
    static void operator delete(void *ptr)
    {
        TestAPI::GetTestAPIOverrider()->Free(ptr);
    }

    rw::Socket *mSocket;
    rw::Socket *mSocketListen;
    void *mSocketResource;
    void *mSocketListenResource;

private:
    // The local port the client socket binds before connecting.
    enum { kClientPort = 1002 };
};

/**
  \brief Opens the connection to the TRAP server.
  \param ip    The server's address ("0.0.0.0": wait for the server to connect).
  \param port  The server's port.
*/
// 0x831BBFD0
TestAPIComm::TestAPIComm(const char *ip, const int port)
: mPrivate(NULL)
{
    mPrivate = new PrivateClass(ip, port);
}

/**
  \brief Closes the connection.
*/
// 0x831BC050
TestAPIComm::~TestAPIComm()
{
    delete mPrivate;
}

// The constant words of a message frame's header.
enum
{
    kFrameMagic = 0x540BDF60,
    kFrameVersion = 4,
    kFrameTag = 0x54524150  // 'TRAP'
};

/**
  \brief Sends one framed message to the server.
  \param buffer  The encoded message.
  \param size    Its size in bytes.
*/
// 0x831BBDE0
void TestAPIComm::SendMsg(void *buffer, const unsigned int size)
{
    if (mPrivate->mSocket != NULL)
    {
        // Frame: total length, two protocol words, the 'TRAP' tag and the payload length, all
        // big-endian; then the payload, then the length word again as the trailer.
        int header[5];
        header[0] = Endian(size + sizeof(header));
        header[1] = Endian(kFrameMagic);
        header[2] = Endian(kFrameVersion);
        header[3] = Endian(kFrameTag);
        header[4] = Endian(size);

        mPrivate->mSocket->Send((const unsigned char *)header, sizeof(header), 0, false);
        mPrivate->mSocket->Send((const unsigned char *)buffer, size, 0, false);
        mPrivate->mSocket->Send((const unsigned char *)header, sizeof(header[0]), 0, false);
    }
}

/**
  \brief Receiving messages from the server (not implemented).
  
eturn  NULL.
*/
// 0x831BBEA8
// Meant as TestAPIComm::GetMessage (declared so); the class qualifier is missing, so the binary
// has this free function. Receiving is not implemented.
void *GetMessage()
{
    return NULL;
}

/**
  \brief Allocates the object from the test API's allocator.
  \param size  The object size.
  
eturn      The memory.
*/
// 0x831BBEB0
void *TestAPIComm::operator new(unsigned int size)
{
    return TestAPI::GetTestAPIOverrider()->Alloc(size, "TestAPIComm");
}

/**
  \brief Frees an object allocated by operator new.
  \param ptr  The memory.
*/
// 0x831BBEF8
void TestAPIComm::operator delete(void *ptr)
{
    TestAPI::GetTestAPIOverrider()->Free(ptr);
}

} // namespace Trap
