// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock platform-independent address helpers: sockaddr comparison, conversion between AF_INET
/// sockaddrs or 32-bit addresses and their text form ("a.b.c.d[:port[:port2]]"), and host/network
/// byte order conversion.

#include "dirtynet.h"

#include <string.h>
#include <winsockx.h>

/*** Macros ***********************************************************************************/

// This module's sockaddr port and address stores compile differently from the dirtynet.h forms (as
// in commudp.c and protossl.c): the port bytes are stored zero-extended, through an unsigned char
// view of sa_data, and the address bytes as char values. The other sockaddr accessors are the
// dirtynet.h ones.
#undef SockaddrInSetPort
#define SockaddrInSetPort(addr,val) { ((unsigned char *)(addr)->sa_data)[0] = (unsigned char)((val)>>8); ((unsigned char *)(addr)->sa_data)[1] = (unsigned char)(val); }
#undef SockaddrInSetAddr
#define SockaddrInSetAddr(addr,val) { unsigned int val2 = (val); (addr)->sa_data[5] = (char)val2; val2 >>= 8; (addr)->sa_data[4] = (char)val2; val2 >>= 8; (addr)->sa_data[3] = (char)val2; val2 >>= 8; (addr)->sa_data[2] = (char)val2; }

/*** Public Functions *************************************************************************/

/**
  \brief Compare two sockaddrs: the family, then only the relevant part of the address data (port
         and address for AF_INET, all of it otherwise).
  \param addr1  First address.
  \param addr2  Address to compare with the first.
  \return       Zero if they are the same, else nonzero (difference of the families, or the memcmp
                result).
*/
// 0x83203388
int SockaddrCompare(struct sockaddr *addr1, struct sockaddr *addr2)
{
    int len = sizeof(*addr1)-sizeof(addr1->sa_family);

    // make sure address family matches
    if (addr1->sa_family != addr2->sa_family)
    {
        return(addr1->sa_family-addr2->sa_family);
    }

    // do type specific comparison
    if (addr1->sa_family == AF_INET)
    {
        // compare port and address
        len = 2+4;
    }

    // binary compare of address data
    return(memcmp(addr1->sa_data, addr2->sa_data, len));
}

/**
  \brief Set the internet address of a sockaddr from its text form (a.b.c.d); the address is
         cleared if the text is not a valid dotted address.
  \param addr  Sockaddr to set.
  \param s     Textual address.
  \return      Zero on success, negative on error.
*/
// 0x83203428
int SockaddrInSetAddrText(struct sockaddr *addr, const char *s)
{
    int i;
    unsigned char *ipaddr = (unsigned char *)(addr->sa_data+2);

    for (i = 0; i < 4; ++i, ++s)
    {
        ipaddr[i] = 0;
        while ((*s >= '0') && (*s <= '9'))
        {
            ipaddr[i] = (ipaddr[i]*10) + (*s++ & 15);
        }
        if ((i < 3) && (*s != '.'))
        {
            ipaddr[0] = ipaddr[1] = 0;
            ipaddr[2] = ipaddr[3] = 0;
            return(-1);
        }
    }
    return(0);
}

/**
  \brief Convert the internet address of a sockaddr into text form (a.b.c.d).
  \param addr  Sockaddr.
  \param str   Address buffer.
  \param len   Size of the buffer (at least 16; a smaller buffer gets an empty string).
  \return      str on success, NULL on failure.
*/
// 0x83203578
char *SockaddrInGetAddrText(struct sockaddr *addr, char *str, int len)
{
    int i;
    char *s = str;

    // make sure buffer has room
    if (len <= 0)
    {
        return(NULL);
    }
    if (len < 16)
    {
        *s = 0;
        return(NULL);
    }

    // convert to text form
    for (i = 2; i < 6; ++i)
    {
        int val = (unsigned char)addr->sa_data[i];
        if (val > 99)
        {
            *s++ = (char)('0'+(val/100));
            val %= 100;
            *s++ = (char)('0'+(val/10));
            val %= 10;
        }
        if (val > 9)
        {
            *s++ = (char)('0'+(val/10));
            val %= 10;
        }
        *s++ = (char)('0'+val);
        if (i < 5)
        {
            *s++ = '.';
        }
    }
    *s = 0;
    return(str);
}

/**
  \brief Convert an unsigned short from host to network byte order.
  \param addr  Value to convert.
  \return      Converted value.
*/
// 0x83203760
unsigned short SocketHtons(unsigned short addr)
{
    union
    {
        unsigned short host;
        unsigned char netw[2];
    } x;

    x.host = addr;
    return((x.netw[0]<<8)|(x.netw[1]<<0));
}

/**
  \brief Convert an unsigned int from host to network byte order.
  \param addr  Value to convert.
  \return      Converted value.
*/
// 0x832037D0
unsigned int SocketHtonl(unsigned int addr)
{
    union
    {
        unsigned int host;
        unsigned char netw[4];
    } x;

    x.host = addr;
    return((((((x.netw[0]<<8)|x.netw[1])<<8)|x.netw[2])<<8)|x.netw[3]);
}

/**
  \brief Convert an unsigned short from network to host byte order.
  \param addr  Value to convert.
  \return      Converted value.
*/
// 0x83203858
unsigned short SocketNtohs(unsigned short addr)
{
    union
    {
        unsigned short host;
        unsigned char netw[2];
    } x;

    x.netw[1] = (unsigned char)addr;
    addr >>= 8;
    x.netw[0] = (unsigned char)addr;
    return(x.host);
}

/**
  \brief Convert an unsigned int from network to host byte order.
  \param addr  Value to convert.
  \return      Converted value.
*/
// 0x832038D8
unsigned int SocketNtohl(unsigned int addr)
{
    union
    {
        unsigned int host;
        unsigned char netw[4];
    } x;

    x.netw[3] = (unsigned char)addr;
    addr >>= 8;
    x.netw[2] = (unsigned char)addr;
    addr >>= 8;
    x.netw[1] = (unsigned char)addr;
    addr >>= 8;
    x.netw[0] = (unsigned char)addr;
    return(x.host);
}

/**
  \brief Convert a 32-bit internet address into text form (a.b.c.d).
  \param addr  Address.
  \return      The text, in a static buffer (overwritten by the next call).
*/
// 0x83203988
const char *SocketInAddrGetText(int addr)
{
    static char _addrtext[20];
    struct sockaddr sa;

    // only the address part of the sockaddr is set: that is all SockaddrInGetAddrText reads
    SockaddrInSetAddr(&sa, addr);
    SockaddrInGetAddrText(&sa, _addrtext, sizeof(_addrtext));
    return(_addrtext);
}

/**
  \brief Convert a textual internet address (a.b.c.d) into 32-bit integer form.
  \param pAddrText  Textual address.
  \return           Integer form, or zero if the text is not a valid address.
*/
// 0x83203A60
int SocketInTextGetAddr(const char *pAddrText)
{
    struct sockaddr SockAddr;
    int iAddr = 0;

    if (SockaddrInSetAddrText(&SockAddr, pAddrText) == 0)
    {
        iAddr = SockaddrInGetAddr(&SockAddr);
    }
    return(iAddr);
}

/**
  \brief Convert a textual internet address:port into an AF_INET sockaddr.
  \param sa      Sockaddr to fill in.
  \param pParse  Textual address.
  \return        Flags: 1 = parsed the address, 2 = parsed the port (3 = both), 0 = parsed nothing.
*/
// 0x83203B08
int SockaddrInParse(struct sockaddr *sa, const char *pParse)
{
    int iReturn = 0, iPort;
    unsigned int uAddr;

    // init the address
    SockaddrInit(sa, AF_INET);

    // parse addr:port
    iReturn = SockaddrInParse2(&uAddr, &iPort, NULL, pParse);

    // set addr:port in sockaddr
    SockaddrInSetAddr(sa, uAddr);
    SockaddrInSetPort(sa, iPort);

    // return parse info
    return(iReturn);
}

/**
  \brief Convert a textual internet address:port into address and port; a second :port following
         is parsed into pPort2 if it is not NULL.
  \param pAddr   Address to fill in.
  \param pPort   Port to fill in.
  \param pPort2  Second port to fill in, or NULL.
  \param pParse  Textual address.
  \return        Flags: 1 = parsed the address, 2 = parsed the port, 4 = parsed the second port.
*/
// 0x83203C58
int SockaddrInParse2(unsigned int *pAddr, int *pPort, int *pPort2, const char *pParse)
{
    int iReturn = 0;
    unsigned int uVal;

    // skip embedded white-space
    while ((*pParse > 0) && (*pParse <= ' '))
    {
        ++pParse;
    }

    // parse the address (no dns for listen)
    for (uVal = 0; ((*pParse >= '0') && (*pParse <= '9')) || (*pParse == '.'); ++pParse)
    {
        // either add or shift
        if (*pParse != '.')
        {
            uVal = (uVal - (uVal & 255)) + ((uVal & 255) * 10) + (*pParse & 15);
        }
        else
        {
            uVal <<= 8;
        }
    }
    if ((*pAddr = uVal) != 0)
    {
        iReturn |= 1;
    }

    // skip non-port info
    while ((*pParse != ':') && (*pParse != 0))
    {
        ++pParse;
    }

    // parse the port
    uVal = 0;
    if (*pParse == ':')
    {
        for (++pParse; (*pParse >= '0') && (*pParse <= '9'); ++pParse)
        {
            uVal = (uVal * 10) + (*pParse & 15);
        }
        iReturn |= 2;
    }
    *pPort = (int)uVal;

    // parse port2 (optional)
    if (pPort2 != NULL)
    {
        uVal = 0;
        if (*pParse == ':')
        {
            for (++pParse; (*pParse >= '0') && (*pParse <= '9'); ++pParse)
            {
                uVal = (uVal * 10) + (*pParse & 15);
            }
            iReturn |= 4;
        }
        *pPort2 = (int)uVal;
    }

    // return the address
    return(iReturn);
}
