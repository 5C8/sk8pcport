// <winsock2.h> on POSIX hosts: Winsock 2 as the code knows it (docs/linux_port.md).
//
// The structures have their Windows layout (in_addr's S_un union, fd_set's fd_count / fd_array, hostent with short
// fields, addrinfo's member order, SOL_SOCKET = 0xffff ...) and the functions their Winsock signatures. Game code
// never sees the BSD headers: every socket function is bound to an sk8ws_* implementation (asm label: no macros,
// nothing renamed) in port/compat/win32/src/net.cpp, which translates structures, option levels / names, ioctls and
// errno to the BSD sockets API. A translation unit must not include this and <sys/socket.h> together.
#pragma once
#include <sk8win32.h>

#define SK8WS(name) __asm__("sk8ws_" #name)

typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
typedef unsigned long u_long;
typedef UINT_PTR SOCKET;
#define INVALID_SOCKET ((SOCKET)(~0))
#define SOCKET_ERROR (-1)

// ---- addresses -----------------------------------------------------------------------------------
typedef unsigned short ADDRESS_FAMILY;
struct in_addr {
    union {
        struct { u_char s_b1, s_b2, s_b3, s_b4; } S_un_b;
        struct { u_short s_w1, s_w2; } S_un_w;
        u_long S_addr;
    } S_un;
};
#define s_addr S_un.S_addr
#define s_host S_un.S_un_b.s_b2
#define s_net S_un.S_un_b.s_b1
#define s_imp S_un.S_un_w.s_w2
#define s_impno S_un.S_un_b.s_b4
#define s_lh S_un.S_un_b.s_b3
struct sockaddr { u_short sa_family; char sa_data[14]; };
struct sockaddr_in { short sin_family; u_short sin_port; struct in_addr sin_addr; char sin_zero[8]; };
struct sockaddr_storage { short ss_family; char __ss_pad1[6]; long long __ss_align; char __ss_pad2[112]; };
typedef struct sockaddr SOCKADDR, *PSOCKADDR, *LPSOCKADDR;
typedef struct sockaddr_in SOCKADDR_IN, *PSOCKADDR_IN, *LPSOCKADDR_IN;
typedef struct sockaddr_storage SOCKADDR_STORAGE;
typedef struct in_addr IN_ADDR, *PIN_ADDR, *LPIN_ADDR;
typedef int socklen_t;

struct hostent { char* h_name; char** h_aliases; short h_addrtype; short h_length; char** h_addr_list; };
#define h_addr h_addr_list[0]
typedef struct hostent HOSTENT, *PHOSTENT, *LPHOSTENT;
struct addrinfo {
    int ai_flags, ai_family, ai_socktype, ai_protocol;
    size_t ai_addrlen;
    char* ai_canonname;
    struct sockaddr* ai_addr;
    struct addrinfo* ai_next;
};
typedef struct addrinfo ADDRINFOA, *PADDRINFOA;
#define AI_PASSIVE 0x01
#define AI_CANONNAME 0x02
#define AI_NUMERICHOST 0x04

#define AF_UNSPEC 0
#define AF_INET 2
#define PF_INET AF_INET
#define PF_UNSPEC AF_UNSPEC
#define SOCK_STREAM 1
#define SOCK_DGRAM 2
#define SOCK_RAW 3
#define IPPROTO_IP 0
#define IPPROTO_ICMP 1
#define IPPROTO_TCP 6
#define IPPROTO_UDP 17
#define INADDR_ANY ((u_long)0x00000000)
#define INADDR_LOOPBACK 0x7f000001
#define INADDR_BROADCAST ((u_long)0xffffffff)
#define INADDR_NONE 0xffffffff
#define INET_ADDRSTRLEN 22

// ---- options, flags, ioctls (Winsock values; net.cpp maps them) -----------------------------------
#define SOL_SOCKET 0xffff
#define SO_DEBUG 0x0001
#define SO_ACCEPTCONN 0x0002
#define SO_REUSEADDR 0x0004
#define SO_KEEPALIVE 0x0008
#define SO_DONTROUTE 0x0010
#define SO_BROADCAST 0x0020
#define SO_LINGER 0x0080
#define SO_OOBINLINE 0x0100
#define SO_DONTLINGER ((int)(~SO_LINGER))
#define SO_EXCLUSIVEADDRUSE ((int)(~SO_REUSEADDR))
#define SO_SNDBUF 0x1001
#define SO_RCVBUF 0x1002
#define SO_SNDLOWAT 0x1003
#define SO_RCVLOWAT 0x1004
#define SO_SNDTIMEO 0x1005
#define SO_RCVTIMEO 0x1006
#define SO_ERROR 0x1007
#define SO_TYPE 0x1008
#define TCP_NODELAY 0x0001
#define IP_OPTIONS 1
#define IP_HDRINCL 2
#define IP_TOS 3
#define IP_TTL 4
#define IP_MULTICAST_IF 9
#define IP_MULTICAST_TTL 10
#define IP_MULTICAST_LOOP 11
#define IP_ADD_MEMBERSHIP 12
#define IP_DROP_MEMBERSHIP 13
#define MSG_OOB 0x1
#define MSG_PEEK 0x2
#define MSG_DONTROUTE 0x4
#define MSG_WAITALL 0x8
#define MSG_PARTIAL 0x8000
#define SD_RECEIVE 0x00
#define SD_SEND 0x01
#define SD_BOTH 0x02
#define IOCPARM_MASK 0x7f
#define IOC_VOID 0x20000000
#define IOC_OUT 0x40000000
#define IOC_IN 0x80000000
#define _IOR(x, y, t) (IOC_OUT | (((long)sizeof(t) & IOCPARM_MASK) << 16) | ((x) << 8) | (y))
#define _IOW(x, y, t) (IOC_IN | (((long)sizeof(t) & IOCPARM_MASK) << 16) | ((x) << 8) | (y))
#define FIONREAD _IOR('f', 127, u_long)
#define FIONBIO _IOW('f', 126, u_long)
#define SOMAXCONN 0x7fffffff
struct linger { u_short l_onoff; u_short l_linger; };
typedef struct linger LINGER;
struct ip_mreq { struct in_addr imr_multiaddr; struct in_addr imr_interface; };

// ---- select ----------------------------------------------------------------------------------------
#ifndef FD_SETSIZE
#define FD_SETSIZE 64
#endif
typedef struct fd_set { u_int fd_count; SOCKET fd_array[FD_SETSIZE]; } fd_set, FD_SET, *PFD_SET, *LPFD_SET;
// Winsock's timeval is two 32-bit longs (glibc's has a 64-bit time_t here: _TIME_BITS=64); glibc's header is
// kept out by its guard.
#ifndef __timeval_defined
#define __timeval_defined 1
struct timeval { long tv_sec; long tv_usec; };
#endif
typedef struct timeval TIMEVAL;
#define FD_CLR(fd, set)                                                                              \
    do {                                                                                             \
        u_int __i;                                                                                   \
        for (__i = 0; __i < ((fd_set*)(set))->fd_count; __i++) {                                     \
            if (((fd_set*)(set))->fd_array[__i] == (SOCKET)(fd)) {                                   \
                while (__i < ((fd_set*)(set))->fd_count - 1) {                                       \
                    ((fd_set*)(set))->fd_array[__i] = ((fd_set*)(set))->fd_array[__i + 1];           \
                    __i++;                                                                           \
                }                                                                                    \
                ((fd_set*)(set))->fd_count--;                                                        \
                break;                                                                               \
            }                                                                                        \
        }                                                                                            \
    } while (0)
#define FD_SET(fd, set)                                                                              \
    do {                                                                                             \
        u_int __i;                                                                                   \
        for (__i = 0; __i < ((fd_set*)(set))->fd_count; __i++)                                       \
            if (((fd_set*)(set))->fd_array[__i] == (SOCKET)(fd))                                     \
                break;                                                                               \
        if (__i == ((fd_set*)(set))->fd_count && ((fd_set*)(set))->fd_count < FD_SETSIZE) {          \
            ((fd_set*)(set))->fd_array[__i] = (SOCKET)(fd);                                          \
            ((fd_set*)(set))->fd_count++;                                                            \
        }                                                                                            \
    } while (0)
#define FD_ZERO(set) (((fd_set*)(set))->fd_count = 0)
#define FD_ISSET(fd, set) __WSAFDIsSet((SOCKET)(fd), (fd_set*)(set))

// ---- WSA -----------------------------------------------------------------------------------------
#define WSADESCRIPTION_LEN 256
#define WSASYS_STATUS_LEN 128
typedef struct WSAData {
    WORD wVersion;
    WORD wHighVersion;
    char szDescription[WSADESCRIPTION_LEN + 1];
    char szSystemStatus[WSASYS_STATUS_LEN + 1];
    unsigned short iMaxSockets;
    unsigned short iMaxUdpDg;
    char* lpVendorInfo;
} WSADATA, *LPWSADATA;
typedef struct _WSABUF { ULONG len; CHAR* buf; } WSABUF, *LPWSABUF;
typedef HANDLE WSAEVENT;
typedef LPOVERLAPPED LPWSAOVERLAPPED;
typedef OVERLAPPED WSAOVERLAPPED;
typedef void (CALLBACK* LPWSAOVERLAPPED_COMPLETION_ROUTINE)(DWORD, DWORD, LPWSAOVERLAPPED, DWORD);
#define WSA_INVALID_EVENT ((WSAEVENT)NULL)
#define WSA_WAIT_EVENT_0 WAIT_OBJECT_0
#define WSA_WAIT_TIMEOUT WAIT_TIMEOUT
#define WSA_WAIT_FAILED WAIT_FAILED
#define WSA_INFINITE INFINITE
#define WSA_IO_PENDING ERROR_IO_PENDING
#define WSA_IO_INCOMPLETE ERROR_IO_INCOMPLETE
#define WSA_MAXIMUM_WAIT_EVENTS MAXIMUM_WAIT_OBJECTS

#define WSABASEERR 10000
#define WSAEINTR 10004L
#define WSAEBADF 10009L
#define WSAEACCES 10013L
#define WSAEFAULT 10014L
#define WSAEINVAL 10022L
#define WSAEMFILE 10024L
#define WSAEWOULDBLOCK 10035L
#define WSAEINPROGRESS 10036L
#define WSAEALREADY 10037L
#define WSAENOTSOCK 10038L
#define WSAEDESTADDRREQ 10039L
#define WSAEMSGSIZE 10040L
#define WSAEPROTOTYPE 10041L
#define WSAENOPROTOOPT 10042L
#define WSAEPROTONOSUPPORT 10043L
#define WSAESOCKTNOSUPPORT 10044L
#define WSAEOPNOTSUPP 10045L
#define WSAEAFNOSUPPORT 10047L
#define WSAEADDRINUSE 10048L
#define WSAEADDRNOTAVAIL 10049L
#define WSAENETDOWN 10050L
#define WSAENETUNREACH 10051L
#define WSAENETRESET 10052L
#define WSAECONNABORTED 10053L
#define WSAECONNRESET 10054L
#define WSAENOBUFS 10055L
#define WSAEISCONN 10056L
#define WSAENOTCONN 10057L
#define WSAESHUTDOWN 10058L
#define WSAETIMEDOUT 10060L
#define WSAECONNREFUSED 10061L
#define WSAEHOSTDOWN 10064L
#define WSAEHOSTUNREACH 10065L
#define WSASYSNOTREADY 10091L
#define WSAVERNOTSUPPORTED 10092L
#define WSANOTINITIALISED 10093L
#define WSAEDISCON 10101L
#define WSAECANCELLED 10103L
#define WSASYSCALLFAILURE 10107L
#define WSAHOST_NOT_FOUND 11001L
#define WSATRY_AGAIN 11002L
#define WSANO_RECOVERY 11003L
#define WSANO_DATA 11004L

#ifdef __cplusplus
extern "C" {
#endif
SOCKET WINAPI socket(int af, int type, int protocol) SK8WS(socket);
int WINAPI closesocket(SOCKET s) SK8WS(closesocket);
int WINAPI bind(SOCKET s, const struct sockaddr* name, int namelen) SK8WS(bind);
int WINAPI connect(SOCKET s, const struct sockaddr* name, int namelen) SK8WS(connect);
int WINAPI listen(SOCKET s, int backlog) SK8WS(listen);
SOCKET WINAPI accept(SOCKET s, struct sockaddr* addr, int* addrlen) SK8WS(accept);
int WINAPI shutdown(SOCKET s, int how) SK8WS(shutdown);
int WINAPI send(SOCKET s, const char* buf, int len, int flags) SK8WS(send);
int WINAPI recv(SOCKET s, char* buf, int len, int flags) SK8WS(recv);
int WINAPI sendto(SOCKET s, const char* buf, int len, int flags, const struct sockaddr* to, int tolen) SK8WS(sendto);
int WINAPI recvfrom(SOCKET s, char* buf, int len, int flags, struct sockaddr* from, int* fromlen) SK8WS(recvfrom);
int WINAPI select(int nfds, fd_set* readfds, fd_set* writefds, fd_set* exceptfds, const struct timeval* timeout)
    SK8WS(select);
int WINAPI __WSAFDIsSet(SOCKET fd, fd_set* set) SK8WS(WSAFDIsSet);
int WINAPI setsockopt(SOCKET s, int level, int optname, const char* optval, int optlen) SK8WS(setsockopt);
int WINAPI getsockopt(SOCKET s, int level, int optname, char* optval, int* optlen) SK8WS(getsockopt);
int WINAPI ioctlsocket(SOCKET s, long cmd, u_long* argp) SK8WS(ioctlsocket);
int WINAPI getsockname(SOCKET s, struct sockaddr* name, int* namelen) SK8WS(getsockname);
int WINAPI getpeername(SOCKET s, struct sockaddr* name, int* namelen) SK8WS(getpeername);
unsigned long WINAPI inet_addr(const char* cp) SK8WS(inet_addr);
char* WINAPI inet_ntoa(struct in_addr in) SK8WS(inet_ntoa);
struct hostent* WINAPI gethostbyname(const char* name) SK8WS(gethostbyname);
int WINAPI gethostname(char* name, int namelen) SK8WS(gethostname);
int WINAPI getaddrinfo(const char* node, const char* service, const struct addrinfo* hints, struct addrinfo** res)
    SK8WS(getaddrinfo);
void WINAPI freeaddrinfo(struct addrinfo* ai) SK8WS(freeaddrinfo);
int WINAPI inet_pton(int af, const char* src, void* dst) SK8WS(inet_pton);
const char* WINAPI inet_ntop(int af, const void* src, char* dst, size_t size) SK8WS(inet_ntop);
#define InetPtonA inet_pton
#define InetNtopA inet_ntop
u_short WINAPI htons(u_short v) SK8WS(htons);
u_short WINAPI ntohs(u_short v) SK8WS(ntohs);
u_long WINAPI htonl(u_long v) SK8WS(htonl);
u_long WINAPI ntohl(u_long v) SK8WS(ntohl);

int WINAPI WSAStartup(WORD wVersionRequested, LPWSADATA lpWSAData);
int WINAPI WSACleanup(void);
int WINAPI WSAGetLastError(void);
void WINAPI WSASetLastError(int iError);
WSAEVENT WINAPI WSACreateEvent(void);
BOOL WINAPI WSACloseEvent(WSAEVENT hEvent);
BOOL WINAPI WSASetEvent(WSAEVENT hEvent);
BOOL WINAPI WSAResetEvent(WSAEVENT hEvent);
DWORD WINAPI WSAWaitForMultipleEvents(DWORD cEvents, const WSAEVENT* lphEvents, BOOL fWaitAll, DWORD dwTimeout,
                                      BOOL fAlertable);
int WINAPI WSARecv(SOCKET s, LPWSABUF lpBuffers, DWORD dwBufferCount, LPDWORD lpNumberOfBytesRecvd, LPDWORD lpFlags,
                   LPWSAOVERLAPPED lpOverlapped, LPWSAOVERLAPPED_COMPLETION_ROUTINE lpCompletionRoutine);
int WINAPI WSARecvFrom(SOCKET s, LPWSABUF lpBuffers, DWORD dwBufferCount, LPDWORD lpNumberOfBytesRecvd,
                       LPDWORD lpFlags, struct sockaddr* lpFrom, LPINT lpFromlen, LPWSAOVERLAPPED lpOverlapped,
                       LPWSAOVERLAPPED_COMPLETION_ROUTINE lpCompletionRoutine);
int WINAPI WSASend(SOCKET s, LPWSABUF lpBuffers, DWORD dwBufferCount, LPDWORD lpNumberOfBytesSent, DWORD dwFlags,
                   LPWSAOVERLAPPED lpOverlapped, LPWSAOVERLAPPED_COMPLETION_ROUTINE lpCompletionRoutine);
int WINAPI WSASendTo(SOCKET s, LPWSABUF lpBuffers, DWORD dwBufferCount, LPDWORD lpNumberOfBytesSent, DWORD dwFlags,
                     const struct sockaddr* lpTo, int iTolen, LPWSAOVERLAPPED lpOverlapped,
                     LPWSAOVERLAPPED_COMPLETION_ROUTINE lpCompletionRoutine);
BOOL WINAPI WSAGetOverlappedResult(SOCKET s, LPWSAOVERLAPPED lpOverlapped, LPDWORD lpcbTransfer, BOOL fWait,
                                   LPDWORD lpdwFlags);
#ifdef __cplusplus
}
#endif
