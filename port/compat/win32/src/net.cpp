// net.cpp - Winsock 2 on BSD sockets (port/compat/win32/include/winsock2.h, docs/linux_port.md).
//
// The game's TUs see Winsock's structures and constants; the functions here (bound by asm labels sk8ws_*) translate:
// option levels / names, ioctls, fd_set (count + array <-> poll), hostent / addrinfo layouts, errno -> WSAE*.
// Overlapped WSARecv / WSARecvFrom / WSASend / WSASendTo complete at once when possible; otherwise a poller thread
// finishes them and signals the request's event, as the Winsock completion would.
#include "handles.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

#include <list>
#include <pthread.h>

using namespace sk8w;

namespace {

// Winsock's view (same layouts as port/compat/win32/include/winsock2.h)
typedef UINT_PTR WSOCKET;
const WSOCKET kInvalid = (WSOCKET)~0u;
struct WsFdSet
{
    unsigned int fd_count;
    WSOCKET fd_array[64];
};
struct WsTimeval
{
    long tv_sec, tv_usec;
};
struct WsHostent
{
    char* h_name;
    char** h_aliases;
    short h_addrtype;
    short h_length;
    char** h_addr_list;
};
struct WsAddrinfo
{
    int ai_flags, ai_family, ai_socktype, ai_protocol;
    size_t ai_addrlen;
    char* ai_canonname;
    sockaddr* ai_addr;
    WsAddrinfo* ai_next;
};
struct WsBuf
{
    ULONG len;
    CHAR* buf;
};
struct WsLinger
{
    unsigned short l_onoff, l_linger;
};

thread_local int tWsaError = 0;

int WsaFromErrno(int e)
{
    switch (e)
    {
        case EINTR: return 10004;
        case EBADF: return 10009;
        case EACCES: return 10013;
        case EFAULT: return 10014;
        case EINVAL: return 10022;
        case EMFILE: return 10024;
        case EAGAIN: return 10035;
        case EINPROGRESS: return 10036;
        case EALREADY: return 10037;
        case ENOTSOCK: return 10038;
        case EDESTADDRREQ: return 10039;
        case EMSGSIZE: return 10040;
        case EPROTOTYPE: return 10041;
        case ENOPROTOOPT: return 10042;
        case EPROTONOSUPPORT: return 10043;
        case EOPNOTSUPP: return 10045;
        case EAFNOSUPPORT: return 10047;
        case EADDRINUSE: return 10048;
        case EADDRNOTAVAIL: return 10049;
        case ENETDOWN: return 10050;
        case ENETUNREACH: return 10051;
        case ENETRESET: return 10052;
        case ECONNABORTED: return 10053;
        case ECONNRESET: return 10054;
        case ENOBUFS: return 10055;
        case EISCONN: return 10056;
        case ENOTCONN: return 10057;
        case ESHUTDOWN: return 10058;
        case ETIMEDOUT: return 10060;
        case ECONNREFUSED: return 10061;
        case EHOSTDOWN: return 10064;
        case EHOSTUNREACH: return 10065;
        default: return 10107;   // WSASYSCALLFAILURE
    }
}
int Fail()
{
    tWsaError = WsaFromErrno(errno);
    return -1;
}

bool MapOption(int level, int name, int* l, int* n)
{
    if (level == 0xffff)
    {
        *l = SOL_SOCKET;
        switch (name)
        {
            case 0x0001: *n = SO_DEBUG; return true;
            case 0x0002: *n = SO_ACCEPTCONN; return true;
            case 0x0004: *n = SO_REUSEADDR; return true;
            case 0x0008: *n = SO_KEEPALIVE; return true;
            case 0x0010: *n = SO_DONTROUTE; return true;
            case 0x0020: *n = SO_BROADCAST; return true;
            case 0x0080: *n = SO_LINGER; return true;
            case 0x0100: *n = SO_OOBINLINE; return true;
            case 0x1001: *n = SO_SNDBUF; return true;
            case 0x1002: *n = SO_RCVBUF; return true;
            case 0x1003: *n = SO_SNDLOWAT; return true;
            case 0x1004: *n = SO_RCVLOWAT; return true;
            case 0x1005: *n = SO_SNDTIMEO; return true;
            case 0x1006: *n = SO_RCVTIMEO; return true;
            case 0x1007: *n = SO_ERROR; return true;
            case 0x1008: *n = SO_TYPE; return true;
            default: return false;
        }
    }
    if (level == IPPROTO_TCP)
    {
        *l = IPPROTO_TCP;
        *n = name == 1 ? TCP_NODELAY : name;
        return name == 1;
    }
    if (level == IPPROTO_IP)
    {
        *l = IPPROTO_IP;
        switch (name)
        {
            case 3: *n = IP_TOS; return true;
            case 4: *n = IP_TTL; return true;
            case 9: *n = IP_MULTICAST_IF; return true;
            case 10: *n = IP_MULTICAST_TTL; return true;
            case 11: *n = IP_MULTICAST_LOOP; return true;
            case 12: *n = IP_ADD_MEMBERSHIP; return true;
            case 13: *n = IP_DROP_MEMBERSHIP; return true;
            default: return false;
        }
    }
    *l = level;
    *n = name;
    return true;
}

int Flags(int f)
{
    int o = 0;
    if (f & 1)
        o |= MSG_OOB;
    if (f & 2)
        o |= MSG_PEEK;
    if (f & 4)
        o |= MSG_DONTROUTE;
    if (f & 8)
        o |= MSG_WAITALL;
    return o | MSG_NOSIGNAL;
}

// ---- overlapped requests --------------------------------------------------------------------------------
struct Pending
{
    int fd;
    bool send;
    Vec<WsBuf> bufs;
    sockaddr* from;
    int* fromLen;
    sockaddr_storage to;
    socklen_t toLen;
    DWORD flags;
    OVERLAPPED* ov;
};
std::mutex gPendLock;
#define gPending (Persistent<List<Pending>>())
bool gPollerStarted = false;
int gWakePipe[2] = {-1, -1};

void Complete(OVERLAPPED* ov, ssize_t r)
{
    ov->Internal = r < 0 ? (ULONG_PTR)WsaFromErrno(errno) : 0;
    ov->InternalHigh = r < 0 ? 0 : (ULONG_PTR)r;
    if (ov->hEvent)
        SetEvent(ov->hEvent);
}

ssize_t DoIo(Pending& p, int extraFlags)
{
    iovec iov[16];
    size_t n = p.bufs.size() < 16 ? p.bufs.size() : 16;
    for (size_t i = 0; i < n; ++i)
    {
        iov[i].iov_base = p.bufs[i].buf;
        iov[i].iov_len = p.bufs[i].len;
    }
    msghdr m{};
    m.msg_iov = iov;
    m.msg_iovlen = n;
    if (p.send)
    {
        if (p.toLen)
        {
            m.msg_name = &p.to;
            m.msg_namelen = p.toLen;
        }
        return sendmsg(p.fd, &m, Flags((int)p.flags) | extraFlags);
    }
    sockaddr_storage from{};
    if (p.from)
    {
        m.msg_name = &from;
        m.msg_namelen = sizeof(from);
    }
    ssize_t r = recvmsg(p.fd, &m, Flags((int)p.flags) | extraFlags);
    if (r >= 0 && p.from && p.fromLen)
    {
        int k = (int)m.msg_namelen < *p.fromLen ? (int)m.msg_namelen : *p.fromLen;
        memcpy(p.from, &from, (size_t)k);
        *p.fromLen = k;
    }
    return r;
}

void Poller()
{
    for (;;)
    {
        Vec<pollfd> fds;
        {
            std::lock_guard<std::mutex> l(gPendLock);
            fds.push_back({gWakePipe[0], POLLIN, 0});
            for (Pending& p : gPending)
                fds.push_back({p.fd, (short)(p.send ? POLLOUT : POLLIN), 0});
        }
        if (poll(fds.data(), fds.size(), -1) < 0 && errno != EINTR)
            return;
        if (fds[0].revents)
        {
            char b[64];
            while (read(gWakePipe[0], b, sizeof(b)) > 0)
            {
            }
        }
        std::lock_guard<std::mutex> l(gPendLock);
        for (auto it = gPending.begin(); it != gPending.end();)
        {
            ssize_t r = DoIo(*it, MSG_DONTWAIT);
            if (r < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            {
                ++it;
                continue;
            }
            Complete(it->ov, r);
            it = gPending.erase(it);
        }
    }
}

int StartOverlapped(Pending p, LPDWORD done)
{
    ssize_t r = DoIo(p, MSG_DONTWAIT);
    if (r >= 0 || (errno != EAGAIN && errno != EWOULDBLOCK) || !p.ov)
    {
        if (p.ov)
            Complete(p.ov, r);
        if (r < 0)
            return Fail();
        if (done)
            *done = (DWORD)r;
        return 0;
    }
    p.ov->Internal = STATUS_PENDING;
    std::lock_guard<std::mutex> l(gPendLock);
    if (!gPollerStarted)
    {
        if (pipe2(gWakePipe, O_NONBLOCK | O_CLOEXEC) != 0)
            return Fail();
        pthread_t th;
        pthread_create(&th, nullptr, [](void*) -> void* { Poller(); return nullptr; }, nullptr);
        pthread_detach(th);
        gPollerStarted = true;
    }
    gPending.push_back(p);
    char c = 1;
    (void)!write(gWakePipe[1], &c, 1);
    tWsaError = 997;   // WSA_IO_PENDING
    return -1;
}

}  // namespace

extern "C" {

WSOCKET WINAPI sk8ws_socket(int af, int type, int protocol)
{
    int fd = socket(af == 23 ? AF_INET6 : af, type, protocol == 254 ? IPPROTO_UDP : protocol);
    if (fd < 0)
    {
        Fail();
        return kInvalid;
    }
    fcntl(fd, F_SETFD, FD_CLOEXEC);
    return (WSOCKET)fd;
}
int WINAPI sk8ws_closesocket(WSOCKET s)
{
    return close((int)s) == 0 ? 0 : Fail();
}
int WINAPI sk8ws_bind(WSOCKET s, const sockaddr* a, int n)
{
    return bind((int)s, a, (socklen_t)n) == 0 ? 0 : Fail();
}
int WINAPI sk8ws_connect(WSOCKET s, const sockaddr* a, int n)
{
    return connect((int)s, a, (socklen_t)n) == 0 ? 0 : Fail();
}
int WINAPI sk8ws_listen(WSOCKET s, int backlog)
{
    return listen((int)s, backlog > 4096 ? 4096 : backlog) == 0 ? 0 : Fail();
}
WSOCKET WINAPI sk8ws_accept(WSOCKET s, sockaddr* a, int* n)
{
    socklen_t l = n ? (socklen_t)*n : 0;
    int fd = accept((int)s, a, n ? &l : nullptr);
    if (fd < 0)
    {
        Fail();
        return kInvalid;
    }
    if (n)
        *n = (int)l;
    return (WSOCKET)fd;
}
int WINAPI sk8ws_shutdown(WSOCKET s, int how)
{
    return shutdown((int)s, how == 0 ? SHUT_RD : how == 1 ? SHUT_WR : SHUT_RDWR) == 0 ? 0 : Fail();
}
int WINAPI sk8ws_send(WSOCKET s, const char* b, int n, int f)
{
    ssize_t r = send((int)s, b, (size_t)n, Flags(f));
    return r < 0 ? Fail() : (int)r;
}
int WINAPI sk8ws_recv(WSOCKET s, char* b, int n, int f)
{
    ssize_t r = recv((int)s, b, (size_t)n, Flags(f));
    return r < 0 ? Fail() : (int)r;
}
int WINAPI sk8ws_sendto(WSOCKET s, const char* b, int n, int f, const sockaddr* to, int tl)
{
    ssize_t r = sendto((int)s, b, (size_t)n, Flags(f), to, (socklen_t)tl);
    return r < 0 ? Fail() : (int)r;
}
int WINAPI sk8ws_recvfrom(WSOCKET s, char* b, int n, int f, sockaddr* from, int* fl)
{
    socklen_t l = fl ? (socklen_t)*fl : 0;
    ssize_t r = recvfrom((int)s, b, (size_t)n, Flags(f), from, fl ? &l : nullptr);
    if (r < 0)
        return Fail();
    if (fl)
        *fl = (int)l;
    return (int)r;
}
int WINAPI sk8ws_WSAFDIsSet(WSOCKET fd, WsFdSet* set)
{
    for (unsigned i = 0; set && i < set->fd_count; ++i)
        if (set->fd_array[i] == fd)
            return 1;
    return 0;
}
int WINAPI sk8ws_select(int, WsFdSet* r, WsFdSet* w, WsFdSet* e, const WsTimeval* t)
{
    Vec<pollfd> fds;
    auto add = [&](WsFdSet* s, short ev) {
        for (unsigned i = 0; s && i < s->fd_count; ++i)
        {
            int fd = (int)s->fd_array[i];
            pollfd* p = nullptr;
            for (pollfd& q : fds)
                if (q.fd == fd)
                    p = &q;
            if (!p)
            {
                fds.push_back({fd, 0, 0});
                p = &fds.back();
            }
            p->events |= ev;
        }
    };
    add(r, POLLIN);
    add(w, POLLOUT);
    add(e, POLLPRI);
    int ms = t ? (int)(t->tv_sec * 1000 + t->tv_usec / 1000) : -1;
    if (fds.empty())
    {
        if (ms > 0)
            usleep((useconds_t)ms * 1000);
        return 0;
    }
    int n = poll(fds.data(), fds.size(), ms);
    if (n < 0)
        return Fail();
    int total = 0;
    auto keep = [&](WsFdSet* s, short mask) {
        if (!s)
            return;
        unsigned k = 0;
        for (unsigned i = 0; i < s->fd_count; ++i)
        {
            for (pollfd& q : fds)
                if (q.fd == (int)s->fd_array[i] && (q.revents & mask))
                {
                    s->fd_array[k++] = s->fd_array[i];
                    break;
                }
        }
        s->fd_count = k;
        total += (int)k;
    };
    keep(r, POLLIN | POLLHUP | POLLERR);
    keep(w, POLLOUT | POLLERR);
    keep(e, POLLPRI | POLLERR);
    return total;
}
int WINAPI sk8ws_setsockopt(WSOCKET s, int level, int name, const char* v, int len)
{
    int l, n;
    if (!MapOption(level, name, &l, &n))
        return 0;   // options Linux does not have: accepted and ignored
    if (l == SOL_SOCKET && n == SO_LINGER && len >= (int)sizeof(WsLinger))
    {
        const WsLinger* w = (const WsLinger*)v;
        linger x{w->l_onoff, w->l_linger};
        return setsockopt((int)s, l, n, &x, sizeof(x)) == 0 ? 0 : Fail();
    }
    if (l == SOL_SOCKET && (n == SO_RCVTIMEO || n == SO_SNDTIMEO) && len >= 4)
    {
        DWORD ms = *(const DWORD*)v;
        timeval tv{(time_t)(ms / 1000), (suseconds_t)(ms % 1000) * 1000};
        return setsockopt((int)s, l, n, &tv, sizeof(tv)) == 0 ? 0 : Fail();
    }
    if (l == IPPROTO_IP && (n == IP_MULTICAST_TTL || n == IP_MULTICAST_LOOP) && len >= 1)
    {
        unsigned char c = (unsigned char)*(const int*)v;
        return setsockopt((int)s, l, n, &c, 1) == 0 ? 0 : Fail();
    }
    return setsockopt((int)s, l, n, v, (socklen_t)len) == 0 ? 0 : Fail();
}
int WINAPI sk8ws_getsockopt(WSOCKET s, int level, int name, char* v, int* len)
{
    int l, n;
    if (!MapOption(level, name, &l, &n))
    {
        tWsaError = 10042;
        return -1;
    }
    socklen_t sl = (socklen_t)*len;
    if (getsockopt((int)s, l, n, v, &sl) != 0)
        return Fail();
    if (l == SOL_SOCKET && n == SO_ERROR && sl >= 4)
    {
        int e = *(int*)v;
        *(int*)v = e ? WsaFromErrno(e) : 0;
    }
    *len = (int)sl;
    return 0;
}
int WINAPI sk8ws_ioctlsocket(WSOCKET s, long cmd, u_long* arg)
{
    if ((unsigned long)cmd == 0x8004667eUL)   // FIONBIO
    {
        int fl = fcntl((int)s, F_GETFL);
        fl = *arg ? (fl | O_NONBLOCK) : (fl & ~O_NONBLOCK);
        return fcntl((int)s, F_SETFL, fl) == 0 ? 0 : Fail();
    }
    if ((unsigned long)cmd == 0x4004667fUL)   // FIONREAD
    {
        int n = 0;
        if (ioctl((int)s, FIONREAD, &n) != 0)
            return Fail();
        *arg = (u_long)n;
        return 0;
    }
    tWsaError = 10045;
    return -1;
}
int WINAPI sk8ws_getsockname(WSOCKET s, sockaddr* a, int* n)
{
    socklen_t l = (socklen_t)*n;
    if (getsockname((int)s, a, &l) != 0)
        return Fail();
    *n = (int)l;
    return 0;
}
int WINAPI sk8ws_getpeername(WSOCKET s, sockaddr* a, int* n)
{
    socklen_t l = (socklen_t)*n;
    if (getpeername((int)s, a, &l) != 0)
        return Fail();
    *n = (int)l;
    return 0;
}
unsigned long WINAPI sk8ws_inet_addr(const char* cp)
{
    in_addr a;
    return inet_aton(cp, &a) ? a.s_addr : 0xffffffffUL;
}
char* WINAPI sk8ws_inet_ntoa(in_addr in)
{
    static thread_local char buf[32];
    unsigned char* b = (unsigned char*)&in;
    snprintf(buf, sizeof(buf), "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
    return buf;
}
WsHostent* WINAPI sk8ws_gethostbyname(const char* name)
{
    static thread_local WsHostent h;
    static thread_local char* addrs[9];
    static thread_local in_addr store[8];
    static thread_local char hname[256];
    addrinfo hints{}, *res = nullptr;
    hints.ai_family = AF_INET;
    if (getaddrinfo(name, nullptr, &hints, &res) != 0 || !res)
    {
        tWsaError = 11001;
        return nullptr;
    }
    int n = 0;
    for (addrinfo* p = res; p && n < 8; p = p->ai_next)
        if (p->ai_family == AF_INET)
        {
            store[n] = ((sockaddr_in*)p->ai_addr)->sin_addr;
            addrs[n] = (char*)&store[n];
            ++n;
        }
    addrs[n] = nullptr;
    freeaddrinfo(res);
    strncpy(hname, name, sizeof(hname) - 1);
    h.h_name = hname;
    static thread_local char* noAliases[1] = {nullptr};
    h.h_aliases = noAliases;
    h.h_addrtype = AF_INET;
    h.h_length = 4;
    h.h_addr_list = addrs;
    return n ? &h : nullptr;
}
int WINAPI sk8ws_gethostname(char* name, int n)
{
    return gethostname(name, (size_t)n) == 0 ? 0 : Fail();
}
int WINAPI sk8ws_getaddrinfo(const char* node, const char* service, const WsAddrinfo* hints, WsAddrinfo** out)
{
    addrinfo h{}, *res = nullptr;
    if (hints)
    {
        h.ai_flags = hints->ai_flags & (AI_PASSIVE | AI_CANONNAME | AI_NUMERICHOST);
        h.ai_family = hints->ai_family == 23 ? AF_INET6 : hints->ai_family;
        h.ai_socktype = hints->ai_socktype;
        h.ai_protocol = hints->ai_protocol;
    }
    int r = getaddrinfo(node, service, hints ? &h : nullptr, &res);
    if (r != 0)
        return r == EAI_NONAME ? 11001 : 11002;
    WsAddrinfo* first = nullptr;
    WsAddrinfo** tail = &first;
    for (addrinfo* p = res; p; p = p->ai_next)
    {
        WsAddrinfo* w = (WsAddrinfo*)calloc(1, sizeof(WsAddrinfo) + p->ai_addrlen);
        w->ai_flags = p->ai_flags;
        w->ai_family = p->ai_family == AF_INET6 ? 23 : p->ai_family;
        w->ai_socktype = p->ai_socktype;
        w->ai_protocol = p->ai_protocol;
        w->ai_addrlen = p->ai_addrlen;
        w->ai_addr = (sockaddr*)(w + 1);
        memcpy(w->ai_addr, p->ai_addr, p->ai_addrlen);
        w->ai_canonname = p->ai_canonname ? strdup(p->ai_canonname) : nullptr;
        *tail = w;
        tail = &w->ai_next;
    }
    freeaddrinfo(res);
    *out = first;
    return 0;
}
void WINAPI sk8ws_freeaddrinfo(WsAddrinfo* a)
{
    while (a)
    {
        WsAddrinfo* n = a->ai_next;
        free(a->ai_canonname);
        free(a);
        a = n;
    }
}
u_short WINAPI sk8ws_htons(u_short v)
{
    return htons(v);
}
u_short WINAPI sk8ws_ntohs(u_short v)
{
    return ntohs(v);
}
u_long WINAPI sk8ws_htonl(u_long v)
{
    return htonl((uint32_t)v);
}
u_long WINAPI sk8ws_ntohl(u_long v)
{
    return ntohl((uint32_t)v);
}

struct WsaData
{
    WORD wVersion, wHighVersion;
    char szDescription[257];
    char szSystemStatus[129];
    unsigned short iMaxSockets, iMaxUdpDg;
    char* lpVendorInfo;
};
int WINAPI WSAStartup(WORD v, void* data)
{
    if (data)
    {
        WsaData* d = (WsaData*)data;
        memset(d, 0, sizeof(*d));
        d->wVersion = v;
        d->wHighVersion = 0x0202;
        strcpy(d->szDescription, "sk8 Winsock on BSD sockets");
        strcpy(d->szSystemStatus, "Running");
        d->iMaxSockets = 1024;
        d->iMaxUdpDg = 65467;
    }
    return 0;
}
int WINAPI WSACleanup(void)
{
    return 0;
}
int WINAPI WSAGetLastError(void)
{
    return tWsaError;
}
void WINAPI WSASetLastError(int e)
{
    tWsaError = e;
}
HANDLE WINAPI WSACreateEvent(void)
{
    return CreateEventA(nullptr, TRUE, FALSE, nullptr);
}
BOOL WINAPI WSACloseEvent(HANDLE h)
{
    return CloseHandle(h);
}
BOOL WINAPI WSASetEvent(HANDLE h)
{
    return SetEvent(h);
}
BOOL WINAPI WSAResetEvent(HANDLE h)
{
    return ResetEvent(h);
}
DWORD WINAPI WSAWaitForMultipleEvents(DWORD n, const HANDLE* h, BOOL all, DWORD ms, BOOL alertable)
{
    return WaitForMultipleObjectsEx(n, h, all, ms, alertable);
}
int WINAPI WSARecv(WSOCKET s, WsBuf* b, DWORD n, LPDWORD got, LPDWORD flags, OVERLAPPED* ov, void*)
{
    Pending p{(int)s, false, Vec<WsBuf>(b, b + n), nullptr, nullptr, {}, 0, flags ? *flags : 0, ov};
    if (flags)
        *flags = 0;
    return StartOverlapped(p, got);
}
int WINAPI WSARecvFrom(WSOCKET s, WsBuf* b, DWORD n, LPDWORD got, LPDWORD flags, sockaddr* from, LPINT fromLen,
                       OVERLAPPED* ov, void*)
{
    Pending p{(int)s, false, Vec<WsBuf>(b, b + n), from, fromLen, {}, 0, flags ? *flags : 0, ov};
    if (flags)
        *flags = 0;
    return StartOverlapped(p, got);
}
int WINAPI WSASend(WSOCKET s, WsBuf* b, DWORD n, LPDWORD sent, DWORD flags, OVERLAPPED* ov, void*)
{
    Pending p{(int)s, true, Vec<WsBuf>(b, b + n), nullptr, nullptr, {}, 0, flags, ov};
    return StartOverlapped(p, sent);
}
int WINAPI WSASendTo(WSOCKET s, WsBuf* b, DWORD n, LPDWORD sent, DWORD flags, const sockaddr* to, int toLen,
                     OVERLAPPED* ov, void*)
{
    Pending p{(int)s, true, Vec<WsBuf>(b, b + n), nullptr, nullptr, {}, 0, flags, ov};
    if (to && toLen > 0 && toLen <= (int)sizeof(p.to))
    {
        memcpy(&p.to, to, (size_t)toLen);
        p.toLen = (socklen_t)toLen;
    }
    return StartOverlapped(p, sent);
}
BOOL WINAPI WSAGetOverlappedResult(WSOCKET, OVERLAPPED* ov, LPDWORD n, BOOL wait, LPDWORD flags)
{
    if (wait && ov->Internal == STATUS_PENDING && ov->hEvent)
        WaitForSingleObject(ov->hEvent, INFINITE);
    if (flags)
        *flags = 0;
    if (ov->Internal == STATUS_PENDING)
    {
        tWsaError = 996;   // WSA_IO_INCOMPLETE
        return FALSE;
    }
    if (n)
        *n = (DWORD)ov->InternalHigh;
    if (ov->Internal != 0)
    {
        tWsaError = (int)ov->Internal;
        return FALSE;
    }
    return TRUE;
}

}  // extern "C"

extern "C" {
int WINAPI sk8ws_inet_pton(int af, const char* src, void* dst)
{
    return inet_pton(af == 23 ? AF_INET6 : af, src, dst);
}
const char* WINAPI sk8ws_inet_ntop(int af, const void* src, char* dst, size_t size)
{
    return inet_ntop(af == 23 ? AF_INET6 : af, src, dst, (socklen_t)size);
}
}
