// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock CommAll: the common interface of the CommXXXX transports (CommUDP): one reference type whose
/// first part is a table of entry points, plus the status, error and send flag values they share.

#ifndef COMMALL_H
#define COMMALL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "dirtydefs.h"

/*** Defines **********************************************************************************/

#define COMM_OFFLINE        1       //!< status - offline
#define COMM_CONNECTING     2       //!< status - connecting
#define COMM_ONLINE         3       //!< status - online
#define COMM_FAILURE        4       //!< status - failure

#define COMM_PENDING        1       //!< pending
#define COMM_NOERROR        0       //!< no error
#define COMM_BADPARM        -1      //!< invalid parameter
#define COMM_BADSTATE       -2      //!< invalid state
#define COMM_BADADDRESS     -3      //!< invalid address
#define COMM_NORESOURCE     -4      //!< no resources available
#define COMM_UNEXPECTED     -5      //!< unexpected
#define COMM_MINBUFFER      -6      //!< minbuffer
#define COMM_NODATA         -7      //!< no data available
#define COMM_INPROGRESS     -8      //!< operation in progress
#define COMM_PORTBOUND      -9      //!< requested local port is already bound

#define COMM_PROTO_TCP      (1)     //!< TCP protocol
#define COMM_PROTO_UDP      (2)     //!< UDP protocol
#define COMM_PROTO_SRP      (3)     //!< SRP protocol

#define COMM_FLAGS_RELIABLE     0   //!< CommRef->Send() flag - use reliable transmission
#define COMM_FLAGS_UNRELIABLE   1   //!< CommRef->Send() flag - use unreliable transmission
#define COMM_FLAGS_BROADCAST    2   //!< CommRef->Send() flag - use unreliable broadcast transmission

/*** Type Definitions *************************************************************************/

typedef struct CommRef CommRef;

/// Common transport reference (124 bytes): the entry points of the transport (filled in by its Construct
/// function, e.g. CommUDPConstruct), the optional send/receive data hooks, user storage, the socket and
/// the packet sizes, transfer statistics and the host/peer addresses. Every CommXXXX state starts with it.
struct CommRef
{
    CommRef *(*Construct)(int, int, int);
    void (*Destroy)(CommRef *);
    int (*Resolve)(CommRef *, const char *, char *, int, char);
    void (*Unresolve)(CommRef *);
    int (*Listen)(CommRef *, const char *);
    int (*Unlisten)(CommRef *);
    int (*Connect)(CommRef *, const char *);
    int (*Unconnect)(CommRef *);
    void (*Callback)(CommRef *, void (*)(CommRef *, int));
    int (*Status)(CommRef *);
    int (*Control)(CommRef *, int, int, void *);
    unsigned int (*Tick)(CommRef *);
    int (*Send)(CommRef *, const void *, int, unsigned int);
    int (*Peek)(CommRef *, void *, int, unsigned int *);
    int (*Recv)(CommRef *, void *, int, unsigned int *);
    void (*SendCallback)(CommRef *, const void *, int, unsigned int);
    void (*RecvCallback)(CommRef *, void *, int, unsigned int);
    int memgroup;
    int refnum;
    void *refptr;
    SocketT *sockptr;
    unsigned short maxwid;
    unsigned char maxinp;
    unsigned char maxout;
    int datasent;
    int datarcvd;
    int packsent;
    int packrcvd;
    int packlost;
    int overhead;
    unsigned int hostip;
    unsigned int peerip;
    unsigned short hostport;
    unsigned short peerport;
};

#endif // COMMALL_H
