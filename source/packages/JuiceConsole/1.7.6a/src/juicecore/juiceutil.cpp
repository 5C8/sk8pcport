// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice::Util: the debug host address as text, IP address formatting, byte-order swap and Abs.

#include "juicecore/juiceutil.h"

#include <xtl.h>
#include <winsockx.h>

namespace Juice {
namespace Util {

/**
  \brief Returns the console's debug network address as dotted text.
  \return  The address, in a static buffer.
*/
// 0x837170B8
const char *GetXboxDebugIP()
{
    static char buff[32];
    const char *addressText = buff;
    XNADDR XNAddr;
    XNetGetDebugXnAddr(&XNAddr);
    in_addr address;
    address = XNAddr.ina;
    InAddrGetText(reinterpret_cast<unsigned char *>(&address), buff, 32);
    return addressText;
}

/**
  \brief Writes an IPv4 address as dotted text ("192.168.0.1").
  \param addr  The four bytes of the address, in network order.
  \param str   The buffer to write to.
  \param len   The size of str; at least 16 are needed.
  \return      str, or NULL if it is too small (then str is emptied if len is positive).
*/
// 0x83717150
char *InAddrGetText(unsigned char *addr, char *str, int len)
{
    int i;
    char *s = str;

    // make sure buffer has room
    if (len <= 0)
        return (NULL);
    if (len < 16)
    {
        *s = 0;
        return (NULL);
    }
    // convert to text form
    for (i = 0; i < 4; ++i)
    {
        int val = (unsigned char)addr[i];
        if (val > 99)
        {
            *s++ = (char)('0' + (val / 100));
            val %= 100;
            *s++ = (char)('0' + (val / 10));
            val %= 10;
        }
        if (val > 9)
        {
            *s++ = (char)('0' + (val / 10));
            val %= 10;
        }
        *s++ = (char)('0' + val);
        if (i < 3)
        {
            *s++ = '.';
        }
    }
    *s = 0;
    return (str);
}

/**
  \brief Reverses the byte order of a value in place.
  \param pData  The value.
  \param size   Its size in bytes; anything but a power of 2 is left alone.
*/
// 0x83717300
void EndianSwitch(char *pData, unsigned int size)
{
    char temp;
    if ((size & (size - 1)) == 0 && size != 0) // checks if size is a power of 2 (as it should be)
    {
        int num_loops = size / 2;

        for (int i = 0; i < num_loops; i++)
        {
            temp = pData[i];
            pData[i] = pData[size - i - 1];
            pData[size - i - 1] = temp;
        }
    }
}

/**
  \brief Returns the absolute value of a float.
  \param value  The value.
  \return       value without its sign.
*/
// 0x837173C0
float Abs(float value)
{
    if (value >= 0.0f)
    {
        return value;
    }
    else
    {
        return -value;
    }
}

} // namespace Util
} // namespace Juice
