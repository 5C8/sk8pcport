// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock address helpers (C linkage): sockaddr compare, parse and text conversion and the
/// host/network byte-order functions, the socket calls dirtydefs.h does not declare (import, release,
/// shutdown, host address), with the socket callback masks, the socket error codes and the sockaddr
/// accessor macros.

#ifndef DIRTYNET_H
#define DIRTYNET_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>
#include <winsockx.h>

/*** Defines **********************************************************************************/

// SocketCallback event masks
#define CALLB_NONE 0            //!< no callback
#define CALLB_SEND 1            //!< call when we can send
#define CALLB_RECV 2            //!< call when we can receive

// Errors (this version ends at SOCKERR_INVALID: its _XlatError0 has no address-in-use error and
// treats a connection reset as no error)

#define SOCKERR_NONE 0          //!< no error
#define SOCKERR_CLOSED -1       //!< the socket is closed
#define SOCKERR_NOTCONN -2      //!< the socket is not connected
#define SOCKERR_BLOCKED -3      //!< operation would result in blocking
#define SOCKERR_ADDRESS -4      //!< the address is invalid
#define SOCKERR_UNREACH -5      //!< network cannot be accessed by this host
#define SOCKERR_REFUSED -6      //!< connection refused by the recipient
#define SOCKERR_OTHER   -7      //!< unclassified error
#define SOCKERR_NOMEM   -8      //!< out of memory
#define SOCKERR_NORSRC  -9      //!< out of resources
#define SOCKERR_UNSUPPORT -10   //!< unsupported operation
#define SOCKERR_INVALID -11     //!< resource or operation is invalid

/*** Macros ***********************************************************************************/

// The sa_data of an AF_INET sockaddr holds the port (big-endian) in sa_data[0..1], the address in
// sa_data[2..5] and a misc field in sa_data[6..9] (the receive path stores the receive tick there).
// The byte stores are written as this version's code compiles them: the value converted to
// unsigned char and stored into the (signed) char array, without the later SA_DATA_TYPE and
// & 0xff of the newer DirtySDK, which add instructions (prototunnel.c, voipconnection.c and
// pc/dirtynetwin.c compile to these). commudp.c, dirtynet.c and protossl.c compile to different
// port and address stores and redefine SockaddrInSetPort and SockaddrInSetAddr for themselves.

//! init a sockaddr to zero and set its family type
#define SockaddrInit(addr,fam)      { (addr)->sa_family = (fam); *(unsigned short *)&(addr)->sa_data[0] = 0; *(unsigned int *)&(addr)->sa_data[2] = 0; *(unsigned int *)&(addr)->sa_data[6] = 0; *(unsigned int *)&(addr)->sa_data[10] = 0; }

//! get the port in host format from sockaddr
#define SockaddrInGetPort(addr)     ((((unsigned char)(addr)->sa_data[0])<<8)|(((unsigned char)(addr)->sa_data[1])<<0))

//! set the port in host format in a sockaddr
#define SockaddrInSetPort(addr,val) { (addr)->sa_data[0] = (unsigned char)((val)>>8); (addr)->sa_data[1] = (unsigned char)(val); }

//! get the address in host format from sockaddr
#define SockaddrInGetAddr(addr)     (((((((unsigned char)((addr)->sa_data[2])<<8)|(unsigned char)((addr)->sa_data[3]))<<8)|(unsigned char)((addr)->sa_data[4]))<<8)|(unsigned char)((addr)->sa_data[5]))

//! set the address in host format in a sockaddr
#define SockaddrInSetAddr(addr,val) { unsigned int val2 = (val); (addr)->sa_data[5] = (unsigned char)val2; val2 >>= 8; (addr)->sa_data[4] = (unsigned char)val2; val2 >>= 8; (addr)->sa_data[3] = (unsigned char)val2; val2 >>= 8; (addr)->sa_data[2] = (unsigned char)val2; }

//! get the misc field in host format from sockaddr
#define SockaddrInGetMisc(addr)     (((((((unsigned char)((addr)->sa_data[6])<<8)|(unsigned char)((addr)->sa_data[7]))<<8)|(unsigned char)((addr)->sa_data[8]))<<8)|(unsigned char)((addr)->sa_data[9]))

//! set the misc field in host format in a sockaddr
#define SockaddrInSetMisc(addr,val) { unsigned int val2 = (val); (addr)->sa_data[9] = (unsigned char)val2; val2 >>= 8; (addr)->sa_data[8] = (unsigned char)val2; val2 >>= 8; (addr)->sa_data[7] = (unsigned char)val2; val2 >>= 8; (addr)->sa_data[6] = (unsigned char)val2; }

/*** Type Definitions *************************************************************************/

/// Opaque socket handle (private to the platform dirtynet implementation; dirtydefs.h has the same
/// typedef).
typedef struct SocketT SocketT;

/// Host name lookup record, returned by SocketLookup/ProtoNameAsync; the caller polls Done until
/// the lookup completes and releases it with Free.
typedef struct HostentT
{
    int done;                           //!< public: indicates when lookup is complete
    unsigned int addr;                  //!< public: resolved host address

    int (*Done)(struct HostentT *);     //!< public: callback to indicate completion status
    void (*Free)(struct HostentT *);    //!< public: callback to release Hostent structure

    char name[64];                      //!< private
    int sema;                           //!< private
    int thread;                         //!< private
    unsigned int timeout;               //!< private
} HostentT;

/// Address remap entry (tables set with SocketControl 'xmap'): sends and connects to an address
/// matching uAddr under uMask (and uSrcPort, if set) go to uRemap (port uDstPort, if set) instead.
typedef struct SocketAddrMapT
{
    unsigned int uAddr;                 //!< address to match (after masking)
    unsigned int uMask;                 //!< mask applied to the address before the compare
    unsigned int uRemap;                //!< address to use instead (zero ends a table)
    unsigned short uSrcPort;            //!< port to match (zero=any)
    unsigned short uDstPort;            //!< port to use instead (zero=keep)
} SocketAddrMapT;

/*** Functions ********************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

int SockaddrCompare(struct sockaddr *addr1, struct sockaddr *addr2);

int SockaddrInSetAddrText(struct sockaddr *addr, const char *s);

char *SockaddrInGetAddrText(struct sockaddr *addr, char *str, int len);

unsigned short SocketHtons(unsigned short addr);

unsigned int SocketHtonl(unsigned int addr);

unsigned short SocketNtohs(unsigned short addr);

unsigned int SocketNtohl(unsigned int addr);

const char *SocketInAddrGetText(int addr);

int SocketInTextGetAddr(const char *pAddrText);

int SockaddrInParse(struct sockaddr *sa, const char *pParse);

int SockaddrInParse2(unsigned int *pAddr, int *pPort, int *pPort2, const char *pParse);

// the platform module (pc/dirtynetwin.c) defines these with the socket calls of dirtydefs.h

// import a socket - may be SocketT pointer or winsock socket ref
SocketT *SocketImport(int uSockRef);

// release an imported socket
void SocketRelease(SocketT *pSock);

// perform partial/complete shutdown of socket
int SocketShutdown(SocketT *sock, int how);

// return the host address that would be used in order to communicate with the given destination address
int SocketHost(struct sockaddr *host, int hostlen, const struct sockaddr *dest, int destlen);

#ifdef __cplusplus
} // extern "C"
#endif

#endif // DIRTYNET_H
